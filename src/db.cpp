
#include "memory/lru.h"
#include "query/range_query.h"
#include "storage/series.h"
#include "ttl/retention.h"

#include "tsdb/db.h"
#include <chrono>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace tsdb {

namespace {

int64_t now_ns() noexcept {
  using namespace std::chrono;
  return duration_cast<nanoseconds>(system_clock::now().time_since_epoch())
      .count();
}

} // namespace

// ---------------------------------------------------------------------------
// Impl
// ---------------------------------------------------------------------------

struct TimeSeriesDB::Impl {
  Schema schema;
  size_t memory_limit;
  int64_t ttl_ns = 0; // 0 = disabled
  size_t total_memory = 0;

  std::unordered_map<std::string, storage::Series> series_map;
  memory::LRUList lru;

  Impl(const Schema &s, size_t limit) : schema(s), memory_limit(limit) {}

  storage::Series &get_or_create(const std::string &key) {
    lru.touch(key);
    return series_map[key];
  }

  // Delta-tracks capacity growth after an append.
  void track_growth(const storage::Series &s, size_t prev_cap) {
    const size_t curr = s.buffer.capacity();
    if (curr > prev_cap)
      total_memory += curr - prev_cap;
  }

  void apply_ttl_if_enabled(const std::string & /*key*/, storage::Series &s) {
    if (ttl_ns <= 0)
      return;
    const size_t prev = s.buffer.capacity();
    ttl::apply_retention(s, schema, now_ns() - ttl_ns);
    // shrink_to_fit is called inside trim_before; update accounting.
    const size_t curr = s.buffer.capacity();
    if (prev > curr)
      total_memory -= prev - curr;
  }

  // Evict LRU series until total_memory <= memory_limit.
  void enforce_memory_limit() {
    while (total_memory > memory_limit && !lru.empty()) {
      const std::string key = lru.evict_lru();
      auto it = series_map.find(key);
      if (it != series_map.end()) {
        total_memory -= it->second.buffer.capacity();
        series_map.erase(it);
      }
    }
  }

  std::pair<Iterator, Iterator> empty_range() const {
    // Two equal null-pointer iterators — safe as long as caller checks
    // begin==end.
    return {Iterator{nullptr, schema.record_size, schema},
            Iterator{nullptr, schema.record_size, schema}};
  }
};

// ---------------------------------------------------------------------------
// TimeSeriesDB
// ---------------------------------------------------------------------------

TimeSeriesDB::TimeSeriesDB(const Schema &schema, size_t memory_limit_bytes)
    : impl_(new Impl(schema, memory_limit_bytes)) {}

TimeSeriesDB::~TimeSeriesDB() { delete impl_; }

void TimeSeriesDB::put(const std::string &key, int64_t timestamp,
                       const void *data) {
  auto &s = impl_->get_or_create(key);

  const size_t prev_cap = s.buffer.capacity();
  const size_t payload_len = impl_->schema.record_size - sizeof(int64_t);
  s.append(timestamp, data, payload_len);
  impl_->track_growth(s, prev_cap);

  impl_->apply_ttl_if_enabled(key, s);
  impl_->enforce_memory_limit();
}

void TimeSeriesDB::putBatch(const std::string &key,
                            std::span<const Record> records) {
  auto &s = impl_->get_or_create(key);
  const size_t payload_len = impl_->schema.record_size - sizeof(int64_t);

  for (const Record &rec : records) {
    const size_t prev_cap = s.buffer.capacity();
    s.append(rec.timestamp, rec.data, payload_len);
    impl_->track_growth(s, prev_cap);
  }

  impl_->apply_ttl_if_enabled(key, s);
  impl_->enforce_memory_limit();
}

std::pair<Iterator, Iterator>
TimeSeriesDB::range(const std::string &key, int64_t start_ts, int64_t end_ts) {
  auto it = impl_->series_map.find(key);
  if (it == impl_->series_map.end())
    return impl_->empty_range();

  impl_->lru.touch(key);
  impl_->apply_ttl_if_enabled(key, it->second);

  if (it->second.record_count == 0)
    return impl_->empty_range();

  return query::range_query(it->second, impl_->schema, start_ts, end_ts);
}

void TimeSeriesDB::setMemoryLimit(size_t bytes) {
  impl_->memory_limit = bytes;
  impl_->enforce_memory_limit();
}

void TimeSeriesDB::setTTL(int64_t ttl_ns) { impl_->ttl_ns = ttl_ns; }

size_t TimeSeriesDB::memoryUsage() const { return impl_->total_memory; }

} // namespace tsdb

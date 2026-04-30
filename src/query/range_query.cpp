#include "range_query.h"

#include <cstring>

namespace tsdb {
namespace query {

std::pair<Iterator, Iterator> range_query(
    storage::Series& series,
    const Schema&    schema,
    int64_t          start_ts,
    int64_t          end_ts)
{
    series.sort_if_needed(schema.record_size);

    const uint8_t* base = series.buffer.data();
    const size_t   rs   = schema.record_size;
    const size_t   n    = series.record_count;

    auto ts_at = [&](size_t i) noexcept {
        int64_t ts;
        std::memcpy(&ts, base + i * rs, sizeof(ts));
        return ts;
    };

    // lower_bound: first index where ts >= start_ts
    size_t lo = 0, hi = n;
    while (lo < hi) {
        const size_t mid = lo + (hi - lo) / 2;
        if (ts_at(mid) < start_ts) lo = mid + 1;
        else                       hi = mid;
    }
    const size_t begin_idx = lo;

    // upper_bound: first index where ts > end_ts
    lo = begin_idx; hi = n;
    while (lo < hi) {
        const size_t mid = lo + (hi - lo) / 2;
        if (ts_at(mid) <= end_ts) lo = mid + 1;
        else                      hi = mid;
    }
    const size_t end_idx = lo;

    return {
        Iterator{base + begin_idx * rs, rs, schema},
        Iterator{base + end_idx   * rs, rs, schema},
    };
}

} // namespace query
} // namespace tsdb

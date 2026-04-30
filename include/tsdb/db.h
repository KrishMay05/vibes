#pragma once

#include "iterator.h"
#include "schema.h"
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>

namespace tsdb {

struct Record {
    int64_t     timestamp;
    const void* data;  // payload bytes; layout is defined by the Schema
};

class TimeSeriesDB {
public:
    explicit TimeSeriesDB(const Schema& schema, size_t memory_limit_bytes);
    ~TimeSeriesDB();

    TimeSeriesDB(const TimeSeriesDB&)            = delete;
    TimeSeriesDB& operator=(const TimeSeriesDB&) = delete;
    TimeSeriesDB(TimeSeriesDB&&)                 = delete;
    TimeSeriesDB& operator=(TimeSeriesDB&&)      = delete;

    void put(const std::string& key, int64_t timestamp, const void* data);
    void putBatch(const std::string& key, std::span<const Record> records);

    // Returns [begin, end) iterators for all records in [start_ts, end_ts].
    std::pair<Iterator, Iterator> range(const std::string& key,
                                        int64_t start_ts,
                                        int64_t end_ts);

    void   setMemoryLimit(size_t bytes);
    void   setTTL(int64_t ttl_ns);

    size_t memoryUsage() const;

private:
    struct Impl;
    Impl* impl_;
};

} // namespace tsdb

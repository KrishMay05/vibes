#pragma once

#include <climits>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace tsdb::storage {

struct Series {
    std::vector<uint8_t> buffer;
    size_t               record_count = 0;
    bool                 is_sorted    = true;
    int64_t              min_ts       = INT64_MAX;
    int64_t              max_ts       = INT64_MIN;

    void append(int64_t timestamp, const void* payload, size_t payload_size);

    // Sorts buffer by timestamp in-place using an index permutation.
    void sort_if_needed(size_t record_size);

    // Removes all records with timestamp < cutoff_ts.
    // Buffer must be sorted before calling for correctness.
    void trim_before(int64_t cutoff_ts, size_t record_size);
};

} // namespace tsdb::storage

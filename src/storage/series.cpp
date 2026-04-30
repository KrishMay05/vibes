#include "series.h"

#include <algorithm>
#include <cstring>
#include <numeric>

namespace tsdb::storage {

void Series::append(int64_t timestamp, const void* payload, size_t payload_size) {
    const size_t record_size = sizeof(int64_t) + payload_size;
    const size_t old_size    = buffer.size();
    buffer.resize(old_size + record_size);
    uint8_t* dst = buffer.data() + old_size;
    std::memcpy(dst, &timestamp, sizeof(timestamp));
    std::memcpy(dst + sizeof(timestamp), payload, payload_size);

    if (record_count > 0 && timestamp < max_ts) {
        is_sorted = false;
    }
    if (timestamp < min_ts) min_ts = timestamp;
    if (timestamp > max_ts) max_ts = timestamp;
    ++record_count;
}

void Series::sort_if_needed(size_t record_size) {
    if (is_sorted || record_count == 0) return;

    uint8_t* base = buffer.data();

    // Sort an index array by each record's timestamp, then permute the buffer.
    std::vector<size_t> idx(record_count);
    std::iota(idx.begin(), idx.end(), 0);
    std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) {
        int64_t ta, tb;
        std::memcpy(&ta, base + a * record_size, sizeof(ta));
        std::memcpy(&tb, base + b * record_size, sizeof(tb));
        return ta < tb;
    });

    std::vector<uint8_t> sorted(buffer.size());
    for (size_t i = 0; i < record_count; ++i) {
        std::memcpy(sorted.data() + i * record_size,
                    base + idx[i] * record_size,
                    record_size);
    }
    buffer = std::move(sorted);
    is_sorted = true;

    std::memcpy(&min_ts, buffer.data(), sizeof(min_ts));
    std::memcpy(&max_ts, buffer.data() + (record_count - 1) * record_size, sizeof(max_ts));
}

void Series::trim_before(int64_t cutoff_ts, size_t record_size) {
    if (record_count == 0) return;

    // Find the first record with ts >= cutoff_ts.
    size_t keep_from = record_count;  // default: all expired
    for (size_t i = 0; i < record_count; ++i) {
        int64_t ts;
        std::memcpy(&ts, buffer.data() + i * record_size, sizeof(ts));
        if (ts >= cutoff_ts) {
            keep_from = i;
            break;
        }
    }

    if (keep_from == 0) return;

    if (keep_from == record_count) {
        buffer.clear();
        buffer.shrink_to_fit();
        record_count = 0;
        min_ts = INT64_MAX;
        max_ts = INT64_MIN;
        return;
    }

    const size_t keep_count = record_count - keep_from;
    std::memmove(buffer.data(),
                 buffer.data() + keep_from * record_size,
                 keep_count * record_size);
    buffer.resize(keep_count * record_size);
    buffer.shrink_to_fit();
    record_count = keep_count;

    std::memcpy(&min_ts, buffer.data(), sizeof(min_ts));
    std::memcpy(&max_ts, buffer.data() + (record_count - 1) * record_size, sizeof(max_ts));
}

} // namespace tsdb::storage

#pragma once

#include "schema.h"
#include <cstdint>
#include <cstring>
#include <span>

namespace tsdb {

// Zero-copy view into a raw record buffer; does not own memory.
class RecordView {
public:
    RecordView(const uint8_t* data, const Schema& schema) noexcept
        : data_(data), schema_(schema) {}

    int64_t timestamp() const noexcept {
        int64_t ts;
        std::memcpy(&ts, data_, sizeof(ts));
        return ts;
    }

    template <typename T>
    T get(size_t field_index) const noexcept {
        T val;
        std::memcpy(&val, data_ + schema_.fields[field_index].offset, sizeof(T));
        return val;
    }

    std::span<const uint8_t> raw() const noexcept {
        return {data_, schema_.record_size};
    }

private:
    const uint8_t* data_;
    const Schema&  schema_;
};

} // namespace tsdb

#pragma once

#include "record_view.h"
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace tsdb {

// Forward iterator over a contiguous raw byte buffer of fixed-stride records.
class Iterator {
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type        = RecordView;
    using difference_type   = std::ptrdiff_t;
    using pointer           = void;
    using reference         = RecordView;

    Iterator(const uint8_t* ptr, size_t stride, const Schema& schema) noexcept
        : ptr_(ptr), stride_(stride), schema_(schema) {}

    Iterator& operator++() noexcept {
        ptr_ += stride_;
        return *this;
    }

    Iterator operator++(int) noexcept {
        Iterator tmp = *this;
        ++(*this);
        return tmp;
    }

    RecordView operator*() const noexcept {
        return RecordView{ptr_, schema_};
    }

    bool operator==(const Iterator& other) const noexcept { return ptr_ == other.ptr_; }
    bool operator!=(const Iterator& other) const noexcept { return ptr_ != other.ptr_; }

private:
    const uint8_t* ptr_;
    size_t         stride_;
    const Schema&  schema_;
};

} // namespace tsdb

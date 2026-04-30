#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace tsdb {

enum class FieldType : uint8_t {
    INT32   = 0,
    INT64   = 1,
    FLOAT32 = 2,
    FLOAT64 = 3,
};

constexpr size_t field_type_size(FieldType t) noexcept {
    switch (t) {
        case FieldType::INT32:   return 4;
        case FieldType::INT64:   return 8;
        case FieldType::FLOAT32: return 4;
        case FieldType::FLOAT64: return 8;
    }
    return 0;
}

struct Field {
    std::string name;
    FieldType   type;
    size_t      size;
    size_t      offset;
};

// Immutable schema; offsets are precomputed at construction.
// Record layout: | timestamp (8B) | field_0 | field_1 | ... |
struct Schema {
    std::vector<Field> fields;
    size_t record_size;  // total bytes per record, including 8-byte timestamp

    explicit Schema(std::vector<std::pair<std::string, FieldType>> field_defs);
};

} // namespace tsdb

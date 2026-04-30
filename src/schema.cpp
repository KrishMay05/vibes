#include "tsdb/schema.h"

namespace tsdb {

Schema::Schema(std::vector<std::pair<std::string, FieldType>> field_defs) {
    size_t offset = sizeof(int64_t);  // timestamp occupies the first 8 bytes
    for (auto& [name, type] : field_defs) {
        const size_t sz = field_type_size(type);
        fields.push_back({std::move(name), type, sz, offset});
        offset += sz;
    }
    record_size = offset;
}

} // namespace tsdb

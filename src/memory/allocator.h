#pragma once

#include <memory_resource>

namespace tsdb {
namespace memory {

// Returns the default memory resource (new/delete).
// Replace with a custom arena or slab allocator here when ready.
inline std::pmr::memory_resource* default_resource() noexcept {
    return std::pmr::new_delete_resource();
}

} // namespace memory
} // namespace tsdb

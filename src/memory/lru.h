#pragma once

#include <string>
#include <unordered_map>

namespace tsdb {
namespace memory {

struct LRUNode {
    std::string key;
    LRUNode*    prev = nullptr;
    LRUNode*    next = nullptr;
};

// Doubly-linked-list LRU at key granularity.
// Head = most recently used. Tail = least recently used.
class LRUList {
public:
    LRUList()  = default;
    ~LRUList();

    // Insert key if new, or move it to the front.
    void touch(const std::string& key);

    // Remove key from the list (no-op if absent).
    void remove(const std::string& key);

    // Remove and return the least-recently-used key. Returns "" if empty.
    std::string evict_lru();

    bool   empty() const noexcept { return head_ == nullptr; }
    size_t size()  const noexcept { return map_.size(); }

private:
    LRUNode* head_ = nullptr;
    LRUNode* tail_ = nullptr;
    std::unordered_map<std::string, LRUNode*> map_;

    void unlink(LRUNode* node);
    void push_front(LRUNode* node);
};

} // namespace memory
} // namespace tsdb

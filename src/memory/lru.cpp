#include "lru.h"

namespace tsdb {
namespace memory {

LRUList::~LRUList() {
    LRUNode* node = head_;
    while (node) {
        LRUNode* next = node->next;
        delete node;
        node = next;
    }
}

void LRUList::unlink(LRUNode* node) {
    if (node->prev) node->prev->next = node->next;
    else            head_ = node->next;

    if (node->next) node->next->prev = node->prev;
    else            tail_ = node->prev;

    node->prev = node->next = nullptr;
}

void LRUList::push_front(LRUNode* node) {
    node->next = head_;
    node->prev = nullptr;
    if (head_) head_->prev = node;
    else       tail_ = node;
    head_ = node;
}

void LRUList::touch(const std::string& key) {
    auto it = map_.find(key);
    if (it != map_.end()) {
        unlink(it->second);
        push_front(it->second);
    } else {
        LRUNode* node = new LRUNode{key};
        push_front(node);
        map_.emplace(key, node);
    }
}

void LRUList::remove(const std::string& key) {
    auto it = map_.find(key);
    if (it == map_.end()) return;
    unlink(it->second);
    delete it->second;
    map_.erase(it);
}

std::string LRUList::evict_lru() {
    if (!tail_) return {};
    std::string key = tail_->key;
    remove(key);
    return key;
}

} // namespace memory
} // namespace tsdb

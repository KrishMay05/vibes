# In-Memory Time Series Database (C++ Library)

## Detailed Engineering Specification

---

## 1. System Overview

A high-performance, embedded, in-memory time series database implemented in modern C++ (C++20). The system is designed as a **schema-driven, cache-efficient storage engine** with strict memory bounds and predictable performance.

Primary goals:

* Sub-millisecond range queries
* Deterministic memory usage
* Minimal API surface
* High cache locality

Non-goals:

* No networking layer
* No distributed support
* No persistence (MVP)

---

## 2. Technology Stack

### Language & Standards

* **C++20**

  * Concepts (for schema validation)
  * `std::span` (zero-copy views)
  * `std::pmr` (polymorphic memory resources)

---

### Build System

* **CMake**

  * Targets:

    * `tsdb_static`
    * `tsdb_shared`
    * `tsdb_tests`
    * `tsdb_benchmarks`

---

### Tooling

* Testing: GoogleTest
* Benchmarking: Google Benchmark
* Profiling: `perf`, `valgrind`, `heaptrack`
* Formatting: clang-format
* Static Analysis: clang-tidy

---

## 3. High-Level Architecture

```
+-----------------------+
|   Public API Layer    |
+-----------------------+
           |
           v
+-----------------------+
|   Query Engine        |
+-----------------------+
           |
           v
+-----------------------+
|   Storage Engine      |
|  (Per-Key Segments)   |
+-----------------------+
           |
           v
+-----------------------+
| Memory Manager + LRU  |
+-----------------------+
```

---

## 4. Core Components

### 4.1 TimeSeriesDB (Facade)

Responsibilities:

* API entry point
* Routes operations to storage engine
* Coordinates memory manager and TTL

---

### 4.2 Schema Engine

Defines fixed-size layout for records.

#### Internal Representation

```cpp
struct Field {
    FieldType type;
    size_t size;
    size_t offset;
};

struct Schema {
    std::vector<Field> fields;
    size_t record_size; // includes timestamp
};
```

#### Key Design Decisions:

* Precompute offsets at initialization
* Align fields to avoid padding penalties
* Store schema as immutable

---

### 4.3 Record Layout (Critical for Performance)

Each record is stored as a contiguous byte block:

```
| timestamp (8B) | field_1 | field_2 | ... | field_n |
```

* Stored in a **single contiguous buffer**
* No pointers inside records
* Enables:

  * SIMD scanning (future)
  * Cache-line efficiency
  * Zero-copy reads

---

### 4.4 Storage Engine

#### Per-Key Structure

```cpp
struct Series {
    std::vector<uint8_t> buffer;   // raw bytes
    size_t record_count;

    bool is_sorted;
    int64_t min_ts;
    int64_t max_ts;
};
```

#### Design Decisions:

* Use `std::vector<uint8_t>` instead of structs

  * Maximizes control over layout
* Append-only writes
* Avoid per-record allocations

---

### 4.5 Lazy Sorting Mechanism

Each `Series` maintains:

* `is_sorted` flag

#### On Insert:

* Append to buffer
* Set `is_sorted = false`

#### On Query:

* If not sorted:

  * Sort using custom comparator on timestamp
  * Update flag

#### Sorting Algorithm:

* `std::sort` with pointer arithmetic
* Comparator extracts timestamp directly from byte buffer

---

### 4.6 Query Engine

#### Range Query Flow:

1. Lookup key in hashmap
2. Apply TTL cleanup
3. Ensure sorted
4. Binary search:

   * Lower bound (start)
   * Upper bound (end)
5. Return iterator range

---

### 4.7 Iterator Design

Custom iterator over raw buffer:

```cpp
class Iterator {
    uint8_t* ptr;
    size_t stride;

public:
    void operator++();
    RecordView operator*();
};
```

#### RecordView:

* Lightweight wrapper using `std::span<uint8_t>`
* Provides typed access via schema offsets

---

## 5. Memory Management System

### 5.1 Memory Model

Tracked memory:

* Raw buffers (primary)
* Hashmap entries
* LRU nodes

Approximate accounting:

```cpp
total_memory = sum(series.buffer.capacity()) + metadata
```

---

### 5.2 Memory Resource Strategy

Use `std::pmr::memory_resource`:

* Default: `new_delete_resource`
* Optional: custom arena allocator

Future:

* Slab allocator for fixed-size records

---

### 5.3 LRU Cache Design

```cpp
struct LRUNode {
    std::string key;
    LRUNode* prev;
    LRUNode* next;
};
```

Components:

* `unordered_map<string, LRUNode*>`
* Doubly linked list

---

### 5.4 Eviction Algorithm

On insert:

```text
1. Insert record
2. Apply TTL cleanup
3. While memory > limit:
    evict(LRU_tail)
```

Eviction:

* Remove entire `Series`
* Free buffer
* Update memory counter

---

### 5.5 Recency Bias

* TTL ensures old data removed first
* LRU operates at key level only
* Recent timestamps indirectly preserved

---

## 6. Retention (TTL) System

### Implementation

Each `Series`:

* Stores `max_ts`

Global:

* `ttl_ns`

### Cleanup Strategy

Triggered:

* On insert
* On query

#### Algorithm:

* Scan from beginning (oldest records)
* Remove records older than `(current_time - ttl)`

Optimization:

* Only scan until first valid timestamp

---

## 7. Concurrency Design (Planned)

### MVP

* Single-threaded

---

### Future Design

#### Per-Key Locking

```cpp
std::unordered_map<string, std::shared_mutex>
```

* Writes: exclusive lock
* Reads: shared lock

---

#### Lock-Free Reads (Advanced)

* Versioned buffers (copy-on-write)
* Readers access immutable snapshot

---

## 8. API Layer

### Header Design

```cpp
class TimeSeriesDB {
public:
    explicit TimeSeriesDB(const Schema&, size_t memory_limit);

    void put(const std::string&, int64_t, const void*);
    void putBatch(const std::string&, std::span<const Record>);

    Iterator range(const std::string&, int64_t, int64_t);

    void setMemoryLimit(size_t);
    void setTTL(int64_t);

    size_t memoryUsage() const;
};
```

---

## 9. Project Structure

```
tsdb/
├── include/
│   └── tsdb/
│       ├── db.h
│       ├── schema.h
│       ├── iterator.h
│       └── record_view.h
│
├── src/
│   ├── db.cpp
│   ├── storage/
│   │   ├── series.cpp
│   │   └── lsm_segment.cpp
│   ├── memory/
│   │   ├── lru.cpp
│   │   └── allocator.cpp
│   ├── query/
│   │   └── range_query.cpp
│   └── ttl/
│       └── retention.cpp
│
├── tests/
├── benchmarks/
├── CMakeLists.txt
```

---

## 10. Performance Considerations

### Cache Efficiency

* Contiguous memory per series
* No pointer chasing inside records

### Insert Path

* O(1) append
* Minimal branching

### Query Path

* Binary search + sequential scan
* Prefetch-friendly

---

## 11. Benchmark Plan

### Compare Against:

* Naive vector-of-structs implementation
* `std::map` based approach

### Metrics:

* Insert throughput
* Range query latency
* Memory usage

---

## 12. Future Enhancements

* SIMD-accelerated filtering
* Compression (delta encoding timestamps)
* Downsampling layers
* Custom memory pools
* GPU acceleration (long-term)

---

## 13. Key Differentiators

* Schema-driven byte-level memory control
* Deterministic memory footprint
* Hybrid LRU + TTL eviction model
* Iterator-first API
* Cache-optimized storage layout

---

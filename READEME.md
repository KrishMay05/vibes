# tsdb — In-Memory Time Series Database

A high-performance, embedded, in-memory time series database in C++20. Schema-driven, cache-efficient storage with strict memory bounds and predictable performance.

## Features

- Sub-millisecond range queries via binary search over sorted contiguous buffers
- Hybrid LRU + TTL eviction for deterministic memory usage
- Zero-copy `Iterator` / `RecordView` API using `std::span`
- Lazy sort-on-query — inserts are O(1) appends regardless of timestamp order
- Batch insert (`putBatch`) for high-throughput ingestion
- Static and shared library targets (`tsdb_static`, `tsdb_shared`)

## Non-goals (MVP)

- No networking layer
- No persistence — all data is lost on process exit
- No distributed support
- Single-threaded only (per-key locking planned)

## Requirements

- C++20-capable compiler (Apple Clang 17+, GCC 12+)
- CMake ≥ 3.20
- GoogleTest (for tests)
- Google Benchmark (optional, for benchmarks)

Install dependencies on macOS:
```
brew install cmake googletest google-benchmark
```

## Build

```bash
cmake -B build
cmake --build build
```

To also build benchmarks:
```bash
cmake -B build -DTSDB_BUILD_BENCHMARKS=ON
cmake --build build
```

## Run Tests

```bash
cd build && ctest --output-on-failure
```

## API Reference

### Schema

Define your record layout before constructing the database. Every record has an implicit 8-byte timestamp prepended.

```cpp
#include "tsdb/schema.h"
using namespace tsdb;

// Supported field types
// FieldType::INT32   — 4 bytes
// FieldType::INT64   — 8 bytes
// FieldType::FLOAT32 — 4 bytes
// FieldType::FLOAT64 — 8 bytes

Schema schema({
    {"temperature", FieldType::FLOAT64},
    {"pressure",    FieldType::FLOAT32},
    {"status",      FieldType::INT32},
});
// Record layout: | timestamp (8B) | temperature (8B) | pressure (4B) | status (4B) |
```

Offsets are precomputed at construction; the schema is immutable after that.

### TimeSeriesDB

```cpp
#include "tsdb/db.h"
using namespace tsdb;

// Construct with schema and maximum memory budget
TimeSeriesDB db(schema, 64 << 20);  // 64 MB limit

// --- Writing ---

// Single record: pass a pointer to the raw field bytes (matching the schema layout)
struct Payload { double temperature; float pressure; int32_t status; };
Payload p{23.5, 1013.25f, 1};
db.put("sensor_1", /*timestamp_ns=*/1'000'000, &p);

// Batch insert (lower overhead per record)
std::vector<Record> records = {
    {1'000'000, &p},
    {2'000'000, &p},
};
db.putBatch("sensor_1", std::span<const Record>(records));

// --- Reading ---

// range() returns [begin, end) covering all records with timestamp in [start_ts, end_ts]
auto [begin, end] = db.range("sensor_1", 1'000'000, 5'000'000);
for (auto it = begin; it != end; ++it) {
    auto rec = *it;                          // RecordView — zero-copy
    int64_t ts          = rec.timestamp();
    double  temperature = rec.get<double>(0);
    float   pressure    = rec.get<float>(1);
    int32_t status      = rec.get<int32_t>(2);
}

// --- Memory & retention ---

db.setMemoryLimit(128 << 20);  // change limit at runtime
db.setTTL(60'000'000'000LL);   // 60 seconds in nanoseconds; 0 = no TTL
size_t used = db.memoryUsage(); // current bytes consumed
```

### RecordView

`RecordView` is a non-owning view into the raw record buffer. Accessing it after the owning `TimeSeriesDB` is destroyed or after an eviction triggered by a subsequent `put` is undefined behaviour — copy values out of the loop if you need them to outlive iteration.

## Memory Management

Memory is bounded by the limit passed to the constructor (or updated via `setMemoryLimit`). When a `put` would exceed the limit the engine evicts the least-recently-used series in its entirety until enough space is free.

TTL (`setTTL`) provides a complementary retention mechanism: records whose timestamp is older than `now - ttl_ns` are trimmed on every insert and query. This ensures recent data is preserved under eviction pressure even for keys that happen to be used infrequently.

## Architecture

```
Public API (TimeSeriesDB)
    └── Query Engine — binary search over sorted byte buffer
        └── Storage Engine — per-key contiguous byte buffer (Series)
            └── Memory Manager — hybrid LRU eviction + TTL retention
```

Each `Series` is a flat `std::vector<uint8_t>`. Records are appended in O(1). A sort is performed lazily on the first range query after any out-of-order insert, using a comparator that reads timestamps directly from the raw buffer.

## Project Structure

```
tsdb/
├── include/tsdb/
│   ├── db.h          — TimeSeriesDB public API
│   ├── schema.h      — Schema, Field, FieldType
│   ├── iterator.h    — forward Iterator over raw buffer
│   └── record_view.h — zero-copy RecordView
├── src/
│   ├── db.cpp
│   ├── schema.cpp
│   ├── storage/      — Series (per-key byte buffer)
│   ├── memory/       — LRU cache
│   ├── query/        — range_query implementation
│   └── ttl/          — retention / TTL cleanup
├── tests/            — GoogleTest suite
├── benchmarks/       — Google Benchmark targets
└── CMakeLists.txt
```

## Benchmarks

```bash
cmake -B build -DTSDB_BUILD_BENCHMARKS=ON
cmake --build build
./build/benchmarks/bench_insert
./build/benchmarks/bench_query
```

Benchmarks cover sequential inserts, out-of-order inserts, batch inserts, and range queries over varying window sizes.

## Future Enhancements

- Per-key shared/exclusive locking for concurrent access
- SIMD-accelerated field filtering
- Delta-encoded timestamp compression
- Downsampling / rollup layers
- Custom slab allocator for fixed-size records

See [project_spec.md](project_spec.md) for the full engineering specification.

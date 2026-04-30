#include <benchmark/benchmark.h>
#include "tsdb/db.h"

using namespace tsdb;

static Schema f64_schema() {
    return Schema({{"value", FieldType::FLOAT64}});
}

static TimeSeriesDB* make_populated_db(int64_t n) {
    auto* db = new TimeSeriesDB(f64_schema(), 512 << 20);
    double v  = 1.0;
    for (int64_t ts = 0; ts < n; ++ts) db->put("sensor", ts, &v);
    return db;
}

static void BM_RangeQuerySmall(benchmark::State& state) {
    // 1 % window over 100k records
    std::unique_ptr<TimeSeriesDB> db(make_populated_db(100'000));
    for (auto _ : state) {
        auto [begin, end] = db->range("sensor", 10'000, 10'999);
        int64_t n = 0;
        for (auto it = begin; it != end; ++it) {
            benchmark::DoNotOptimize((*it).timestamp());
            ++n;
        }
        benchmark::DoNotOptimize(n);
    }
    state.SetItemsProcessed(state.iterations() * 1'000);
}
BENCHMARK(BM_RangeQuerySmall);

static void BM_RangeQueryLarge(benchmark::State& state) {
    // 10 % window over 100k records
    std::unique_ptr<TimeSeriesDB> db(make_populated_db(100'000));
    for (auto _ : state) {
        auto [begin, end] = db->range("sensor", 0, 9'999);
        int64_t n = 0;
        for (auto it = begin; it != end; ++it) {
            benchmark::DoNotOptimize((*it).timestamp());
            ++n;
        }
        benchmark::DoNotOptimize(n);
    }
    state.SetItemsProcessed(state.iterations() * 10'000);
}
BENCHMARK(BM_RangeQueryLarge);

BENCHMARK_MAIN();

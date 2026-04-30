#include <benchmark/benchmark.h>
#include "tsdb/db.h"

using namespace tsdb;

static Schema f64_schema() {
    return Schema({{"value", FieldType::FLOAT64}});
}

static void BM_PutSequential(benchmark::State& state) {
    TimeSeriesDB db(f64_schema(), 256 << 20);
    double v   = 3.14;
    int64_t ts = 0;
    for (auto _ : state) {
        db.put("sensor", ts++, &v);
    }
    state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_PutSequential);

static void BM_PutOutOfOrder(benchmark::State& state) {
    TimeSeriesDB db(f64_schema(), 256 << 20);
    double v   = 1.0;
    int64_t ts = 0;
    for (auto _ : state) {
        // Alternate between advancing and inserting older timestamps.
        db.put("sensor", ts % 2 == 0 ? ts : ts - 1, &v);
        ++ts;
    }
    state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_PutOutOfOrder);

static void BM_PutBatch(benchmark::State& state) {
    TimeSeriesDB db(f64_schema(), 256 << 20);
    constexpr size_t kBatch = 1'000;
    std::vector<double>  vals(kBatch, 1.0);
    std::vector<Record>  recs(kBatch);
    int64_t base = 0;
    for (auto _ : state) {
        for (size_t i = 0; i < kBatch; ++i) recs[i] = {base + (int64_t)i, &vals[i]};
        db.putBatch("sensor", std::span<const Record>(recs));
        base += kBatch;
    }
    state.SetItemsProcessed(state.iterations() * kBatch);
}
BENCHMARK(BM_PutBatch);

BENCHMARK_MAIN();

#include <gtest/gtest.h>
#include "tsdb/schema.h"
#include "../src/storage/series.h"

#include <cstring>

using namespace tsdb;
using namespace tsdb::storage;

static Schema f64_schema() {
    return Schema({{"value", FieldType::FLOAT64}});
}

TEST(SeriesTest, AppendUpdatesMetadata) {
    auto s = f64_schema();
    Series sr;
    double v = 3.14;
    sr.append(1000, &v, sizeof(v));
    EXPECT_EQ(sr.record_count, 1u);
    EXPECT_EQ(sr.min_ts, 1000);
    EXPECT_EQ(sr.max_ts, 1000);
    EXPECT_TRUE(sr.is_sorted);
}

TEST(SeriesTest, OutOfOrderMarksUnsorted) {
    auto s = f64_schema();
    Series sr;
    double v = 0.0;
    sr.append(200, &v, sizeof(v));
    sr.append(100, &v, sizeof(v));
    EXPECT_FALSE(sr.is_sorted);
}

TEST(SeriesTest, SortRestoresOrder) {
    auto s = f64_schema();
    Series sr;
    double v = 0.0;
    for (int64_t ts : {300, 100, 200}) sr.append(ts, &v, sizeof(v));
    sr.sort_if_needed(s.record_size);
    EXPECT_TRUE(sr.is_sorted);

    int64_t t[3];
    for (int i = 0; i < 3; ++i)
        std::memcpy(&t[i], sr.buffer.data() + i * s.record_size, sizeof(t[i]));
    EXPECT_EQ(t[0], 100);
    EXPECT_EQ(t[1], 200);
    EXPECT_EQ(t[2], 300);
}

TEST(SeriesTest, TrimBeforeRemovesOldRecords) {
    auto s = f64_schema();
    Series sr;
    double v = 0.0;
    for (int64_t ts : {100, 200, 300, 400, 500}) sr.append(ts, &v, sizeof(v));
    sr.sort_if_needed(s.record_size);
    sr.trim_before(300, s.record_size);
    EXPECT_EQ(sr.record_count, 3u);
    EXPECT_EQ(sr.min_ts, 300);
    EXPECT_EQ(sr.max_ts, 500);
}

TEST(SeriesTest, TrimBeforeAllExpired) {
    auto s = f64_schema();
    Series sr;
    double v = 0.0;
    for (int64_t ts : {10, 20, 30}) sr.append(ts, &v, sizeof(v));
    sr.sort_if_needed(s.record_size);
    sr.trim_before(9999, s.record_size);
    EXPECT_EQ(sr.record_count, 0u);
    EXPECT_TRUE(sr.buffer.empty());
}

TEST(SeriesTest, TrimBeforeNothingExpired) {
    auto s = f64_schema();
    Series sr;
    double v = 0.0;
    for (int64_t ts : {100, 200, 300}) sr.append(ts, &v, sizeof(v));
    sr.sort_if_needed(s.record_size);
    sr.trim_before(50, s.record_size);
    EXPECT_EQ(sr.record_count, 3u);
}

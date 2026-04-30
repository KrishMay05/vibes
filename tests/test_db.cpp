#include <gtest/gtest.h>
#include "tsdb/db.h"

#include <vector>

using namespace tsdb;

static Schema f64_schema() {
    return Schema({{"value", FieldType::FLOAT64}});
}

TEST(DBTest, PutAndRangeReturnsCorrectRecords) {
    TimeSeriesDB db(f64_schema(), 1 << 20);

    for (int64_t ts = 1; ts <= 5; ++ts) {
        double v = static_cast<double>(ts) * 1.5;
        db.put("s1", ts * 1000, &v);
    }

    auto [begin, end] = db.range("s1", 2000, 4000);
    int count = 0;
    for (auto it = begin; it != end; ++it) ++count;
    EXPECT_EQ(count, 3);
}

TEST(DBTest, MissingKeyReturnsEmptyRange) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    auto [begin, end] = db.range("no_such_key", 0, 1000);
    EXPECT_EQ(begin, end);
}

TEST(DBTest, OutOfOrderInsertsAreSortedOnQuery) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    double v = 1.0;
    db.put("s", 300, &v);
    db.put("s", 100, &v);
    db.put("s", 200, &v);

    auto [begin, end] = db.range("s", 100, 300);
    std::vector<int64_t> ts;
    for (auto it = begin; it != end; ++it) ts.push_back((*it).timestamp());
    ASSERT_EQ(ts.size(), 3u);
    EXPECT_EQ(ts[0], 100);
    EXPECT_EQ(ts[1], 200);
    EXPECT_EQ(ts[2], 300);
}

TEST(DBTest, FieldValuesArePreserved) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    double v = 42.5;
    db.put("s", 1000, &v);

    auto [begin, end] = db.range("s", 1000, 1000);
    ASSERT_NE(begin, end);
    EXPECT_DOUBLE_EQ((*begin).get<double>(0), 42.5);
}

TEST(DBTest, MemoryUsageIncreasesOnInsert) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    EXPECT_EQ(db.memoryUsage(), 0u);
    double v = 1.0;
    db.put("s", 1, &v);
    EXPECT_GT(db.memoryUsage(), 0u);
}

TEST(DBTest, PutBatchInsertsAllRecords) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    double vals[3] = {1.0, 2.0, 3.0};
    Record records[3] = {{100, &vals[0]}, {200, &vals[1]}, {300, &vals[2]}};
    db.putBatch("s", std::span<const Record>(records, 3));

    auto [begin, end] = db.range("s", 100, 300);
    int count = 0;
    for (auto it = begin; it != end; ++it) ++count;
    EXPECT_EQ(count, 3);
}

TEST(DBTest, LRUEvictsUnderMemoryPressure) {
    // Very small limit — forces eviction.
    TimeSeriesDB db(f64_schema(), 128);
    double v = 0.0;
    // Write to many distinct keys; eviction will drop old ones.
    for (int i = 0; i < 50; ++i) {
        db.put("key" + std::to_string(i), i, &v);
    }
    EXPECT_LE(db.memoryUsage(), 128u);
}

TEST(DBTest, SetMemoryLimitTriggersEviction) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    double v = 0.0;
    for (int i = 0; i < 20; ++i) {
        db.put("k" + std::to_string(i), i, &v);
    }
    db.setMemoryLimit(0);
    EXPECT_EQ(db.memoryUsage(), 0u);
}

TEST(DBTest, MultipleKeys) {
    TimeSeriesDB db(f64_schema(), 1 << 20);
    double v = 1.0;
    db.put("a", 1, &v);
    db.put("b", 2, &v);

    auto [a0, a1] = db.range("a", 1, 1);
    auto [b0, b1] = db.range("b", 2, 2);
    EXPECT_NE(a0, a1);
    EXPECT_NE(b0, b1);
}

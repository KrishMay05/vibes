#include <gtest/gtest.h>
#include "tsdb/iterator.h"
#include "tsdb/schema.h"

#include <cstring>
#include <vector>

using namespace tsdb;

TEST(IteratorTest, TraversesAllRecords) {
    Schema schema({{"val", FieldType::FLOAT64}});
    const size_t rs = schema.record_size;

    int64_t timestamps[] = {10, 20, 30};
    double  vals[]       = {1.1, 2.2, 3.3};

    std::vector<uint8_t> buf(3 * rs);
    for (int i = 0; i < 3; ++i) {
        uint8_t* p = buf.data() + i * rs;
        std::memcpy(p,     &timestamps[i], sizeof(int64_t));
        std::memcpy(p + 8, &vals[i],       sizeof(double));
    }

    Iterator begin{buf.data(),        rs, schema};
    Iterator end  {buf.data() + 3*rs, rs, schema};

    int i = 0;
    for (auto it = begin; it != end; ++it, ++i) {
        EXPECT_EQ((*it).timestamp(),       timestamps[i]);
        EXPECT_DOUBLE_EQ((*it).get<double>(0), vals[i]);
    }
    EXPECT_EQ(i, 3);
}

TEST(IteratorTest, EmptyRangeBeginEqualsEnd) {
    Schema schema({{"val", FieldType::FLOAT64}});
    std::vector<uint8_t> buf(schema.record_size);
    Iterator begin{buf.data(), schema.record_size, schema};
    Iterator end  {buf.data(), schema.record_size, schema};
    EXPECT_EQ(begin, end);
}

TEST(IteratorTest, RawSpanSize) {
    Schema schema({{"val", FieldType::FLOAT64}});
    std::vector<uint8_t> buf(schema.record_size, 0);
    Iterator it{buf.data(), schema.record_size, schema};
    EXPECT_EQ((*it).raw().size(), schema.record_size);
}

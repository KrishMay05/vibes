#include <gtest/gtest.h>
#include "tsdb/schema.h"

using namespace tsdb;

TEST(SchemaTest, EmptySchema) {
    Schema s({});
    EXPECT_EQ(s.record_size, 8u);
    EXPECT_TRUE(s.fields.empty());
}

TEST(SchemaTest, SingleField) {
    Schema s({{"value", FieldType::FLOAT64}});
    ASSERT_EQ(s.fields.size(), 1u);
    EXPECT_EQ(s.fields[0].offset, 8u);
    EXPECT_EQ(s.fields[0].size,   8u);
    EXPECT_EQ(s.record_size, 16u);
}

TEST(SchemaTest, MultipleFields) {
    Schema s({
        {"price",  FieldType::FLOAT64},
        {"volume", FieldType::INT32},
    });
    ASSERT_EQ(s.fields.size(), 2u);
    EXPECT_EQ(s.fields[0].offset, 8u);
    EXPECT_EQ(s.fields[1].offset, 16u);
    EXPECT_EQ(s.record_size, 20u);
}

TEST(SchemaTest, AllFieldTypes) {
    Schema s({
        {"a", FieldType::INT32},
        {"b", FieldType::INT64},
        {"c", FieldType::FLOAT32},
        {"d", FieldType::FLOAT64},
    });
    EXPECT_EQ(s.fields[0].size, 4u);
    EXPECT_EQ(s.fields[1].size, 8u);
    EXPECT_EQ(s.fields[2].size, 4u);
    EXPECT_EQ(s.fields[3].size, 8u);
    EXPECT_EQ(s.record_size, 8u + 4u + 8u + 4u + 8u);
}

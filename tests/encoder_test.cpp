#include "protocol/encoder.hpp"

#include <gtest/gtest.h>

using namespace inmemdb::protocol;

TEST(Encoder, Basic) {
    EXPECT_EQ(SimpleString("OK"), "+OK\r\n");
    EXPECT_EQ(Integer(42), ":42\r\n");
    EXPECT_EQ(BulkString("hi"), "$2\r\nhi\r\n");
    EXPECT_EQ(NullBulk(), "$-1\r\n");
    EXPECT_EQ(Array({Integer(1), NullBulk()}), "*2\r\n:1\r\n$-1\r\n");
}

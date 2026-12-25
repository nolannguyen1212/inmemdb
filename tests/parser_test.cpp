#include "protocol/parser.hpp"

#include <gtest/gtest.h>

using namespace inmemdb::protocol;

namespace {

const char* kSamples[] = {
    "*3\r\n$3\r\nSET\r\n$3\r\nfoo\r\n$3\r\nbar\r\n",
    "*1\r\n$4\r\nPING\r\n",
    "*2\r\n$3\r\nGET\r\n$0\r\n\r\n",
    "*2\r\n$4\r\nECHO\r\n$6\r\na\r\nb\r\n\r\n",
};

}  // namespace

TEST(Parser, Basic) {
    auto result =
        ParseCommand("*3\r\n$3\r\nSET\r\n$3\r\nfoo\r\n$3\r\nbar\r\n");
    ASSERT_EQ(result.status, ParseStatus::kOk);
    EXPECT_EQ(result.args,
              (std::vector<std::string>{"SET", "foo", "bar"}));
    EXPECT_EQ(result.consumed, 31u);
}

TEST(Parser, TwoCommandsStuckTogether) {
    std::string buffer = "*1\r\n$4\r\nPING\r\n*1\r\n$4\r\nPONG\r\n";

    auto first = ParseCommand(buffer);
    ASSERT_EQ(first.status, ParseStatus::kOk);
    EXPECT_EQ(first.args[0], "PING");
    EXPECT_EQ(first.consumed, buffer.size() / 2);

    auto second = ParseCommand(buffer.substr(first.consumed));
    ASSERT_EQ(second.status, ParseStatus::kOk);
    EXPECT_EQ(second.args[0], "PONG");
}

TEST(Parser, EmptyAndBinaryBulk) {
    auto binary = ParseCommand("*2\r\n$4\r\nECHO\r\n$6\r\na\r\nb\r\n\r\n");
    ASSERT_EQ(binary.status, ParseStatus::kOk);
    EXPECT_EQ(binary.args[1], "a\r\nb\r\n");

    auto empty = ParseCommand("*2\r\n$3\r\nGET\r\n$0\r\n\r\n");
    ASSERT_EQ(empty.status, ParseStatus::kOk);
    EXPECT_EQ(empty.args[1], "");
}

TEST(Parser, ZeroOrNegativeElementCountIsEmptyCommand) {
    auto zero = ParseCommand("*0\r\n");
    EXPECT_EQ(zero.status, ParseStatus::kOk);
    EXPECT_EQ(zero.consumed, 4u);
    EXPECT_TRUE(zero.args.empty());

    auto negative = ParseCommand("*-1\r\n");
    EXPECT_EQ(negative.status, ParseStatus::kOk);
    EXPECT_EQ(negative.consumed, 5u);
    EXPECT_TRUE(negative.args.empty());
}

TEST(Parser, NeedMoreWhenIncomplete) {
    EXPECT_EQ(ParseCommand("").status, ParseStatus::kNeedMore);
    EXPECT_EQ(ParseCommand("*").status, ParseStatus::kNeedMore);
    EXPECT_EQ(ParseCommand("*3\r").status, ParseStatus::kNeedMore);
    EXPECT_EQ(ParseCommand("*1\r\n$3\r\nab").status,
              ParseStatus::kNeedMore);
    EXPECT_EQ(ParseCommand("*1\r\n$3\r\nabc\r").status,
              ParseStatus::kNeedMore);
}

TEST(Parser, Errors) {
    EXPECT_EQ(ParseCommand("*abc\r\n").status, ParseStatus::kError);
    EXPECT_EQ(ParseCommand("*3abc\r\n").status, ParseStatus::kError);
    EXPECT_EQ(ParseCommand("*\r\n").status, ParseStatus::kError);
    EXPECT_EQ(ParseCommand("*1\r\n$-5\r\n").status, ParseStatus::kError);
    EXPECT_EQ(ParseCommand("*1\r\nX\r\n").status, ParseStatus::kError);
    EXPECT_EQ(ParseCommand("*1\r\n$3\r\nabcXY").status,
              ParseStatus::kError);
    EXPECT_EQ(ParseCommand("PING\r\n").status, ParseStatus::kError);
}

TEST(Parser, ErrorHasMessage) {
    auto result = ParseCommand("*abc\r\n");
    ASSERT_EQ(result.status, ParseStatus::kError);
    EXPECT_FALSE(result.error.empty());
}

TEST(Parser, ArgsAreEmptyUnlessOk) {
    auto need_more = ParseCommand("*2\r\n$3\r\nGET\r\n");
    EXPECT_EQ(need_more.status, ParseStatus::kNeedMore);
    EXPECT_TRUE(need_more.args.empty());

    auto error = ParseCommand("*2\r\n$3\r\nGET\r\nX\r\n");
    EXPECT_EQ(error.status, ParseStatus::kError);
    EXPECT_TRUE(error.args.empty());
}

TEST(Parser, SplitAtEveryByte) {
    for (const char* sample : kSamples) {
        std::string buffer = sample;

        auto full = ParseCommand(buffer);
        ASSERT_EQ(full.status, ParseStatus::kOk) << sample;
        ASSERT_EQ(full.consumed, buffer.size());

        for (size_t cut = 0; cut < buffer.size(); ++cut) {
            auto partial = ParseCommand(buffer.substr(0, cut));
            EXPECT_EQ(partial.status, ParseStatus::kNeedMore)
                << "cut at " << cut << " of " << sample;
        }
    }
}

TEST(Parser, FeedOneByteAtATime) {
    std::string expected = kSamples[0];
    std::string received;

    size_t completed_at = 0;
    ParseResult result;
    for (size_t i = 0; i < expected.size(); ++i) {
        received.push_back(expected[i]);
        result = ParseCommand(received);
        if (result.status != ParseStatus::kNeedMore) {
            completed_at = i;
            break;
        }
    }

    EXPECT_EQ(result.status, ParseStatus::kOk);
    EXPECT_EQ(completed_at, expected.size() - 1);
    EXPECT_EQ(result.args,
              (std::vector<std::string>{"SET", "foo", "bar"}));
}

#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <string_view>

TEST(ParserTest, TrackingNumberDoesNotLeakIntoTimestamp) {
    constexpr std::array<std::byte, 11> bytes{
        std::byte{'A'}, std::byte{0}, std::byte{0}, std::byte{0xFF}, std::byte{0xFF}};
    const auto header = ITCH::Parser::parse_header(bytes);
    EXPECT_EQ(header.tracking_number, 0xFFFF);
    EXPECT_EQ(header.timestamp, 0u);
}

TEST(ParserTest, MaxTimestampDoesNotAffectTrackingNumber) {
    constexpr std::array bytes = {
        std::byte{'A'}, std::byte{0}, std::byte{0}, std::byte{0}, std::byte{0},
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF},
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}};
    const auto header = ITCH::Parser::parse_header(bytes);
    EXPECT_EQ(header.tracking_number, 0u);
    EXPECT_EQ(header.timestamp, 0xFFFFFFFFFFFFULL);
}

TEST(ParserTest, ParseHeaderWithUnalignedTrackingAndTimestamp) {
    alignas(8) constexpr std::array bytes = {
        std::byte{'S'}, std::byte{0x12}, std::byte{0x34},
        std::byte{0xAB}, std::byte{0xCD},
        std::byte{0x12}, std::byte{0x34}, std::byte{0x56},
        std::byte{0x78}, std::byte{0x9A}, std::byte{0xBC}};
    const auto header = ITCH::Parser::parse_header(bytes);
    EXPECT_EQ(header.message_type, 'S');
    EXPECT_EQ(header.stock_locate, 0x1234);
    EXPECT_EQ(header.tracking_number, 0xABCD);
    EXPECT_EQ(header.timestamp, 0x123456789ABCULL);
}

TEST(ParserTest, ParseBuyOrder) {
    constexpr std::array raw_message = {
        std::byte{0x41},

        std::byte{0x00}, std::byte{0x01},

        std::byte{0x00}, std::byte{0x2A},

        std::byte{0x1F}, std::byte{0x1A}, std::byte{0xCE}, std::byte{0xD9},
        std::byte{0xF0}, std::byte{0x00},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
        std::byte{0x07}, std::byte{0x5B}, std::byte{0xCD}, std::byte{0x15},

        std::byte{0x42},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x64},

        std::byte{0x41}, std::byte{0x41}, std::byte{0x50}, std::byte{0x4C},
        std::byte{0x20}, std::byte{0x20}, std::byte{0x20}, std::byte{0x20},

        std::byte{0x00}, std::byte{0x16}, std::byte{0xED}, std::byte{0x24}};

    const ITCH::AddOrderMessage add_order_message =
        ITCH::Parser::parse_add_order(raw_message);

    EXPECT_EQ(add_order_message.msg_header.message_type, 'A');
    EXPECT_EQ(add_order_message.msg_header.stock_locate, 1);
    EXPECT_EQ(add_order_message.msg_header.tracking_number, 42);
    EXPECT_EQ(add_order_message.msg_header.timestamp, 34'200'000'000'000ULL);
    EXPECT_EQ(add_order_message.order_reference_number, 123'456'789ULL);
    EXPECT_EQ(add_order_message.buy_sell_indicator, 'B');
    EXPECT_EQ(add_order_message.shares, 100u);
    EXPECT_EQ(std::string_view(add_order_message.stock.data(), 8),
              std::string_view("AAPL    "));
    EXPECT_EQ(add_order_message.price, 1'502'500u);
}

TEST(ParserTest, ParseSellOrder) {
    constexpr std::array raw_message = {
        std::byte{0x41},

        std::byte{0x00}, std::byte{0x01},

        std::byte{0x00}, std::byte{0x2A},

        std::byte{0x1F}, std::byte{0x1A}, std::byte{0xCE}, std::byte{0xD9},
        std::byte{0xF0}, std::byte{0x00},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
        std::byte{0x07}, std::byte{0x5B}, std::byte{0xCD}, std::byte{0x15},

        std::byte{0x53},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x64},

        std::byte{0x41}, std::byte{0x41}, std::byte{0x50}, std::byte{0x4C},
        std::byte{0x20}, std::byte{0x20}, std::byte{0x20}, std::byte{0x20},

        std::byte{0x00}, std::byte{0x16}, std::byte{0xED}, std::byte{0x24}};

    const ITCH::AddOrderMessage add_order_message =
        ITCH::Parser::parse_add_order(raw_message);

    EXPECT_EQ(add_order_message.buy_sell_indicator, 'S');
}

TEST(ParserTest, ParseFullLengthSymbol) {
    constexpr std::array raw_message = {
        std::byte{0x41},

        std::byte{0x00}, std::byte{0x01},

        std::byte{0x00}, std::byte{0x2A},

        std::byte{0x1F}, std::byte{0x1A}, std::byte{0xCE}, std::byte{0xD9},
        std::byte{0xF0}, std::byte{0x00},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
        std::byte{0x07}, std::byte{0x5B}, std::byte{0xCD}, std::byte{0x15},

        std::byte{0x53},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x64},

        std::byte{0x41}, std::byte{0x41}, std::byte{0x50}, std::byte{0x4C},
        std::byte{0x47}, std::byte{0x4f}, std::byte{0x4f}, std::byte{0x47},

        std::byte{0x00}, std::byte{0x16}, std::byte{0xED}, std::byte{0x24}};

    const ITCH::AddOrderMessage add_order_message =
        ITCH::Parser::parse_add_order(raw_message);

    EXPECT_EQ(std::string_view(add_order_message.stock.data(), 8),
              std::string_view("AAPLGOOG"));
}

TEST(ParserTest, ParsePaddedSymbol) {
    constexpr std::array raw_message = {
        std::byte{0x41},

        std::byte{0x00}, std::byte{0x01},

        std::byte{0x00}, std::byte{0x2A},

        std::byte{0x1F}, std::byte{0x1A}, std::byte{0xCE}, std::byte{0xD9},
        std::byte{0xF0}, std::byte{0x00},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
        std::byte{0x07}, std::byte{0x5B}, std::byte{0xCD}, std::byte{0x15},

        std::byte{0x53},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x64},

        std::byte{0x41}, std::byte{0x41}, std::byte{0x50}, std::byte{0x4C},
        std::byte{0x20}, std::byte{0x20}, std::byte{0x20}, std::byte{0x20},

        std::byte{0x00}, std::byte{0x16}, std::byte{0xED}, std::byte{0x24}};

    const ITCH::AddOrderMessage add_order_message =
        ITCH::Parser::parse_add_order(raw_message);

    EXPECT_EQ(std::string_view(add_order_message.stock.data(), 8),
              std::string_view("AAPL    "));
}

TEST(ParserTest, ParseMaximumValues) {
    constexpr std::array raw_message = {
        // Message type: A
        std::byte{0x41},

        // Stock locate: UINT16_MAX
        std::byte{0xFF}, std::byte{0xFF},

        // Tracking number: one below the maximum to catch swapped offsets
        std::byte{0xFF}, std::byte{0xFE},

        // Timestamp: 48-bit maximum
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF},
        std::byte{0xFF}, std::byte{0xFF},

        // Order reference number: UINT64_MAX
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF},
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF},

        // Buy/sell indicator: S
        std::byte{0x53},

        // Shares: UINT32_MAX
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF},

        // Stock: AAPL
        std::byte{0x41}, std::byte{0x41}, std::byte{0x50}, std::byte{0x4C},
        std::byte{0x20}, std::byte{0x20}, std::byte{0x20}, std::byte{0x20},

        // Price: UINT32_MAX
        std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}};

    const ITCH::AddOrderMessage add_order_message =
        ITCH::Parser::parse_add_order(raw_message);

    EXPECT_EQ(add_order_message.msg_header.message_type, 'A');
    EXPECT_EQ(add_order_message.msg_header.stock_locate, UINT16_MAX);
    EXPECT_EQ(add_order_message.msg_header.tracking_number, 0xFFFE);
    EXPECT_EQ(add_order_message.msg_header.timestamp, 0xFFFFFFFFFFFFULL);
    EXPECT_EQ(add_order_message.order_reference_number, UINT64_MAX);
    EXPECT_EQ(add_order_message.buy_sell_indicator, 'S');
    EXPECT_EQ(add_order_message.shares, UINT32_MAX);
    EXPECT_EQ(std::string_view(add_order_message.stock.data(), 8),
              std::string_view("AAPL    "));
    EXPECT_EQ(add_order_message.price, UINT32_MAX);
}

TEST(ParserTest, ParseOrderExecuted) {
    alignas(8) constexpr std::array raw_message = {
        std::byte{'E'},
        std::byte{0x12}, std::byte{0x34},
        std::byte{0xFE}, std::byte{0xDC},
        std::byte{0x1F}, std::byte{0x1A}, std::byte{0xCE},
        std::byte{0xD9}, std::byte{0xF0}, std::byte{0x01},

        // Order reference number
        std::byte{0x81}, std::byte{0x23}, std::byte{0x45}, std::byte{0x67},
        std::byte{0x89}, std::byte{0xAB}, std::byte{0xCD}, std::byte{0xEF},

        // Executed shares
        std::byte{0x01}, std::byte{0x02}, std::byte{0x03}, std::byte{0x04},

        // Match number
        std::byte{0xFE}, std::byte{0xDC}, std::byte{0xBA}, std::byte{0x98},
        std::byte{0x76}, std::byte{0x54}, std::byte{0x32}, std::byte{0x10}};

    const auto msg = ITCH::Parser::parse_order_executed(raw_message);

    EXPECT_EQ(msg.msg_header.message_type, 'E');
    EXPECT_EQ(msg.msg_header.stock_locate, 0x1234);
    EXPECT_EQ(msg.msg_header.tracking_number, 0xFEDC);
    EXPECT_EQ(msg.msg_header.timestamp, 0x1F1ACED9F001ULL);
    EXPECT_EQ(msg.order_reference_number, 0x8123456789ABCDEFULL);
    EXPECT_EQ(msg.executed_shares, 0x01020304u);
    EXPECT_EQ(msg.match_number, 0xFEDCBA9876543210ULL);
}

TEST(ParserTest, ParseOrderExecutedMaxSharesBetweenZeroIdentifiers) {
    constexpr std::array raw_message = [] {
        std::array<std::byte, 31> bytes{};
        bytes[0] = std::byte{'E'};
        for (std::size_t i = 19; i < 23; ++i) {
            bytes[i] = std::byte{0xFF};
        }
        return bytes;
    }();

    const auto msg = ITCH::Parser::parse_order_executed(raw_message);

    EXPECT_EQ(msg.order_reference_number, 0u);
    EXPECT_EQ(msg.executed_shares, UINT32_MAX);
    EXPECT_EQ(msg.match_number, 0u);
}

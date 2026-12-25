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

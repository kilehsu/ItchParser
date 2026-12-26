#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <itch/message_traits.hpp>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <span>
#include <string_view>

namespace {
struct OrderPrefix {
    std::uint16_t stock_locate = 0x1234;
    std::uint16_t tracking_number = 0xFEDC;
    std::uint64_t timestamp = 0x010203040506ULL;
    std::uint64_t order_reference_number = 0x8123456789ABCDEFULL;
};

template <typename Message>
void check_order_prefix(const Message& msg, char type, OrderPrefix expected = {}) {
    EXPECT_EQ(msg.msg_header.message_type, type);
    EXPECT_EQ(msg.msg_header.stock_locate, expected.stock_locate);
    EXPECT_EQ(msg.msg_header.tracking_number, expected.tracking_number);
    EXPECT_EQ(msg.msg_header.timestamp, expected.timestamp);
    EXPECT_EQ(msg.order_reference_number, expected.order_reference_number);
}

constexpr auto buy_order = std::to_array<std::uint8_t>({
    'A', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
    0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
    'B', 0, 0, 0, 100,
    'A', 'A', 'P', 'L', ' ', ' ', ' ', ' ',
    0x00, 0x16, 0xED, 0x24});
} // namespace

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
    const auto msg =
        ITCH::Parser::parse_add_order(std::as_bytes(std::span{buy_order}));
    check_order_prefix(msg, 'A');
    EXPECT_EQ(msg.buy_sell_indicator, 'B');
    EXPECT_EQ(msg.shares, 100u);
    EXPECT_EQ(std::string_view(msg.stock.data(), msg.stock.size()), "AAPL    ");
    EXPECT_EQ(msg.price, 1'502'500u);
}

TEST(ParserTest, ParseSellOrder) {
    auto bytes = buy_order;
    bytes[19] = 'S';
    const auto msg =
        ITCH::Parser::parse_add_order(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'A');
    EXPECT_EQ(msg.buy_sell_indicator, 'S');
}

TEST(ParserTest, ParseFullLengthSymbol) {
    auto bytes = buy_order;
    bytes[19] = 'S';
    bytes[28] = 'G';
    bytes[29] = 'O';
    bytes[30] = 'O';
    bytes[31] = 'G';
    const auto msg =
        ITCH::Parser::parse_add_order(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'A');
    EXPECT_EQ(std::string_view(msg.stock.data(), msg.stock.size()), "AAPLGOOG");
}

TEST(ParserTest, ParsePaddedSymbol) {
    auto bytes = buy_order;
    bytes[19] = 'S';
    const auto msg =
        ITCH::Parser::parse_add_order(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'A');
    EXPECT_EQ(std::string_view(msg.stock.data(), msg.stock.size()), "AAPL    ");
}

TEST(ParserTest, ParseMaximumValues) {
    constexpr std::uint8_t bytes[] = {
        'A', 0xFF, 0xFF, 0xFF, 0xFE,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        'S', 0xFF, 0xFF, 0xFF, 0xFF,
        'A', 'A', 'P', 'L', ' ', ' ', ' ', ' ',
        0xFF, 0xFF, 0xFF, 0xFF};
    const auto msg =
        ITCH::Parser::parse_add_order(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'A',
                       {UINT16_MAX, 0xFFFE, 0xFFFFFFFFFFFFULL, UINT64_MAX});
    EXPECT_EQ(msg.buy_sell_indicator, 'S');
    EXPECT_EQ(msg.shares, UINT32_MAX);
    EXPECT_EQ(std::string_view(msg.stock.data(), msg.stock.size()), "AAPL    ");
    EXPECT_EQ(msg.price, UINT32_MAX);
}

TEST(ParserTest, ParseOrderExecuted) {
    alignas(8) constexpr std::uint8_t bytes[] = {
        'E', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
        0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
        0x01, 0x02, 0x03, 0x04,
        0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10};
    const auto msg = ITCH::Parser::parse_order_executed(
        std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'E');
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

    check_order_prefix(msg, 'E', {0, 0, 0, 0});
    EXPECT_EQ(msg.executed_shares, UINT32_MAX);
    EXPECT_EQ(msg.match_number, 0u);
}

TEST(ParserTest, ParseOrderDelete) {
    constexpr std::uint8_t bytes[] = {
        'D', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
        0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};
    using Traits = ITCH::MessageTraits<ITCH::OrderDeleteMessage>;
    static_assert(Traits::type == 'D' && Traits::size == sizeof(bytes));
    const auto msg = Traits::decode(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'D');
}

TEST(ParserTest, ParseOrderCancel) {
    constexpr std::uint8_t bytes[] = {
        'X', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
        0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
        0x80, 0x01, 0x02, 0x03};
    using Traits = ITCH::MessageTraits<ITCH::OrderCancelMessage>;
    static_assert(Traits::type == 'X' && Traits::size == sizeof(bytes));
    const auto msg = Traits::decode(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'X');
    EXPECT_EQ(msg.cancelled_shares, 0x80010203u);
}

TEST(ParserTest, ParseAddOrderWithMpid) {
    constexpr std::uint8_t bytes[] = {
        'F', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
        0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
        'S', 0x00, 0x01, 0x02, 0x03,
        'A', 'A', 'P', 'L', ' ', ' ', ' ', ' ',
        0x00, 0x16, 0xED, 0x24, 'A', 'B', 'C', 'D'};
    using Traits = ITCH::MessageTraits<ITCH::AddOrderWithMpidMessage>;
    static_assert(Traits::type == 'F' && Traits::size == sizeof(bytes));
    const auto msg = Traits::decode(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'F');
    EXPECT_EQ(msg.buy_sell_indicator, 'S');
    EXPECT_EQ(msg.shares, 0x00010203u);
    EXPECT_EQ(std::string_view(msg.stock.data(), msg.stock.size()), "AAPL    ");
    EXPECT_EQ(msg.price, 1502500u);
    EXPECT_EQ(std::string_view(msg.mpid.data(), msg.mpid.size()), "ABCD");
}

TEST(ParserTest, ParseOrderExecutedWithPrice) {
    for (const std::uint8_t printable : {'Y', 'N'}) {
        const std::uint8_t bytes[] = {
            'C', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
            0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
            0x00, 0x01, 0x02, 0x03,
            0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10,
            printable, 0x00, 0x16, 0xED, 0x24};
        using Traits = ITCH::MessageTraits<ITCH::OrderExecutedWithPriceMessage>;
        static_assert(Traits::type == 'C' && Traits::size == sizeof(bytes));
        const auto msg = Traits::decode(std::as_bytes(std::span{bytes}));
        check_order_prefix(msg, 'C');
        EXPECT_EQ(msg.executed_shares, 0x00010203u);
        EXPECT_EQ(msg.match_number, 0xFEDCBA9876543210ULL);
        EXPECT_EQ(msg.printable, printable);
        EXPECT_EQ(msg.execution_price, 1502500u);
    }
}

TEST(ParserTest, ParseOrderReplace) {
    constexpr std::uint8_t bytes[] = {
        'U', 0x12, 0x34, 0xFE, 0xDC, 1, 2, 3, 4, 5, 6,
        0x81, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
        0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10,
        0x00, 0x01, 0x02, 0x03,
        0x00, 0x16, 0xED, 0x24};
    using Traits = ITCH::MessageTraits<ITCH::OrderReplaceMessage>;
    static_assert(Traits::type == 'U' && Traits::size == sizeof(bytes));
    const auto msg = Traits::decode(std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'U');
    EXPECT_EQ(msg.new_reference_number, 0xFEDCBA9876543210ULL);
    EXPECT_EQ(msg.shares, 0x00010203u);
    EXPECT_EQ(msg.price, 1502500u);
}

TEST(ParserTest, ParseOrderReplaceMaxSharesBetweenNewReferenceAndPrice) {
    constexpr std::uint8_t bytes[] = {
        'U', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 1,
        0, 0, 0, 0, 0, 0, 0, 2,
        0xFF, 0xFF, 0xFF, 0xFF,
        0, 0, 0, 1};
    const auto msg = ITCH::Parser::parse_order_replace(
        std::as_bytes(std::span{bytes}));
    check_order_prefix(msg, 'U', {0, 0, 0, 1});
    EXPECT_EQ(msg.new_reference_number, 2u);
    EXPECT_EQ(msg.shares, UINT32_MAX);
    EXPECT_EQ(msg.price, 1u);
}

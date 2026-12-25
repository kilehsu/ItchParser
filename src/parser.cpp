#include <cstddef>
#include <cstdint>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <itch/utils.hpp>
#include <span>

namespace ITCH::Parser {
namespace {
constexpr std::size_t ORDER_REFERENCE_NUMBER_OFFSET = MESSAGE_HEADER_BYTES;
constexpr std::size_t ORDER_REFERENCE_NUMBER_SIZE = 8;
} // namespace

MessageHeader
parse_header(std::span<const std::byte, MESSAGE_HEADER_BYTES> buf) {
    constexpr std::size_t MESSAGE_TYPE_OFFSET = 0;
    constexpr std::size_t STOCK_LOCATE_OFFSET = 1;
    constexpr std::size_t STOCK_LOCATE_SIZE = 2;
    constexpr std::size_t TRACKING_NUMBER_OFFSET = 3;
    constexpr std::size_t TRACKING_NUMBER_SIZE = 2;

    constexpr auto TIMESTAMP_BITS = TIMESTAMP_SIZE * 8;
    constexpr auto TIMESTAMP_MASK = (std::uint64_t{1} << TIMESTAMP_BITS) - 1;
    constexpr auto TRACKING_TIMESTAMP_BYTES =
        TRACKING_NUMBER_SIZE + TIMESTAMP_SIZE;
    static_assert(TRACKING_TIMESTAMP_BYTES == sizeof(std::uint64_t));
    static_assert(TRACKING_NUMBER_OFFSET + TRACKING_TIMESTAMP_BYTES ==
                  MESSAGE_HEADER_BYTES);

    // The tracking number occupies the high 16 bits of this big-endian word.
    const auto tracking_and_timestamp = read_be<std::uint64_t>(
        buf.subspan<TRACKING_NUMBER_OFFSET, TRACKING_TIMESTAMP_BYTES>().data());

    return MessageHeader{
        .message_type = std::to_integer<char>(buf[MESSAGE_TYPE_OFFSET]),
        .stock_locate = read_be<std::uint16_t>(
            buf.subspan<STOCK_LOCATE_OFFSET, STOCK_LOCATE_SIZE>().data()),
        .tracking_number = static_cast<std::uint16_t>(tracking_and_timestamp >>
                                                      TIMESTAMP_BITS),
        .timestamp = tracking_and_timestamp & TIMESTAMP_MASK};
}

AddOrderMessage
parse_add_order(std::span<const std::byte, ADD_ORDER_MESSAGE_BYTES> buf) {
    constexpr std::size_t BUY_SELL_OFFSET = 19;
    constexpr std::size_t SHARES_OFFSET = 20;
    constexpr std::size_t SHARES_SIZE = 4;
    constexpr std::size_t STOCK_OFFSET = 24;
    constexpr std::size_t STOCK_SIZE = 8;
    constexpr std::size_t PRICE_OFFSET = 32;
    constexpr std::size_t PRICE_SIZE = 4;
    static_assert(ORDER_REFERENCE_NUMBER_OFFSET + ORDER_REFERENCE_NUMBER_SIZE ==
                  BUY_SELL_OFFSET);
    static_assert(PRICE_OFFSET + PRICE_SIZE == ADD_ORDER_MESSAGE_BYTES);

    return AddOrderMessage{
        .msg_header = parse_header(buf.first<MESSAGE_HEADER_BYTES>()),
        .order_reference_number =
            read_be<std::uint64_t>(buf.subspan<ORDER_REFERENCE_NUMBER_OFFSET,
                                               ORDER_REFERENCE_NUMBER_SIZE>()
                                       .data()),
        .buy_sell_indicator = std::to_integer<char>(buf[BUY_SELL_OFFSET]),
        .shares = read_be<std::uint32_t>(
            buf.subspan<SHARES_OFFSET, SHARES_SIZE>().data()),
        .stock = to_char_array<STOCK_SIZE>(
            buf.subspan<STOCK_OFFSET, STOCK_SIZE>().data()),
        .price = read_be<std::uint32_t>(
            buf.subspan<PRICE_OFFSET, PRICE_SIZE>().data())};
}

OrderExecutedMessage parse_order_executed(
    std::span<const std::byte, EXECUTE_ORDER_MESSAGE_BYTES> buf) {
    constexpr std::size_t EXECUTED_SHARES_OFFSET = 19;
    constexpr std::size_t EXECUTED_SHARES_SIZE = 4;
    constexpr std::size_t MATCH_NUMBER_OFFSET = 23;
    constexpr std::size_t MATCH_NUMBER_SIZE = 8;

    static_assert(ORDER_REFERENCE_NUMBER_OFFSET + ORDER_REFERENCE_NUMBER_SIZE ==
                  EXECUTED_SHARES_OFFSET);
    static_assert(MATCH_NUMBER_OFFSET + MATCH_NUMBER_SIZE ==
                  EXECUTE_ORDER_MESSAGE_BYTES);

    return OrderExecutedMessage{
        .msg_header = parse_header(buf.first<MESSAGE_HEADER_BYTES>()),
        .order_reference_number =
            read_be<std::uint64_t>(buf.subspan<ORDER_REFERENCE_NUMBER_OFFSET,
                                               ORDER_REFERENCE_NUMBER_SIZE>()
                                       .data()),
        .executed_shares = read_be<std::uint32_t>(
            buf.subspan<EXECUTED_SHARES_OFFSET, EXECUTED_SHARES_SIZE>().data()),
        .match_number = read_be<std::uint64_t>(
            buf.subspan<MATCH_NUMBER_OFFSET, MATCH_NUMBER_SIZE>().data())};
}
} // namespace ITCH::Parser
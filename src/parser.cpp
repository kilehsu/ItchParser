#include <cstddef>
#include <cstdint>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <itch/utils.hpp>
#include <span>

namespace itch::Parser {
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

OrderDeleteMessage
parse_order_delete(std::span<const std::byte, ORDER_DELETE_MESSAGE_BYTES> buf) {
    static_assert(ORDER_REFERENCE_NUMBER_OFFSET + ORDER_REFERENCE_NUMBER_SIZE ==
                  ORDER_DELETE_MESSAGE_BYTES);
    return OrderDeleteMessage{
        .msg_header = parse_header(buf.first<MESSAGE_HEADER_BYTES>()),
        .order_reference_number = read_be<std::uint64_t>(
            buf.subspan<ORDER_REFERENCE_NUMBER_OFFSET>().data())};
}

OrderCancelMessage
parse_order_cancel(std::span<const std::byte, ORDER_CANCEL_MESSAGE_BYTES> buf) {
    constexpr auto CANCELLED_SHARES_OFFSET = ORDER_DELETE_MESSAGE_BYTES;
    static_assert(CANCELLED_SHARES_OFFSET + 4 == ORDER_CANCEL_MESSAGE_BYTES);
    const auto order =
        parse_order_delete(buf.first<ORDER_DELETE_MESSAGE_BYTES>());
    return OrderCancelMessage{
        .msg_header = order.msg_header,
        .order_reference_number = order.order_reference_number,
        .cancelled_shares = read_be<std::uint32_t>(
            buf.subspan<CANCELLED_SHARES_OFFSET>().data())};
}

AddOrderWithMpidMessage parse_add_order_with_mpid(
    std::span<const std::byte, ADD_ORDER_WITH_MPID_MESSAGE_BYTES> buf) {
    constexpr auto MPID_OFFSET = ADD_ORDER_MESSAGE_BYTES;
    constexpr std::size_t MPID_SIZE = 4;
    static_assert(MPID_OFFSET + MPID_SIZE == ADD_ORDER_WITH_MPID_MESSAGE_BYTES);
    const auto order = parse_add_order(buf.first<ADD_ORDER_MESSAGE_BYTES>());
    return AddOrderWithMpidMessage{
        .msg_header = order.msg_header,
        .order_reference_number = order.order_reference_number,
        .buy_sell_indicator = order.buy_sell_indicator,
        .shares = order.shares,
        .stock = order.stock,
        .price = order.price,
        .mpid = to_char_array<MPID_SIZE>(buf.subspan<MPID_OFFSET>().data())};
}

OrderExecutedWithPriceMessage parse_order_executed_with_price(
    std::span<const std::byte, ORDER_EXECUTED_WITH_PRICE_MESSAGE_BYTES> buf) {
    constexpr auto PRINTABLE_OFFSET = EXECUTE_ORDER_MESSAGE_BYTES;
    constexpr auto EXECUTION_PRICE_OFFSET = PRINTABLE_OFFSET + 1;
    static_assert(EXECUTION_PRICE_OFFSET + 4 ==
                  ORDER_EXECUTED_WITH_PRICE_MESSAGE_BYTES);
    const auto execution =
        parse_order_executed(buf.first<EXECUTE_ORDER_MESSAGE_BYTES>());
    return OrderExecutedWithPriceMessage{
        .msg_header = execution.msg_header,
        .order_reference_number = execution.order_reference_number,
        .executed_shares = execution.executed_shares,
        .match_number = execution.match_number,
        .printable = std::to_integer<char>(buf[PRINTABLE_OFFSET]),
        .execution_price = read_be<std::uint32_t>(
            buf.subspan<EXECUTION_PRICE_OFFSET>().data())};
}

OrderReplaceMessage parse_order_replace(
    std::span<const std::byte, ORDER_REPLACE_MESSAGE_BYTES> buf) {
    constexpr auto NEW_REFERENCE_NUMBER_OFFSET = 19;
    constexpr auto NEW_REFERENCE_NUMBER_BYTES = 8;
    constexpr auto SHARES_OFFSET = 27;
    constexpr auto SHARES_BYTES = 4;
    constexpr auto PRICE_OFFSET = 31;
    constexpr auto PRICE_BYTES = 4;

    static_assert(ORDER_REFERENCE_NUMBER_OFFSET + ORDER_REFERENCE_NUMBER_SIZE ==
                  NEW_REFERENCE_NUMBER_OFFSET);
    static_assert(PRICE_OFFSET + PRICE_BYTES == ORDER_REPLACE_MESSAGE_BYTES);

    return OrderReplaceMessage{
        .msg_header = parse_header(buf.first<MESSAGE_HEADER_BYTES>()),
        .order_reference_number =
            read_be<std::uint64_t>(buf.subspan<ORDER_REFERENCE_NUMBER_OFFSET,
                                               ORDER_REFERENCE_NUMBER_SIZE>()
                                       .data()),
        .new_reference_number =
            read_be<std::uint64_t>(buf.subspan<NEW_REFERENCE_NUMBER_OFFSET,
                                               NEW_REFERENCE_NUMBER_BYTES>()
                                       .data()),
        .shares = read_be<std::uint32_t>(
            buf.subspan<SHARES_OFFSET, SHARES_BYTES>().data()),
        .price = read_be<std::uint32_t>(
            buf.subspan<PRICE_OFFSET, PRICE_BYTES>().data())

    };
}
} // namespace ITCH::Parser
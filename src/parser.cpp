#include <cstddef>
#include <cstdint>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <itch/utils.hpp>
#include <span>

namespace ITCH::Parser {
namespace {
constexpr auto TIMESTAMP_BITS = TIMESTAMP_SIZE * 8;
constexpr std::uint64_t TIMESTAMP_MASK = (std::uint64_t{1} << TIMESTAMP_BITS) - 1;
constexpr auto TRACKING_TIMESTAMP_BYTES = TRACKING_NUMBER_SIZE + TIMESTAMP_SIZE;
static_assert(TRACKING_TIMESTAMP_BYTES == sizeof(std::uint64_t));
} // namespace

MessageHeader parse_header(std::span<const std::byte, MESSAGE_HEADER_BYTES> buf) {
    // The tracking number occupies the high 16 bits of this big-endian word.
    const auto tracking_and_timestamp = read_be<std::uint64_t>(
        buf.subspan<TRACKING_NUMBER_OFFSET, TRACKING_TIMESTAMP_BYTES>().data());

    return MessageHeader{
        .message_type = std::to_integer<char>(buf[MESSAGE_TYPE_OFFSET]),
        .stock_locate = read_be<std::uint16_t>(
            buf.subspan<STOCK_LOCATE_OFFSET, STOCK_LOCATE_SIZE>().data()),
        .tracking_number =
            static_cast<std::uint16_t>(tracking_and_timestamp >> TIMESTAMP_BITS),
        .timestamp = tracking_and_timestamp & TIMESTAMP_MASK};
}

AddOrderMessage parse_add_order(
    std::span<const std::byte, ADD_ORDER_MESSAGE_BYTES> buf) {
    return AddOrderMessage{
        .msg_header = parse_header(buf.first<MESSAGE_HEADER_BYTES>()),
        .order_reference_number = read_be<std::uint64_t>(
            buf.subspan<ORDER_REFERENCE_NUMBER_OFFSET,
                        ORDER_REFERENCE_NUMBER_SIZE>().data()),
        .buy_sell_indicator = std::to_integer<char>(buf[BUY_SELL_OFFSET]),
        .shares = read_be<std::uint32_t>(
            buf.subspan<SHARES_OFFSET, SHARES_SIZE>().data()),
        .stock = to_char_array<STOCK_SIZE>(
            buf.subspan<STOCK_OFFSET, STOCK_SIZE>().data()),
        .price = read_be<std::uint32_t>(
            buf.subspan<PRICE_OFFSET, PRICE_SIZE>().data())};
}
} // namespace ITCH::Parser

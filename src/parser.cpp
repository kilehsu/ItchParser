#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <itch/utils.hpp>

namespace ITCH {
AddOrderMessage Parser::parse_add_order(std::span<const std::byte, 36> buf) {
    return AddOrderMessage{
        .message_type = std::to_integer<char>(
            *buf.subspan(MESSAGE_TYPE_OFFSET, MESSAGE_TYPE_SIZE).data()),
        .stock_locate = read_be<uint16_t>(
            buf.subspan(STOCK_LOCATE_OFFSET, STOCK_LOCATE_SIZE).data()),
        .tracking_number = read_be<uint16_t>(
            buf.subspan(TRACKING_NUMBER_OFFSET, TRACKING_NUMBER_SIZE).data()),
        .timestamp =
            read_ts(buf.subspan(TIMESTAMP_OFFSET, TIMESTAMP_READ_SIZE).data()),
        .order_reference_number =
            read_be<uint64_t>(buf.subspan(ORDER_REFERENCE_NUMBER_OFFSET,
                                          ORDER_REFERENCE_NUMBER_SIZE)
                                  .data()),
        .buy_sell_indicator = std::to_integer<char>(
            *buf.subspan(BUY_SELL_OFFSET, BUY_SELL_SIZE).data()),
        .shares =
            read_be<uint32_t>(buf.subspan(SHARES_OFFSET, SHARES_SIZE).data()),
        .stock = to_char_array<8>(buf.subspan(STOCK_OFFSET, STOCK_SIZE).data()),
        .price =
            read_be<uint32_t>(buf.subspan(PRICE_OFFSET, PRICE_SIZE).data())};
}
} // namespace ITCH
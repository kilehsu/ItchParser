#ifndef ITCHPARSER_PARSER_HPP
#define ITCHPARSER_PARSER_HPP
#include "messages.hpp"

#include <cstddef>
#include <span>

namespace itch::Parser {

inline constexpr std::size_t MESSAGE_HEADER_BYTES = 11;
inline constexpr std::size_t TIMESTAMP_SIZE = 6;
inline constexpr std::size_t ADD_ORDER_MESSAGE_BYTES = 36;
inline constexpr std::size_t EXECUTE_ORDER_MESSAGE_BYTES = 31;
inline constexpr std::size_t ORDER_DELETE_MESSAGE_BYTES = 19;
inline constexpr std::size_t ORDER_CANCEL_MESSAGE_BYTES = 23;
inline constexpr std::size_t ADD_ORDER_WITH_MPID_MESSAGE_BYTES = 40;
inline constexpr std::size_t ORDER_EXECUTED_WITH_PRICE_MESSAGE_BYTES = 36;
inline constexpr std::size_t ORDER_REPLACE_MESSAGE_BYTES = 35;

MessageHeader
parse_header(std::span<const std::byte, MESSAGE_HEADER_BYTES> buf);

AddOrderMessage
parse_add_order(std::span<const std::byte, ADD_ORDER_MESSAGE_BYTES> buf);

OrderExecutedMessage parse_order_executed(
    std::span<const std::byte, EXECUTE_ORDER_MESSAGE_BYTES> buf);

OrderDeleteMessage
parse_order_delete(std::span<const std::byte, ORDER_DELETE_MESSAGE_BYTES> buf);

OrderCancelMessage
parse_order_cancel(std::span<const std::byte, ORDER_CANCEL_MESSAGE_BYTES> buf);

AddOrderWithMpidMessage parse_add_order_with_mpid(
    std::span<const std::byte, ADD_ORDER_WITH_MPID_MESSAGE_BYTES> buf);

OrderExecutedWithPriceMessage parse_order_executed_with_price(
    std::span<const std::byte, ORDER_EXECUTED_WITH_PRICE_MESSAGE_BYTES> buf);

OrderReplaceMessage parse_order_replace(
    std::span<const std::byte, ORDER_REPLACE_MESSAGE_BYTES> buf);
} // namespace ITCH::Parser

#endif // ITCHPARSER_PARSER_HPP

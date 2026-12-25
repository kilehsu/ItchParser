#ifndef ITCHPARSER_PARSER_HPP
#define ITCHPARSER_PARSER_HPP
#include "messages.hpp"

#include <cstddef>
#include <span>

namespace ITCH::Parser {

inline constexpr std::size_t MESSAGE_HEADER_BYTES = 11;
inline constexpr std::size_t TIMESTAMP_SIZE = 6;
inline constexpr std::size_t ADD_ORDER_MESSAGE_BYTES = 36;
inline constexpr std::size_t EXECUTE_ORDER_MESSAGE_BYTES = 31;

MessageHeader
parse_header(std::span<const std::byte, MESSAGE_HEADER_BYTES> buf);

AddOrderMessage
parse_add_order(std::span<const std::byte, ADD_ORDER_MESSAGE_BYTES> buf);

OrderExecutedMessage parse_order_executed(
    std::span<const std::byte, EXECUTE_ORDER_MESSAGE_BYTES> buf);
} // namespace ITCH::Parser

#endif // ITCHPARSER_PARSER_HPP

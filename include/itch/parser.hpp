#ifndef ITCHPARSER_PARSER_HPP
#define ITCHPARSER_PARSER_HPP
#include "messages.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace ITCH::Parser {

inline constexpr std::size_t MESSAGE_HEADER_BYTES = 11;

inline constexpr std::uint8_t MESSAGE_TYPE_OFFSET = 0;

inline constexpr std::uint8_t STOCK_LOCATE_OFFSET = 1;
inline constexpr std::uint8_t STOCK_LOCATE_SIZE = 2;

inline constexpr std::uint8_t TRACKING_NUMBER_OFFSET = 3;
inline constexpr std::uint8_t TRACKING_NUMBER_SIZE = 2;

inline constexpr std::uint8_t TIMESTAMP_OFFSET =
    TRACKING_NUMBER_OFFSET + TRACKING_NUMBER_SIZE;
inline constexpr std::uint8_t TIMESTAMP_SIZE = 6;
static_assert(TIMESTAMP_OFFSET + TIMESTAMP_SIZE == MESSAGE_HEADER_BYTES);

inline constexpr std::size_t ADD_ORDER_MESSAGE_BYTES = 36;

inline constexpr std::uint8_t ORDER_REFERENCE_NUMBER_OFFSET = MESSAGE_HEADER_BYTES;
inline constexpr std::uint8_t ORDER_REFERENCE_NUMBER_SIZE = 8;

inline constexpr std::uint8_t BUY_SELL_OFFSET = 19;

inline constexpr std::uint8_t SHARES_OFFSET = 20;
inline constexpr std::uint8_t SHARES_SIZE = 4;

inline constexpr std::uint8_t STOCK_OFFSET = 24;
inline constexpr std::uint8_t STOCK_SIZE = 8;

inline constexpr std::uint8_t PRICE_OFFSET = 32;
inline constexpr std::uint8_t PRICE_SIZE = 4;

MessageHeader parse_header(std::span<const std::byte, MESSAGE_HEADER_BYTES> buf);

AddOrderMessage parse_add_order(std::span<const std::byte, ADD_ORDER_MESSAGE_BYTES> buf);
} // namespace ITCH::Parser

#endif // ITCHPARSER_PARSER_HPP

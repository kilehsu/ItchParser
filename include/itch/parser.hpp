#ifndef ITCHPARSER_PARSER_HPP
#define ITCHPARSER_PARSER_HPP
#include "messages.hpp"

#include <cstddef>
#include <span>

namespace ITCH::Parser {

inline constexpr uint8_t ADD_ORDER_MESSAGE_BYTES = 36;

inline constexpr uint8_t MESSAGE_TYPE_OFFSET = 0;
inline constexpr uint8_t MESSAGE_TYPE_SIZE = 1;

inline constexpr uint8_t STOCK_LOCATE_OFFSET = 1;
inline constexpr uint8_t STOCK_LOCATE_SIZE = 2;

inline constexpr uint8_t TRACKING_NUMBER_OFFSET = 3;
inline constexpr uint8_t TRACKING_NUMBER_SIZE = 2;

inline constexpr uint8_t TIMESTAMP_OFFSET = 5;
inline constexpr uint8_t TIMESTAMP_SIZE = 6;
inline constexpr uint8_t TIMESTAMP_READ_SIZE = sizeof(uint64_t);
inline constexpr uint8_t ORDER_REFERENCE_NUMBER_OFFSET = 11;
inline constexpr uint8_t ORDER_REFERENCE_NUMBER_SIZE = 8;

inline constexpr uint8_t BUY_SELL_OFFSET = 19;
inline constexpr uint8_t BUY_SELL_SIZE = 1;

inline constexpr uint8_t SHARES_OFFSET = 20;
inline constexpr uint8_t SHARES_SIZE = 4;

inline constexpr uint8_t STOCK_OFFSET = 24;
inline constexpr uint8_t STOCK_SIZE = 8;

inline constexpr uint8_t PRICE_OFFSET = 32;
inline constexpr uint8_t PRICE_SIZE = 4;

AddOrderMessage parse_add_order(std::span<const std::byte, 36> buf);
} // namespace ITCH::Parser

#endif // ITCHPARSER_PARSER_HPP

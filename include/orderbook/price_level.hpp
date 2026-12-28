

#ifndef ITCHPARSER_PRICE_LEVEL_HPP
#define ITCHPARSER_PRICE_LEVEL_HPP

#include <orderbook/order.hpp>

#include <cstdint>
#include <list>

namespace lob {
enum class Side { BUY, SELL };

struct PriceLevel {
    std::list<Order> orders;
    std::uint64_t total_qty{};
    Side side;

    explicit PriceLevel(const Side side) : side{side} {}
};
} // namespace LOB

#endif // ITCHPARSER_PRICE_LEVEL_HPP

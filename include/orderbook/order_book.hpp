#ifndef ITCHPARSER_ORDER_BOOK_HPP
#define ITCHPARSER_ORDER_BOOK_HPP

#include <expected>
#include <list>
#include <map>
#include <optional>
#include <orderbook/order.hpp>
#include <orderbook/price_level.hpp>
#include <string_view>
#include <unordered_map>
#include <vector>
namespace lob {
using Price = std::uint32_t;
using Quantity = std::uint32_t;
using PriceLevels = std::map<Price, PriceLevel>;
using OrderId = std::uint64_t;

struct OrderLocation {
    PriceLevels::iterator level{};
    std::list<Order>::iterator order;
};

using OrderIndex = std::unordered_map<OrderId, OrderLocation>;

class OrderBook {

public:
    enum class OrderBookError {
        DuplicateOrderId,
        UnknownOrderId,
        InvalidQuantity,
        InsufficientQuantity
    };

    std::expected<void, OrderBookError> add(OrderId id, Side side, Price price,
                                            Quantity qty);
    std::expected<void, OrderBookError> cancel(OrderId id, Quantity qty);
    std::expected<void, OrderBookError> execute(OrderId id, Quantity qty);
    std::expected<void, OrderBookError> remove(OrderId id);
    std::expected<void, OrderBookError> replace(OrderId old_id, OrderId new_id,
                                                Price price, Quantity qty);

    [[nodiscard]] std::optional<Price> best_bid() const;
    [[nodiscard]] std::optional<Price> best_ask() const;
    [[nodiscard]] std::size_t order_count() const;
    [[nodiscard]] bool contains(OrderId id) const;
    [[nodiscard]] std::uint64_t quantity_at(Side side, Price price) const;
    [[nodiscard]] std::vector<Order> orders_at(Side side, Price price) const;
    [[nodiscard]] static std::string_view error_to_string(OrderBookError error);

private:
    PriceLevels bids_;
    PriceLevels asks_;
    OrderIndex orders_by_id_;

    std::expected<void, OrderBookError>
    reduce_quantity(OrderIndex::iterator order_it, Quantity qty);
};

using OrderBookError = OrderBook::OrderBookError;
} // namespace lob

#endif // ITCHPARSER_ORDER_BOOK_HPP

#include <expected>
#include <format>
#include <iterator>
#include <optional>
#include <orderbook/order.hpp>
#include <orderbook/order_book.hpp>
#include <orderbook/price_level.hpp>
#include <string>

namespace lob {

std::expected<void, OrderBookError>
OrderBook::reduce_quantity(OrderIndex::iterator order_it, Quantity qty) {
    auto [level_it, order] = order_it->second;
    PriceLevel& level = level_it->second;

    if (order->remaining_qty < qty) {
        return std::unexpected(OrderBookError::InsufficientQuantity);
    }

    order->remaining_qty -= qty;

    if (order->remaining_qty == 0) {
        level.orders.erase(order);
        orders_by_id_.erase(order_it);
    }

    level.total_qty -= qty;
    if (level.orders.empty()) {
        PriceLevels& levels = level.side == Side::BUY ? bids_ : asks_;
        levels.erase(level_it);
    }

    return {};
}

std::expected<void, OrderBookError> OrderBook::add(OrderId id, Side side,
                                                   Price price, Quantity qty) {
    if (qty == 0) {
        return std::unexpected(OrderBookError::InvalidQuantity);
    }
    auto [order_it, order_inserted] = orders_by_id_.try_emplace(id);
    if (!order_inserted) {
        return std::unexpected(OrderBookError::DuplicateOrderId);
    }

    PriceLevels& levels = side == Side::BUY ? bids_ : asks_;
    auto [level_it, _] = levels.try_emplace(price, side);
    level_it->second.orders.emplace_back(id, qty);
    level_it->second.total_qty += qty;

    order_it->second.level = level_it;
    order_it->second.order = std::prev(level_it->second.orders.end());
    return {};
}

std::expected<void, OrderBookError> OrderBook::cancel(OrderId id,
                                                      Quantity qty) {
    if (qty == 0) {
        return std::unexpected(OrderBookError::InvalidQuantity);
    }

    const auto order_it = orders_by_id_.find(id);
    if (order_it == orders_by_id_.end()) {
        return std::unexpected(OrderBookError::UnknownOrderId);
    }

    return reduce_quantity(order_it, qty);
}

std::expected<void, OrderBookError> OrderBook::execute(OrderId id,
                                                       Quantity qty) {
    return cancel(id, qty);
}

std::expected<void, OrderBookError> OrderBook::remove(OrderId id) {
    const auto order_it = orders_by_id_.find(id);
    if (order_it == orders_by_id_.end()) {
        return std::unexpected(OrderBookError::UnknownOrderId);
    }

    return reduce_quantity(order_it, order_it->second.order->remaining_qty);
}

std::expected<void, OrderBookError>
OrderBook::replace(OrderId old_id, OrderId new_id, Price price, Quantity qty) {
    if (qty == 0) {
        return std::unexpected(OrderBookError::InvalidQuantity);
    }

    const auto order_it = orders_by_id_.find(old_id);
    if (order_it == orders_by_id_.end()) {
        return std::unexpected(OrderBookError::UnknownOrderId);
    }

    if (orders_by_id_.contains(new_id)) {
        return std::unexpected(OrderBookError::DuplicateOrderId);
    }

    const Side old_side = order_it->second.level->second.side;

    if (auto remove_res = remove(old_id); !remove_res.has_value()) {
        return remove_res;
    }

    return add(new_id, old_side, price, qty);
}

std::optional<Price> OrderBook::best_bid() const {
    if (bids_.empty()) {
        return std::nullopt;
    }
    return bids_.rbegin()->first;
}

std::optional<Price> OrderBook::best_ask() const {
    if (asks_.empty()) {
        return std::nullopt;
    }
    return asks_.begin()->first;
}

std::size_t OrderBook::order_count() const { return orders_by_id_.size(); }

bool OrderBook::contains(OrderId id) const {
    return orders_by_id_.contains(id);
}

std::uint64_t OrderBook::quantity_at(Side side, Price price) const {
    const auto& levels = side == Side::BUY ? bids_ : asks_;

    const auto level_it = levels.find(price);

    return level_it != levels.end() ? level_it->second.total_qty : 0;
}

std::vector<Order> OrderBook::orders_at(Side side, Price price) const {
    const auto& levels = side == Side::BUY ? bids_ : asks_;
    const auto level_it = levels.find(price);

    if (level_it == levels.end()) {
        return {};
    }

    auto orders = std::vector<Order>{};

    for (auto order : level_it->second.orders) {
        orders.push_back(order);
    }

    return orders;
}

std::string_view OrderBook::error_to_string(lob::OrderBookError error) {
    switch (error) {
    case (lob::OrderBookError::DuplicateOrderId):
        return "DuplicatedOrderId";
    case (lob::OrderBookError::InsufficientQuantity):
        return "InsufficientQuantity";
    case (lob::OrderBookError::InvalidQuantity):
        return "InvalidQuantity";
    case (lob::OrderBookError::UnknownOrderId):
        return "UnknownOrderId";
    default:
        return "Unknown OrderBookError";
    }
}
} // namespace lob
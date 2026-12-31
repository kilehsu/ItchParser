#ifndef ITCHPARSER_EVENT_COLLECTOR_HPP
#define ITCHPARSER_EVENT_COLLECTOR_HPP

#include "event.hpp"
#include <itch/messages.hpp>
#include <orderbook/price_level.hpp>
#include <utility>
#include <vector>

class EventCollector {
private:
    std::vector<Event> events_;

public:
    void on_message(const itch::AddOrderMessage& msg) {
        events_.push_back({.order_id = msg.order_reference_number,
                           .price = msg.price,
                           .quantity = msg.shares,
                           .stock_locate = msg.msg_header.stock_locate,
                           .type = EventType::ADD_ORDER,
                           .side = msg.buy_sell_indicator == 'B'
                                       ? lob::Side::BUY
                                       : lob::Side::SELL});
    }

    void on_message(const itch::AddOrderWithMpidMessage& msg) {
        events_.push_back({.order_id = msg.order_reference_number,
                           .price = msg.price,
                           .quantity = msg.shares,
                           .stock_locate = msg.msg_header.stock_locate,
                           .type = EventType::ADD_ORDER,
                           .side = msg.buy_sell_indicator == 'B'
                                       ? lob::Side::BUY
                                       : lob::Side::SELL});
    }

    void on_message(const itch::OrderExecutedMessage& msg) {
        events_.push_back({
            .order_id = msg.order_reference_number,
            .quantity = msg.executed_shares,
            .stock_locate = msg.msg_header.stock_locate,
            .type = EventType::EXECUTE_ORDER,
        });
    }

    void on_message(const itch::OrderExecutedWithPriceMessage& msg) {
        events_.push_back({
            .order_id = msg.order_reference_number,
            .quantity = msg.executed_shares,
            .stock_locate = msg.msg_header.stock_locate,
            .type = EventType::EXECUTE_ORDER,
        });
    }

    void on_message(const itch::OrderCancelMessage& msg) {
        events_.push_back({
            .order_id = msg.order_reference_number,
            .quantity = msg.cancelled_shares,
            .stock_locate = msg.msg_header.stock_locate,
            .type = EventType::CANCEL_ORDER,
        });
    }

    void on_message(const itch::OrderDeleteMessage& msg) {
        events_.push_back({
            .order_id = msg.order_reference_number,
            .stock_locate = msg.msg_header.stock_locate,
            .type = EventType::REMOVE_ORDER,
        });
    }

    void on_message(const itch::OrderReplaceMessage& msg) {
        events_.push_back({
            .order_id = msg.order_reference_number,
            .new_order_id = msg.new_reference_number,
            .price = msg.price,
            .quantity = msg.shares,
            .stock_locate = msg.msg_header.stock_locate,
            .type = EventType::REPLACE_ORDER,
        });
    }

    [[nodiscard]] const std::vector<Event>& events() const { return events_; }

    [[nodiscard]] std::vector<Event> take_events() { return std::move(events_); }
};

#endif // ITCHPARSER_EVENT_COLLECTOR_HPP

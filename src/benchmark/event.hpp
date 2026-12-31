#ifndef ITCHPARSER_EVENT_HPP
#define ITCHPARSER_EVENT_HPP

#include <cstdint>
#include <orderbook/price_level.hpp>

enum class EventType : std::uint8_t {
    ADD_ORDER,
    CANCEL_ORDER,
    EXECUTE_ORDER,
    REMOVE_ORDER,
    REPLACE_ORDER
};

struct Event {
    std::uint64_t order_id;
    std::uint64_t new_order_id;
    std::uint32_t price;
    std::uint32_t quantity;
    std::uint16_t stock_locate;
    EventType type;
    lob::Side side;
};

static_assert(sizeof(Event) == 32);

#endif // ITCHPARSER_EVENT_HPP

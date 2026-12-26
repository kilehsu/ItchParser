#ifndef ITCHPARSER_HANDLERS_HPP
#define ITCHPARSER_HANDLERS_HPP
#include <cstdint>
#include <itch/messages.hpp>
#include <ostream>

namespace ITCH {
class StatisticsHandler {
public:
    std::uint64_t num_add_orders{};
    std::uint64_t num_buy_orders{};
    std::uint64_t num_sell_orders{};
    std::uint64_t num_buy_shares_added{};
    std::uint64_t num_sell_shares_added{};
    std::uint64_t num_executed_shares{};

    std::uint64_t num_deleted_orders{};
    std::uint64_t num_cancelled_shares{};

    void on_message(const AddOrderMessage& msg) {
        record_add(msg.buy_sell_indicator, msg.shares);
    }

    void on_message(const AddOrderWithMpidMessage& msg) {
        record_add(msg.buy_sell_indicator, msg.shares);
    }

    void on_message(const OrderDeleteMessage&) { ++num_deleted_orders; }

    void on_message(const OrderCancelMessage& msg) {
        num_cancelled_shares += msg.cancelled_shares;
    }

    void on_message(const OrderExecutedWithPriceMessage& msg) {
        // Count all fills against displayed orders, including non-printable fills.
        num_executed_shares += msg.executed_shares;
    }

    void on_message(const OrderExecutedMessage& msg) {
        num_executed_shares += msg.executed_shares;
    }
    friend std::ostream& operator<<(std::ostream& os,
                                    const StatisticsHandler& obj) {
        return os << "num_add_orders: " << obj.num_add_orders
                  << " num_buy_orders: " << obj.num_buy_orders
                  << " num_sell_orders: " << obj.num_sell_orders
                  << " num_buy_shares_added: " << obj.num_buy_shares_added
                  << " num_sell_shares_added: " << obj.num_sell_shares_added
                  << " num_executed_shares: " << obj.num_executed_shares
                  << " num_deleted_orders: " << obj.num_deleted_orders
                  << " num_cancelled_shares: " << obj.num_cancelled_shares;
    }

private:
    void record_add(char side, std::uint32_t shares) {
        ++num_add_orders;
        switch (side) {
        case 'B':
            ++num_buy_orders;
            num_buy_shares_added += shares;
            break;
        case 'S':
            ++num_sell_orders;
            num_sell_shares_added += shares;
            break;
        default:
            break;
        }
    }
};
} // namespace ITCH

#endif // ITCHPARSER_HANDLERS_HPP

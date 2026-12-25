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

    void on_message(const AddOrderMessage& msg) {
        ++num_add_orders;
        switch (msg.buy_sell_indicator) {
        case 'B':
            ++num_buy_orders;
            num_buy_shares_added += msg.shares;
            break;
        case 'S':
            ++num_sell_orders;
            num_sell_shares_added += msg.shares;
            break;
        default:
            break;
        }
        // std::cout << *this << "\n";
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
                  << " num_executed_shares: " << obj.num_executed_shares;
    }
};
} // namespace ITCH

#endif // ITCHPARSER_HANDLERS_HPP

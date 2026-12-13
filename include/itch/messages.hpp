#ifndef ITCHPARSER_MESSAGES_HPP
#define ITCHPARSER_MESSAGES_HPP
#include <array>
#include <cstdint>
#include <ostream>
#include <string_view>

namespace ITCH {

struct AddOrderMessage {
    char message_type;
    uint16_t stock_locate;
    uint16_t tracking_number;
    uint64_t timestamp;
    uint64_t order_reference_number;
    char buy_sell_indicator;
    uint32_t shares;
    std::array<char, 8> stock;
    uint32_t price;

    friend std::ostream& operator<<(std::ostream& os,
                                    const AddOrderMessage& obj) {
        return os << "message_type: " << obj.message_type
                  << " stock_locate: " << obj.stock_locate
                  << " tracking_number: " << obj.tracking_number
                  << " timestamp: " << obj.timestamp
                  << " order_reference_number: " << obj.order_reference_number
                  << " buy_sell_indicator: " << obj.buy_sell_indicator
                  << " shares: " << obj.shares << " stock: "
                  << std::string_view{obj.stock.data(), sizeof(obj.stock)}
                  << " price: " << obj.price;
    }
};

} // namespace ITCH

#endif // ITCHPARSER_MESSAGES_HPP
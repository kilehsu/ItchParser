#ifndef ITCHPARSER_MESSAGES_HPP
#define ITCHPARSER_MESSAGES_HPP
#include <array>
#include <cstdint>
#include <ostream>
#include <string_view>

namespace ITCH {

struct MessageHeader {
    char message_type;
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;

    friend std::ostream& operator<<(std::ostream& os,
                                    const MessageHeader& obj) {
        return os << "message_type: " << obj.message_type
                  << " stock_locate: " << obj.stock_locate
                  << " tracking_number: " << obj.tracking_number
                  << " timestamp: " << obj.timestamp;
    }
};

struct AddOrderMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;
    char buy_sell_indicator;
    std::uint32_t shares;
    std::array<char, 8> stock;
    std::uint32_t price;

    friend std::ostream& operator<<(std::ostream& os,
                                    const AddOrderMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number
                  << " buy_sell_indicator: " << obj.buy_sell_indicator
                  << " shares: " << obj.shares << " stock: "
                  << std::string_view{obj.stock.data(), sizeof(obj.stock)}
                  << " price: " << obj.price;
    }
};

struct OrderExecutedMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;
    std::uint32_t executed_shares;
    std::uint64_t match_number;

    friend std::ostream& operator<<(std::ostream& os,
                                    const OrderExecutedMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number
                  << " executed_shares: " << obj.executed_shares
                  << " match_number: " << obj.match_number;
    }
};

struct OrderDeleteMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;

    friend std::ostream& operator<<(std::ostream& os,
                                    const OrderDeleteMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number;
    }
};

struct OrderCancelMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;
    std::uint32_t cancelled_shares;

    friend std::ostream& operator<<(std::ostream& os,
                                    const OrderCancelMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number
                  << " cancelled_shares: " << obj.cancelled_shares;
    }
};

struct AddOrderWithMpidMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;
    char buy_sell_indicator;
    std::uint32_t shares;
    std::array<char, 8> stock;
    std::uint32_t price;
    std::array<char, 4> mpid;

    friend std::ostream& operator<<(std::ostream& os,
                                    const AddOrderWithMpidMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number
                  << " buy_sell_indicator: " << obj.buy_sell_indicator
                  << " shares: " << obj.shares << " stock: "
                  << std::string_view{obj.stock.data(), obj.stock.size()}
                  << " price: " << obj.price << " mpid: "
                  << std::string_view{obj.mpid.data(), obj.mpid.size()};
    }
};

struct OrderExecutedWithPriceMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;
    std::uint32_t executed_shares;
    std::uint64_t match_number;
    char printable;
    std::uint32_t execution_price;

    friend std::ostream& operator<<(std::ostream& os,
                                    const OrderExecutedWithPriceMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number
                  << " executed_shares: " << obj.executed_shares
                  << " match_number: " << obj.match_number
                  << " printable: " << obj.printable
                  << " execution_price: " << obj.execution_price;
    }
};

struct OrderReplaceMessage {
    MessageHeader msg_header;
    std::uint64_t order_reference_number;
    std::uint64_t new_reference_number;
    std::uint32_t shares;
    std::uint32_t price;

    friend std::ostream& operator<<(std::ostream& os,
                                    const OrderReplaceMessage& obj) {
        return os << "msg_header: " << obj.msg_header
                  << " order_reference_number: " << obj.order_reference_number
                  << " new_reference_number: " << obj.new_reference_number
                  << " shares: " << obj.shares << " price: " << obj.price;
    }
};

} // namespace ITCH

#endif // ITCHPARSER_MESSAGES_HPP
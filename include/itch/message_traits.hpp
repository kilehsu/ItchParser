#ifndef ITCHPARSER_MESSAGE_TRAITS_HPP
#define ITCHPARSER_MESSAGE_TRAITS_HPP
#include <cstddef>
#include <itch/messages.hpp>
#include <itch/parser.hpp>

namespace ITCH {
template <typename Message>
struct MessageTraits;

template <>
struct MessageTraits<AddOrderMessage> {
    static constexpr char type{'A'};
    static constexpr std::size_t size{Parser::ADD_ORDER_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_add_order};
};

template <>
struct MessageTraits<OrderExecutedMessage> {
    static constexpr char type{'E'};
    static constexpr std::size_t size{Parser::EXECUTE_ORDER_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_order_executed};
};

template <>
struct MessageTraits<OrderDeleteMessage> {
    static constexpr char type{'D'};
    static constexpr std::size_t size{Parser::ORDER_DELETE_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_order_delete};
};

template <>
struct MessageTraits<OrderCancelMessage> {
    static constexpr char type{'X'};
    static constexpr std::size_t size{Parser::ORDER_CANCEL_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_order_cancel};
};

template <>
struct MessageTraits<AddOrderWithMpidMessage> {
    static constexpr char type{'F'};
    static constexpr std::size_t size{
        Parser::ADD_ORDER_WITH_MPID_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_add_order_with_mpid};
};

template <>
struct MessageTraits<OrderExecutedWithPriceMessage> {
    static constexpr char type{'C'};
    static constexpr std::size_t size{
        Parser::ORDER_EXECUTED_WITH_PRICE_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_order_executed_with_price};
};

template <>
struct MessageTraits<OrderReplaceMessage> {
    static constexpr char type{'U'};
    static constexpr std::size_t size{Parser::ORDER_REPLACE_MESSAGE_BYTES};
    static constexpr auto decode{Parser::parse_order_replace};
};
} // namespace ITCH
#endif // ITCHPARSER_MESSAGE_TRAITS_HPP

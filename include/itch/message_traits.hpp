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
} // namespace ITCH
#endif // ITCHPARSER_MESSAGE_TRAITS_HPP

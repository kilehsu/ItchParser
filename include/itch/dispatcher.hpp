#ifndef ITCHPARSER_DISPATCHER_HPP
#define ITCHPARSER_DISPATCHER_HPP
#include <cstddef>
#include <expected>
#include <itch/message_traits.hpp>
#include <itch/messages.hpp>
#include <span>

namespace itch {

enum class DispatchError { EmptyMessage, InvalidLength };

template <typename Handler, typename Message>
concept HandlesMessage =
    requires(Handler& h, const Message& m) { h.on_message(m); };

template <typename Message, typename... Handlers>
std::expected<void, DispatchError>
decode_and_dispatch(const std::span<const std::byte> data,
                    Handlers&... handlers) {
    if (data.size_bytes() != MessageTraits<Message>::size) {
        return std::unexpected(DispatchError::InvalidLength);
    }

    if constexpr ((HandlesMessage<Handlers, Message> || ...)) {
        Message msg = MessageTraits<Message>::decode(
            data.first<MessageTraits<Message>::size>());

        auto process = [&msg]<typename Handler>(Handler& handler) {
            if constexpr (HandlesMessage<Handler, Message>) {
                handler.on_message(msg);
            }
        };

        (process(handlers), ...);
    }

    return {};
}

template <typename... Handlers>
std::expected<void, DispatchError>
dispatch(const std::span<const std::byte> data, Handlers&... handlers) {
    if (data.empty()) {
        return std::unexpected(DispatchError::EmptyMessage);
    }

    switch (static_cast<char>(data[0])) {
    case MessageTraits<AddOrderMessage>::type:
        return decode_and_dispatch<AddOrderMessage>(data, handlers...);
    case MessageTraits<OrderExecutedMessage>::type:
        return decode_and_dispatch<OrderExecutedMessage>(data, handlers...);
    case MessageTraits<OrderDeleteMessage>::type:
        return decode_and_dispatch<OrderDeleteMessage>(data, handlers...);
    case MessageTraits<OrderCancelMessage>::type:
        return decode_and_dispatch<OrderCancelMessage>(data, handlers...);
    case MessageTraits<AddOrderWithMpidMessage>::type:
        return decode_and_dispatch<AddOrderWithMpidMessage>(data, handlers...);
    case MessageTraits<OrderExecutedWithPriceMessage>::type:
        return decode_and_dispatch<OrderExecutedWithPriceMessage>(data, handlers...);
    case MessageTraits<OrderReplaceMessage>::type:
        return decode_and_dispatch<OrderReplaceMessage>(data, handlers...);
    default:
        break;
    }

    return {};
}
} // namespace ITCH

#endif // ITCHPARSER_DISPATCHER_HPP

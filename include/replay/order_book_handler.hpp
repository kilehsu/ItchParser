#ifndef ITCHPARSER_ORDER_BOOK_HANDLER_HPP
#define ITCHPARSER_ORDER_BOOK_HANDLER_HPP

#include <array>
#include <cstdint>
#include <expected>
#include <itch/messages.hpp>
#include <orderbook/order_book.hpp>
#include <span>
#include <string>
#include <utility>

namespace replay {
inline constexpr std::size_t STOCK_LOCATE_COUNT = 65'536;
inline constexpr std::size_t NUM_ORDER_BOOK_ERRORS = 4;
using OrderBooks = std::array<lob::OrderBook, STOCK_LOCATE_COUNT>;
using OrderBookView = std::span<lob::OrderBook, STOCK_LOCATE_COUNT>;

class OrderBookHandler {
private:
    OrderBookView books_;
    std::array<std::uint64_t, NUM_ORDER_BOOK_ERRORS> errors_counts_;

    void record_result(std::expected<void, lob::OrderBookError> result);

    static constexpr lob::Side to_side(char indicator) noexcept {
        return indicator == 'B' ? lob::Side::BUY : lob::Side::SELL;
    }

public:
    explicit OrderBookHandler(OrderBookView books)
        : books_(books), errors_counts_{} {}

    void on_message(const itch::AddOrderMessage& msg);

    void on_message(const itch::AddOrderWithMpidMessage& msg);

    void on_message(const itch::OrderExecutedMessage& msg);

    void on_message(const itch::OrderExecutedWithPriceMessage& msg);

    void on_message(const itch::OrderCancelMessage& msg);

    void on_message(const itch::OrderDeleteMessage& msg);

    void on_message(const itch::OrderReplaceMessage& msg);

    void display_results() const;

    [[nodiscard]] std::uint64_t
    get_errors_count(lob::OrderBookError error) const;

    [[nodiscard]] std::uint64_t total_errors() const;
};

} // namespace replay

#endif // ITCHPARSER_ORDER_BOOK_HANDLER_HPP

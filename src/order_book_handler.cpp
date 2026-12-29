#include <array>
#include <cstdint>
#include <expected>
#include <iostream>
#include <itch/messages.hpp>
#include <numeric>
#include <orderbook/order_book.hpp>
#include <replay/order_book_handler.hpp>
#include <span>
#include <string>
#include <utility>

namespace replay {

void OrderBookHandler::record_result(
    std::expected<void, lob::OrderBookError> result) {
    if (result.has_value()) [[likely]] {
        return;
    }

    ++errors_counts_[std::to_underlying(result.error())];
    if (total_errors() == 1) {
        std::cout << "First error is: "
                  << lob::OrderBook::error_to_string(result.error()) << "\n";
    }
}

void OrderBookHandler::on_message(const itch::AddOrderMessage& msg) {
    record_result(books_[msg.msg_header.stock_locate].add(
        msg.order_reference_number, to_side(msg.buy_sell_indicator), msg.price,
        msg.shares));
}

void OrderBookHandler::on_message(const itch::AddOrderWithMpidMessage& msg) {
    record_result(books_[msg.msg_header.stock_locate].add(
        msg.order_reference_number, to_side(msg.buy_sell_indicator), msg.price,
        msg.shares));
}

void OrderBookHandler::on_message(const itch::OrderExecutedMessage& msg) {
    record_result(books_[msg.msg_header.stock_locate].execute(
        msg.order_reference_number, msg.executed_shares));
}

void OrderBookHandler::on_message(
    const itch::OrderExecutedWithPriceMessage& msg) {
    record_result(books_[msg.msg_header.stock_locate].execute(
        msg.order_reference_number, msg.executed_shares));
}

void OrderBookHandler::on_message(const itch::OrderCancelMessage& msg) {
    record_result(books_[msg.msg_header.stock_locate].cancel(
        msg.order_reference_number, msg.cancelled_shares));
}

void OrderBookHandler::on_message(const itch::OrderDeleteMessage& msg) {
    record_result(
        books_[msg.msg_header.stock_locate].remove(msg.order_reference_number));
}

void OrderBookHandler::on_message(const itch::OrderReplaceMessage& msg) {
    record_result(books_[msg.msg_header.stock_locate].replace(
        msg.order_reference_number, msg.new_reference_number, msg.price,
        msg.shares));
}

std::uint64_t OrderBookHandler::total_errors() const {
    return std::accumulate(errors_counts_.cbegin(), errors_counts_.cend(),
                           std::uint64_t{0});
}

std::uint64_t
OrderBookHandler::get_errors_count(lob::OrderBookError error) const {
    return errors_counts_[std::to_underlying(error)];
}

void OrderBookHandler::display_results() const {
    std::cout << "total errors: " << total_errors() << "\n";
    std::cout << lob::OrderBook::error_to_string(
                     lob::OrderBookError::DuplicateOrderId)
              << ": " << get_errors_count(lob::OrderBookError::DuplicateOrderId)
              << "\n";
    std::cout << lob::OrderBook::error_to_string(
                     lob::OrderBookError::InsufficientQuantity)
              << ": "
              << get_errors_count(lob::OrderBookError::InsufficientQuantity)
              << "\n";
    std::cout << lob::OrderBook::error_to_string(
                     lob::OrderBookError::InvalidQuantity)
              << ": " << get_errors_count(lob::OrderBookError::InvalidQuantity)
              << "\n";
    std::cout << lob::OrderBook::error_to_string(
                     lob::OrderBookError::UnknownOrderId)
              << ": " << get_errors_count(lob::OrderBookError::UnknownOrderId)
              << "\n";
}
} // namespace replay
#include <cstdint>
#include <expected>
#include <gtest/gtest.h>
#include <initializer_list>
#include <optional>
#include <orderbook/order.hpp>
#include <orderbook/order_book.hpp>
#include <orderbook/price_level.hpp>

namespace {
using namespace lob;
using enum OrderBookError;

template <typename Book>
void expect_level(const Book& book, Side side, Price price,
                  std::initializer_list<Order> expected) {
    SCOPED_TRACE(testing::Message() << "price=" << price << " side="
                                    << (side == Side::BUY ? "buy" : "sell"));
    const auto orders = book.orders_at(side, price);
    ASSERT_EQ(orders.size(), expected.size());
    std::uint64_t total = 0;
    auto it = orders.begin();
    for (const auto& order : expected) {
        EXPECT_EQ(it->id, order.id);
        EXPECT_EQ(it->remaining_qty, order.remaining_qty);
        EXPECT_TRUE(book.contains(order.id));
        total += order.remaining_qty;
        ++it;
    }
    EXPECT_EQ(book.quantity_at(side, price), total);
}

template <typename Book>
class OrderBookTest : public ::testing::Test {
protected:
    Book order_book;

    void SetUp() override {
        ASSERT_TRUE(order_book.add(1, Side::BUY, 100, 50).has_value());
        ASSERT_TRUE(order_book.add(2, Side::BUY, 100, 25).has_value());
        ASSERT_TRUE(order_book.add(3, Side::BUY, 99, 100).has_value());

        ASSERT_TRUE(order_book.add(4, Side::SELL, 101, 50).has_value());
        ASSERT_TRUE(order_book.add(5, Side::SELL, 101, 75).has_value());
        ASSERT_TRUE(order_book.add(6, Side::SELL, 102, 100).has_value());
    }

    void expect_rejected(std::expected<void, OrderBookError> result,
                         OrderBookError error) const {
        EXPECT_EQ(result, std::unexpected(error));
        EXPECT_EQ(order_book.order_count(), 6u);
        EXPECT_EQ(order_book.best_bid(), 100u);
        EXPECT_EQ(order_book.best_ask(), 101u);
        EXPECT_FALSE(order_book.contains(7));
        expect_level(order_book, Side::BUY, 100, {{1, 50}, {2, 25}});
        expect_level(order_book, Side::BUY, 99, {{3, 100}});
        expect_level(order_book, Side::SELL, 101, {{4, 50}, {5, 75}});
        expect_level(order_book, Side::SELL, 102, {{6, 100}});
    }
};

enum class Reduction { Cancel, Execute };

template <typename Book, Reduction Operation>
struct ReductionConfig {
    using BookType = Book;
    static constexpr Reduction operation = Operation;
};

template <typename... Books>
struct TestTypes {
    using OrderBooks = testing::Types<Books...>;
    using Reductions =
        testing::Types<ReductionConfig<Books, Reduction::Cancel>...,
                       ReductionConfig<Books, Reduction::Execute>...>;
};

using Implementations = TestTypes<OrderBook>;

template <typename Book>
class OrderBookQueries : public testing::Test {};

TYPED_TEST_SUITE(OrderBookQueries, Implementations::OrderBooks);

TYPED_TEST(OrderBookQueries, EmptyBookHasNoQuotesOrOrders) {
    const TypeParam book;
    EXPECT_EQ(book.best_bid(), std::nullopt);
    EXPECT_EQ(book.best_ask(), std::nullopt);
    EXPECT_EQ(book.order_count(), 0u);
    EXPECT_FALSE(book.contains(1));
    expect_level(book, Side::BUY, 100, {});
    expect_level(book, Side::SELL, 100, {});
}

TYPED_TEST(OrderBookQueries, SamePriceOnOppositeSidesHasIndependentQueues) {
    TypeParam book;
    ASSERT_TRUE(book.add(1, Side::BUY, 100, 10));
    EXPECT_EQ(book.best_ask(), std::nullopt);
    expect_level(book, Side::SELL, 100, {});
    ASSERT_TRUE(book.add(2, Side::SELL, 100, 20));
    expect_level(book, Side::BUY, 100, {{1, 10}});
    expect_level(book, Side::SELL, 100, {{2, 20}});
    ASSERT_TRUE(book.remove(1));
    EXPECT_EQ(book.best_bid(), std::nullopt);
    EXPECT_EQ(book.best_ask(), 100u);
    expect_level(book, Side::SELL, 100, {{2, 20}});
}

TYPED_TEST_SUITE(OrderBookTest, Implementations::OrderBooks);

TYPED_TEST(OrderBookTest, SnapshotSurvivesPartialFillAndLevelRemoval) {
    const auto snapshot = this->order_book.orders_at(Side::BUY, 99);
    ASSERT_TRUE(this->order_book.execute(3, 25));
    ASSERT_TRUE(this->order_book.remove(3));
    expect_level(this->order_book, Side::BUY, 99, {});
    ASSERT_EQ(snapshot.size(), 1u);
    EXPECT_EQ(snapshot.front().id, 3u);
    EXPECT_EQ(snapshot.front().remaining_qty, 100u);
}

TYPED_TEST(OrderBookTest, AddOrderAddsPriceLevel) {
    ASSERT_TRUE(this->order_book.add(0, Side::BUY, 1, 2));
    EXPECT_EQ(this->order_book.order_count(), 7u);
    EXPECT_EQ(this->order_book.best_bid(), 100u);
    expect_level(this->order_book, Side::BUY, 1, {{0, 2}});
}

TYPED_TEST(OrderBookTest, OrdersInFifo) {
    ASSERT_TRUE(this->order_book.add(7, Side::BUY, 100, 100));
    EXPECT_EQ(this->order_book.order_count(), 7u);
    expect_level(this->order_book, Side::BUY, 100,
                 {{1, 50}, {2, 25}, {7, 100}});
}

TYPED_TEST(OrderBookTest, LevelTotalCanExceedMaximumOrderQuantity) {
    ASSERT_TRUE(this->order_book.add(UINT64_MAX, Side::SELL, 102, UINT32_MAX));
    expect_level(this->order_book, Side::SELL, 102,
                 {{6, 100}, {UINT64_MAX, UINT32_MAX}});
    ASSERT_TRUE(this->order_book.remove(UINT64_MAX));
    expect_level(this->order_book, Side::SELL, 102, {{6, 100}});
}

TYPED_TEST(OrderBookTest, AddDuplicateOrder) {
    this->expect_rejected(this->order_book.add(1, Side::SELL, 103, 2),
                          DuplicateOrderId);
    expect_level(this->order_book, Side::SELL, 103, {});
}

TYPED_TEST(OrderBookTest, AddRejectsZeroQuantity) {
    this->expect_rejected(this->order_book.add(7, Side::BUY, 98, 0),
                          InvalidQuantity);
    expect_level(this->order_book, Side::BUY, 98, {});
}

template <typename Config>
class ReductionTest : public OrderBookTest<typename Config::BookType> {
protected:
    auto reduce(OrderId id, Quantity qty) {
        if constexpr (Config::operation == Reduction::Cancel) {
            return this->order_book.cancel(id, qty);
        } else {
            return this->order_book.execute(id, qty);
        }
    }
};

TYPED_TEST_SUITE(ReductionTest, Implementations::Reductions);

TYPED_TEST(ReductionTest, PartialReductionPreservesPriority) {
    ASSERT_TRUE(this->reduce(1, 20));
    EXPECT_EQ(this->order_book.order_count(), 6u);
    expect_level(this->order_book, Side::BUY, 100, {{1, 30}, {2, 25}});
}

TYPED_TEST(ReductionTest, FullReductionKeepsOtherOrdersAtLevel) {
    ASSERT_TRUE(this->reduce(4, 50));
    EXPECT_FALSE(this->order_book.contains(4));
    EXPECT_EQ(this->order_book.order_count(), 5u);
    EXPECT_EQ(this->order_book.best_ask(), 101u);
    expect_level(this->order_book, Side::SELL, 101, {{5, 75}});
}

TYPED_TEST(ReductionTest, LastReductionRevealsNextBestAsk) {
    ASSERT_TRUE(this->reduce(4, 50));
    ASSERT_TRUE(this->reduce(5, 25));
    ASSERT_TRUE(this->reduce(5, 50));
    EXPECT_FALSE(this->order_book.contains(5));
    EXPECT_EQ(this->order_book.order_count(), 4u);
    EXPECT_EQ(this->order_book.best_ask(), 102u);
    expect_level(this->order_book, Side::SELL, 101, {});
}

TYPED_TEST(ReductionTest, RejectsUnknownOrder) {
    this->expect_rejected(this->reduce(7, 1), UnknownOrderId);
}

TYPED_TEST(ReductionTest, RejectsZeroQuantity) {
    this->expect_rejected(this->reduce(1, 0), InvalidQuantity);
}

TYPED_TEST(ReductionTest, RejectsMoreThanOrderEvenWhenLevelHasEnough) {
    this->expect_rejected(this->reduce(1, 51), InsufficientQuantity);
}

TYPED_TEST(OrderBookTest, RemoveMiddleOrderAfterPartialFillKeepsNeighbors) {
    ASSERT_TRUE(this->order_book.add(7, Side::BUY, 100, 40));
    ASSERT_TRUE(this->order_book.execute(2, 10));
    ASSERT_TRUE(this->order_book.remove(2));
    EXPECT_FALSE(this->order_book.contains(2));
    EXPECT_EQ(this->order_book.order_count(), 6u);
    expect_level(this->order_book, Side::BUY, 100, {{1, 50}, {7, 40}});
}

TYPED_TEST(OrderBookTest, RemoveLastOrderRevealsNextBestBid) {
    ASSERT_TRUE(this->order_book.remove(1));
    ASSERT_TRUE(this->order_book.remove(2));
    EXPECT_EQ(this->order_book.best_bid(), 99u);
    EXPECT_EQ(this->order_book.best_ask(), 101u);
    expect_level(this->order_book, Side::BUY, 100, {});
    ASSERT_TRUE(this->order_book.remove(3));
    EXPECT_EQ(this->order_book.best_bid(), std::nullopt);
}

TYPED_TEST(OrderBookTest, RemoveRejectsUnknownOrder) {
    this->expect_rejected(this->order_book.remove(7), UnknownOrderId);
}

TYPED_TEST(OrderBookTest, ReplaceAtSamePriceMovesFrontOrderToBack) {
    ASSERT_TRUE(this->order_book.replace(1, 7, 100, 80));
    EXPECT_FALSE(this->order_book.contains(1));
    EXPECT_EQ(this->order_book.order_count(), 6u);
    expect_level(this->order_book, Side::BUY, 100, {{2, 25}, {7, 80}});
}

TYPED_TEST(OrderBookTest, ReplaceAfterFillAppendsNewTotalAtExistingLevel) {
    ASSERT_TRUE(this->order_book.execute(6, 30));
    ASSERT_TRUE(this->order_book.replace(6, 7, 101, 40));
    EXPECT_FALSE(this->order_book.contains(6));
    EXPECT_EQ(this->order_book.order_count(), 6u);
    expect_level(this->order_book, Side::SELL, 102, {});
    expect_level(this->order_book, Side::SELL, 101,
                 {{4, 50}, {5, 75}, {7, 40}});
    ASSERT_TRUE(this->order_book.cancel(7, 10));
    expect_level(this->order_book, Side::SELL, 101,
                 {{4, 50}, {5, 75}, {7, 30}});
}

TYPED_TEST(OrderBookTest, ReplaceSoleBestBidCreatesNewLevel) {
    ASSERT_TRUE(this->order_book.remove(2));
    ASSERT_TRUE(this->order_book.replace(1, 7, 98, 30));
    EXPECT_EQ(this->order_book.best_bid(), 99u);
    EXPECT_EQ(this->order_book.best_ask(), 101u);
    expect_level(this->order_book, Side::BUY, 100, {});
    expect_level(this->order_book, Side::BUY, 98, {{7, 30}});
}

TYPED_TEST(OrderBookTest, ReplaceRejectsUnknownOrder) {
    this->expect_rejected(this->order_book.replace(8, 7, 99, 10),
                          UnknownOrderId);
}

TYPED_TEST(OrderBookTest, ReplaceRejectsZeroQuantity) {
    this->expect_rejected(this->order_book.replace(1, 7, 99, 0),
                          InvalidQuantity);
}

TYPED_TEST(OrderBookTest, ReplaceRejectsIdAlreadyOnOtherSide) {
    this->expect_rejected(this->order_book.replace(1, 4, 99, 10),
                          DuplicateOrderId);
}

TYPED_TEST(OrderBookTest, ReplaceRejectsUnchangedId) {
    this->expect_rejected(this->order_book.replace(1, 1, 99, 10),
                          DuplicateOrderId);
}
} // namespace

#include "event.hpp"
#include <algorithm>
#include <benchmark/benchmark.h>
#include <cstddef>
#include <format>
#include <limits>
#include <numeric>
#include <orderbook/order_book.hpp>
#include <random>
#include <span>
#include <unordered_set>
#include <vector>

namespace {

class OrderBookFixture : public benchmark::Fixture {
protected:
    std::vector<Event> initial_orders;
    std::vector<Event> existing_level_orders;
    std::vector<Event> new_level_orders;
    std::vector<Event> targets;
    std::mt19937_64 rng;

    void SetUp(benchmark::State& state) override {
        initial_orders.clear();
        existing_level_orders.clear();
        new_level_orders.clear();
        targets.clear();
        rng.seed(42);

        if (state.range(0) <= 0 || state.range(1) <= 0 || state.range(2) <= 0) {
            state.SkipWithError(
                "Levels, orders per level and batch size must be positive");
            return;
        }

        const auto num_levels = static_cast<std::size_t>(state.range(0));
        const auto orders_per_level = static_cast<std::size_t>(state.range(1));
        const auto batch_size = static_cast<std::size_t>(state.range(2));
        if (num_levels + batch_size - 1 >
                std::numeric_limits<lob::Price>::max() ||
            orders_per_level > initial_orders.max_size() / num_levels) {
            state.SkipWithError(
                "Requested workload exceeds price or order capacity");
            return;
        }

        const auto initial_count = num_levels * orders_per_level;
        initial_orders.reserve(initial_count);
        existing_level_orders.reserve(batch_size);
        new_level_orders.reserve(batch_size);

        const auto prices = generate_candidate_prices(num_levels + batch_size);
        const auto ids = generate_unique_ids(initial_count + batch_size);

        for (std::size_t i = 0; i < num_levels; ++i) {
            for (std::size_t j = 0; j < orders_per_level; ++j) {
                initial_orders.push_back(
                    {.order_id = ids.at(i * orders_per_level + j),
                     .price = prices.at(i),
                     .quantity = 100,
                     .type = EventType::ADD_ORDER,
                     .side = lob::Side::BUY});
            }
        }

        // Keep one untouched order per multi-order level. With depth one,
        // every full reduction instead deletes its level.
        const auto eligible =
            orders_per_level == 1 ? initial_count : initial_count - num_levels;
        if (batch_size <= eligible) {
            targets.reserve(eligible);
            for (std::size_t i = 0; i < initial_count; ++i) {
                if (orders_per_level == 1 || i % orders_per_level != 0) {
                    targets.push_back(initial_orders[i]);
                }
            }
        }

        std::ranges::shuffle(initial_orders, rng);

        std::uniform_int_distribution<std::size_t> existing_level_gen(
            0, num_levels - 1);

        // Separate books receive identical orders except for the target price.
        for (std::size_t i = 0; i < batch_size; ++i) {
            Event order{.order_id = ids.at(initial_count + i),
                        .price = prices.at(existing_level_gen(rng)),
                        .quantity = 100,
                        .type = EventType::ADD_ORDER,
                        .side = lob::Side::BUY};
            existing_level_orders.push_back(order);
            order.price = prices.at(num_levels + i);
            new_level_orders.push_back(order);
        }

        // Sample independently of insertion order without changing the add inputs.
        if (!targets.empty()) {
            std::ranges::shuffle(targets, rng);
            targets.resize(batch_size);
        }
    }

    template <typename Operation>
    void benchmark_operations(benchmark::State& state,
                              std::span<const Event> orders, Operation apply);

    enum class Destination { SamePrice, ExistingLevel, NewLevel };
    void benchmark_replace(benchmark::State& state, Destination destination);

    bool populate(lob::OrderBook& book) {
        for (const auto& order : initial_orders) {
            if (auto res = book.add(order.order_id, order.side, order.price,
                                    order.quantity);
                !res.has_value()) {
                return false;
            }
        }
        return true;
    }

    std::vector<lob::OrderId> generate_unique_ids(std::size_t num_ids) {
        std::unordered_set<lob::OrderId> seen;
        std::vector<lob::OrderId> ids;
        ids.reserve(num_ids);
        seen.reserve(num_ids);

        while (ids.size() < num_ids) {
            if (const auto id = rng(); seen.insert(id).second) {
                ids.push_back(id);
            }
        }

        return ids;
    }

    std::vector<lob::Price> generate_candidate_prices(std::size_t num_prices) {
        std::vector<lob::Price> prices(num_prices);
        std::iota(prices.begin(), prices.end(), lob::Price{0});
        std::ranges::shuffle(prices, rng);

        return prices;
    }
};

template <typename Operation>
void OrderBookFixture::benchmark_operations(benchmark::State& state,
                                            std::span<const Event> orders,
                                            Operation apply) {
    if (state.skipped()) {
        return;
    }
    if (orders.empty()) {
        state.SkipWithError("Batch exceeds the available distinct target orders");
        return;
    }
    for (auto _ : state) {
        state.PauseTiming();
        {
            lob::OrderBook book;
            if (!populate(book)) {
                state.SkipWithError("Orderbook population failed");
                return;
            }
            state.ResumeTiming();
            for (const auto& order : orders) {
                if (auto res = apply(book, order); !res.has_value()) {
                    state.SkipWithError(std::format(
                        "Order {} failed: {}", order.order_id,
                        lob::OrderBook::error_to_string(res.error())));
                    return;
                }
            }

            benchmark::DoNotOptimize(book);
            benchmark::ClobberMemory();
            state.PauseTiming();
        }
        state.ResumeTiming();
    }
    state.SetItemsProcessed(state.iterations() * orders.size());
}

constexpr auto add_order = [](lob::OrderBook& book, const Event& order) {
    return book.add(order.order_id, order.side, order.price, order.quantity);
};

BENCHMARK_DEFINE_F(OrderBookFixture,
                   AddOrdersExistingLevel)(benchmark::State& state) {
    benchmark_operations(state, existing_level_orders, add_order);
}

BENCHMARK_DEFINE_F(OrderBookFixture, AddOrdersNewLevel)(benchmark::State& state) {
    benchmark_operations(state, new_level_orders, add_order);
}

BENCHMARK_DEFINE_F(OrderBookFixture, CancelPartial)(benchmark::State& state) {
    benchmark_operations(state, targets, [](auto& book, const Event& order) {
        return book.cancel(order.order_id, order.quantity / 2);
    });
}

BENCHMARK_DEFINE_F(OrderBookFixture, CancelFull)(benchmark::State& state) {
    benchmark_operations(state, targets, [](auto& book, const Event& order) {
        return book.cancel(order.order_id, order.quantity);
    });
}

BENCHMARK_DEFINE_F(OrderBookFixture, ExecutePartial)(benchmark::State& state) {
    benchmark_operations(state, targets, [](auto& book, const Event& order) {
        return book.execute(order.order_id, order.quantity / 2);
    });
}

BENCHMARK_DEFINE_F(OrderBookFixture, ExecuteFull)(benchmark::State& state) {
    benchmark_operations(state, targets, [](auto& book, const Event& order) {
        return book.execute(order.order_id, order.quantity);
    });
}

BENCHMARK_DEFINE_F(OrderBookFixture, Remove)(benchmark::State& state) {
    benchmark_operations(state, targets, [](auto& book, const Event& order) {
        return book.remove(order.order_id);
    });
}

void OrderBookFixture::benchmark_replace(benchmark::State& state,
                                         Destination destination) {
    // Prepare replacement IDs and prices before starting the timer.
    for (std::size_t i = 0; i < targets.size(); ++i) {
        auto& order = targets[i];
        order.type = EventType::REPLACE_ORDER;
        order.new_order_id = new_level_orders[i].order_id;
        order.quantity /= 2;
        if (destination == Destination::NewLevel) {
            order.price = new_level_orders[i].price;
        } else if (destination == Destination::ExistingLevel) {
            // Pick a different resting price even if the sampled price matches.
            const auto price = existing_level_orders[i].price;
            if (price != order.price) {
                order.price = price;
            } else {
                const auto other = std::ranges::find_if(
                    initial_orders, [price](const Event& e) {
                        return e.price != price;
                    });
                if (other == initial_orders.end()) {
                    state.SkipWithError("Replacement needs two price levels");
                    return;
                }
                order.price = other->price;
            }
        }
    }
    benchmark_operations(state, targets, [](auto& book, const Event& order) {
        return book.replace(order.order_id, order.new_order_id, order.price,
                            order.quantity);
    });
}

BENCHMARK_DEFINE_F(OrderBookFixture, ReplaceSamePrice)(benchmark::State& state) {
    benchmark_replace(state, Destination::SamePrice);
}

BENCHMARK_DEFINE_F(OrderBookFixture, ReplaceExistingLevel)(benchmark::State& state) {
    benchmark_replace(state, Destination::ExistingLevel);
}

BENCHMARK_DEFINE_F(OrderBookFixture, ReplaceNewLevel)(benchmark::State& state) {
    benchmark_replace(state, Destination::NewLevel);
}

// Bound wall time since each iteration rebuilds 5,000 orders outside timing.
void standard_batches(benchmark::internal::Benchmark* bench) {
    bench->ArgNames({"levels", "depth", "batch"})->Iterations(100);
    for (int batch : {100, 250, 500}) {
        bench->Args({100, 50, batch});
    }
}

void removal_batches(benchmark::internal::Benchmark* bench) {
    standard_batches(bench);
    for (int batch : {100, 250, 500}) {
        bench->Args({5000, 1, batch});
    }
}

BENCHMARK_REGISTER_F(OrderBookFixture, AddOrdersExistingLevel)
    ->Apply(standard_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, AddOrdersNewLevel)
    ->Apply(standard_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, CancelPartial)
    ->Apply(standard_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, CancelFull)
    ->Apply(removal_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, ExecutePartial)
    ->Apply(standard_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, ExecuteFull)
    ->Apply(removal_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, Remove)
    ->Apply(removal_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, ReplaceSamePrice)
    ->Apply(standard_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, ReplaceExistingLevel)
    ->Apply(standard_batches);
BENCHMARK_REGISTER_F(OrderBookFixture, ReplaceNewLevel)
    ->Apply(standard_batches);
} // namespace

BENCHMARK_MAIN();

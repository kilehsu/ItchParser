#include "event.hpp"
#include "event_collector.hpp"
#include <array>
#include <benchmark/benchmark.h>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <itch/dispatcher.hpp>
#include <itch/mapped_file.hpp>
#include <itch/message_reader.hpp>
#include <itch/parser.hpp>
#include <itch/utils.hpp>
#include <orderbook/order_book.hpp>
#include <span>
#include <stdexcept>
#include <vector>

namespace {
using namespace std::chrono_literals;

// AAPL's stock locate in the December 30, 2019 feed.
constexpr std::uint16_t AAPL_LOCATE{13};

struct ReplayData {
    std::vector<Event> events;
    // First event at or after each minute since midnight ET, including 24:00.
    std::array<std::size_t, 24 * 60 + 1> offsets{};
};

ReplayData load_events() {
    ReplayData replay;
    std::size_t next_minute = 0;
    const itch::MappedFile file{TEST_DATA_DIR "/12302019.NASDAQ_ITCH50"};
    itch::MessageReader reader{file.data()};
    EventCollector collector;

    while (true) {
        const auto offset = reader.offset();
        const auto data = reader.next();
        if (!data) {
            throw std::runtime_error(
                std::format("Invalid ITCH frame at byte {}", offset));
        }
        if (data->empty()) {
            break;
        }
        if (data->size() < 3) {
            throw std::runtime_error(
                std::format("Missing stock locate at byte {}", offset));
        }
        if (itch::read_be<std::uint16_t>(data->data() + 1) != AAPL_LOCATE) {
            continue;
        }
        const auto index = collector.events().size();
        if (!itch::dispatch(*data, collector)) {
            throw std::runtime_error(
                std::format("Invalid AAPL message at byte {}", offset));
        }
        if (collector.events().size() == index) {
            continue; // The dispatcher skipped a non-order message.
        }

        const auto header = itch::Parser::parse_header(
            data->first<itch::Parser::MESSAGE_HEADER_BYTES>());
        const auto minute = std::chrono::duration_cast<std::chrono::minutes>(
            std::chrono::nanoseconds{header.timestamp});
        const auto current = static_cast<std::size_t>(minute.count());
        // A backwards minute would make a time window non-contiguous.
        if (minute >= 24h || current + 1 < next_minute) {
            throw std::runtime_error(std::format(
                "Invalid or out-of-order minute at byte {}", offset));
        }
        while (next_minute <= current) {
            replay.offsets[next_minute++] = index;
        }
    }

    if (collector.events().empty()) {
        throw std::runtime_error("No AAPL order events found");
    }
    replay.events = collector.take_events();
    while (next_minute < replay.offsets.size()) {
        replay.offsets[next_minute++] = replay.events.size();
    }
    return replay;
}

const ReplayData& get_events() {
    static const auto events = load_events();
    return events;
}

std::expected<void, lob::OrderBookError> process_event(lob::OrderBook& book,
                                                       const Event& event) {
    switch (event.type) {
    case EventType::ADD_ORDER:
        return book.add(event.order_id, event.side, event.price,
                        event.quantity);
    case EventType::CANCEL_ORDER:
        return book.cancel(event.order_id, event.quantity);
    case EventType::EXECUTE_ORDER:
        return book.execute(event.order_id, event.quantity);
    case EventType::REMOVE_ORDER:
        return book.remove(event.order_id);
    case EventType::REPLACE_ORDER:
        return book.replace(event.order_id, event.new_order_id, event.price,
                            event.quantity);
    }
    throw std::logic_error("Unknown benchmark event type");
}

bool replay_events(benchmark::State& state, lob::OrderBook& book,
                   std::span<const Event> events) {
    for (const auto& event : events) {
        if (auto result = process_event(book, event); !result) [[unlikely]] {
            state.SkipWithError(
                std::format("Order {} failed: {}", event.order_id,
                            lob::OrderBook::error_to_string(result.error())));
            return false;
        }
    }
    return true;
}

void touch_events(std::span<const Event> events) {
    std::uint64_t checksum = 0;
    for (const auto& event : events) {
        checksum += event.order_id;
    }
    benchmark::DoNotOptimize(checksum);
}

void benchmark_replay(benchmark::State& state, std::span<const Event> warmup,
                      std::span<const Event> measured) {
    if (measured.empty()) {
        state.SkipWithError("No events in the selected window");
        return;
    }

    for (auto _ : state) {
        state.PauseTiming();
        {
            lob::OrderBook book;
            if (!replay_events(state, book, warmup)) {
                return;
            }
            // Touch the measured input without applying any updates to the
            // book.
            touch_events(measured);
            state.ResumeTiming();
            if (!replay_events(state, book, measured)) {
                return;
            }
            benchmark::DoNotOptimize(book);
            benchmark::ClobberMemory();
            state.PauseTiming();
        }
        state.ResumeTiming();
    }
    state.SetItemsProcessed(state.iterations() * measured.size());
    state.counters["events_per_replay"] = static_cast<double>(measured.size());
}

void BM_FullDayReplay(benchmark::State& state) {
    benchmark_replay(state, {}, get_events().events);
}

void BM_SteadyStateReplay(benchmark::State& state, std::chrono::minutes start,
                          std::chrono::minutes end) {
    const auto& replay = get_events();
    const std::span<const Event> events = replay.events;
    const auto first = replay.offsets.at(start.count());
    const auto last = replay.offsets.at(end.count());
    benchmark_replay(state, events.first(first),
                     events.subspan(first, last - first));
}

BENCHMARK(BM_FullDayReplay);
BENCHMARK_CAPTURE(BM_SteadyStateReplay, Opening, 9h + 30min, 10h);
BENCHMARK_CAPTURE(BM_SteadyStateReplay, Morning, 10h, 11h);
BENCHMARK_CAPTURE(BM_SteadyStateReplay, Midday, 12h, 13h);
BENCHMARK_CAPTURE(BM_SteadyStateReplay, Closing, 15h, 16h);
} // namespace

BENCHMARK_MAIN();

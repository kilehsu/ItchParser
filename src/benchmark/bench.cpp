#include <algorithm>
#include <benchmark/benchmark.h>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <itch/parser.hpp>
#include <itch/utils.hpp>
#include <numeric>
#include <random>
#include <span>
#include <vector>

static std::vector<std::byte> generate_bytes(const std::size_t n) {
    static std::mt19937 gen{42};
    static std::uniform_int_distribution dist{0, 255};

    std::vector<std::byte> bytes(n);

    for (auto& byte : bytes) {
        byte = static_cast<std::byte>(dist(gen));
    }

    return bytes;
}

static std::vector<std::size_t> generate_indices(const std::size_t n) {
    static std::mt19937 gen{42};
    std::vector<std::size_t> res(n);
    std::iota(res.begin(), res.end(), 0);

    std::ranges::shuffle(res, gen);
    return res;
}

static void BM_read_ts(benchmark::State& state) {
    const auto bytes = generate_bytes(state.range(0));
    const auto indices = generate_indices(state.range(0) - 8);

    for (auto _ : state) {
        for (const auto idx : indices) {
            auto res = itch::read_be<std::uint64_t>(bytes.data() + idx) >> 16;
            benchmark::DoNotOptimize(res);
        }
    }
}

static std::uint64_t read_timestamp_6b(const std::byte* buf) {
    std::uint64_t timestamp = 0;
    constexpr auto size = itch::Parser::TIMESTAMP_SIZE;
    auto* dest = reinterpret_cast<std::byte*>(&timestamp);
    std::memcpy(dest + (sizeof(timestamp) - size), buf, size);
    if constexpr (std::endian::native == std::endian::little) {
        return std::byteswap(timestamp);
    }
    return timestamp;
}

static void BM_read_ts_6b(benchmark::State& state) {
    const auto bytes = generate_bytes(state.range(0));
    const auto indices = generate_indices(state.range(0) - 8);

    for (auto _ : state) {
        for (auto const idx : indices) {
            auto res = read_timestamp_6b(bytes.data() + idx);
            benchmark::DoNotOptimize(res);
        }
    }
}

static void BM_add_order_message_parser(benchmark::State& state) {
    const auto bytes =
        generate_bytes(itch::Parser::ADD_ORDER_MESSAGE_BYTES * state.range(0));

    for (auto _ : state) {
        for (std::size_t i = 0; i < bytes.size();
             i += itch::Parser::ADD_ORDER_MESSAGE_BYTES) {
            auto add_order_msg = itch::Parser::parse_add_order(
                std::span<const std::byte,
                          itch::Parser::ADD_ORDER_MESSAGE_BYTES>{
                    bytes.data() + i, itch::Parser::ADD_ORDER_MESSAGE_BYTES});
            benchmark::DoNotOptimize(add_order_msg);
        }
    }

    state.SetBytesProcessed(
        state.iterations() *
        static_cast<std::uint64_t>(itch::Parser::ADD_ORDER_MESSAGE_BYTES *
                              state.range(0)));

    state.counters["msgs_per_second"] =
        benchmark::Counter(static_cast<double>(state.range(0)),
                           benchmark::Counter::kIsIterationInvariantRate);
}

static void BM_add_order_message_parser_latency(benchmark::State& state) {
    constexpr auto SIZE = itch::Parser::ADD_ORDER_MESSAGE_BYTES;
    const auto n = static_cast<std::size_t>(state.range(0));
    const auto bytes = generate_bytes(SIZE * n);
    std::size_t idx = 0;

    for (auto _ : state) {
        auto add_order_msg = itch::Parser::parse_add_order(
            std::span<const std::byte, SIZE>{bytes.data() + idx * SIZE, SIZE});

        idx = add_order_msg.order_reference_number & (n - 1);
        benchmark::DoNotOptimize(add_order_msg);
    }

    benchmark::DoNotOptimize(idx);
}

// BENCHMARK(BM_read_ts)->RangeMultiplier(2)->Range(64, 8192);
// BENCHMARK(BM_read_ts_6b)->RangeMultiplier(2)->Range(64, 8192);
// BENCHMARK(BM_add_order_message_parser)
//     ->RangeMultiplier(2)
//     ->Range(1 << 6, 1 << 20);

BENCHMARK(BM_add_order_message_parser_latency)
    ->RangeMultiplier(2)
    ->Range(1 << 6, 1 << 20);

BENCHMARK_MAIN();

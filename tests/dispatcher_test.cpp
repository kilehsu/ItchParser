#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <itch/dispatcher.hpp>
#include <itch/message_traits.hpp>
#include <itch/messages.hpp>
#include <span>
#include <string>

namespace {
struct DummyMessage {};
} // namespace

namespace itch {
template <>
struct MessageTraits<DummyMessage> {
    static constexpr std::size_t size = 2;
    static inline int decode_count{};

    static DummyMessage decode(std::span<const std::byte, size>) {
        ++decode_count;
        return {};
    }
};
} // namespace ITCH

namespace {
using namespace itch;

template <typename Message>
struct Counter {
    int calls{};
    void on_message(const Message&) { ++calls; }
};

// Record which overload ran independently of the type byte in the header.
struct Recorder {
    std::string calls;
    std::uint64_t last_add_reference{};

    void on_message(const AddOrderMessage& msg) {
        calls += 'A';
        last_add_reference = msg.order_reference_number;
    }
    void on_message(const OrderExecutedMessage&) { calls += 'E'; }
    void on_message(const OrderDeleteMessage&) { calls += 'D'; }
    void on_message(const OrderCancelMessage&) { calls += 'X'; }
    void on_message(const AddOrderWithMpidMessage&) { calls += 'F'; }
    void on_message(const OrderExecutedWithPriceMessage&) { calls += 'C'; }
    void on_message(const OrderReplaceMessage&) { calls += 'U'; }
};

static_assert(HandlesMessage<Counter<AddOrderMessage>, AddOrderMessage>);
static_assert(!HandlesMessage<Counter<AddOrderMessage>, OrderExecutedMessage>);
static_assert(HandlesMessage<Recorder, AddOrderMessage>);
static_assert(HandlesMessage<Recorder, OrderExecutedMessage>);

constexpr std::array<std::byte, 36> add_order{std::byte{'A'}};

TEST(DispatcherTest, EmptyMessage) {
    Recorder handler;
    const auto result = dispatch({}, handler);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DispatchError::EmptyMessage);
    EXPECT_TRUE(handler.calls.empty());
}

TEST(DispatcherTest, UnknownMessageTypeIsSkipped) {
    Recorder handler;
    auto unknown = add_order;
    unknown[0] = std::byte{'?'};
    EXPECT_TRUE(dispatch(unknown, handler).has_value());
    EXPECT_TRUE(handler.calls.empty());
}

struct WireMessage {
    char type;
    std::size_t size;
};

class RoutingTest : public testing::TestWithParam<WireMessage> {
protected:
    Recorder handler;
    std::array<std::byte, 41> buffer{};

    void SetUp() override {
        buffer[0] = static_cast<std::byte>(GetParam().type);
    }
};

TEST_P(RoutingTest, CallsOnlyMatchingOverloadOnce) {
    const auto [type, size] = GetParam();
    ASSERT_TRUE(dispatch(std::span{buffer}.first(size), handler).has_value());
    EXPECT_EQ(handler.calls, std::string(1, type));
}

TEST_P(RoutingTest, RejectsShortAndLongMessagesWithoutCallingHandler) {
    const auto size = GetParam().size;
    for (const auto length : {size - 1, size + 1}) {
        SCOPED_TRACE(length);
        const auto result = dispatch(std::span{buffer}.first(length), handler);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), DispatchError::InvalidLength);
        EXPECT_TRUE(handler.calls.empty());
    }
}

// Keep wire lengths independent of the traits used by the dispatcher.
INSTANTIATE_TEST_SUITE_P(
    OrderMessages, RoutingTest,
    testing::Values(WireMessage{'A', 36}, WireMessage{'E', 31},
                    WireMessage{'D', 19}, WireMessage{'X', 23},
                    WireMessage{'F', 40}, WireMessage{'C', 36},
                    WireMessage{'U', 35}),
    [](const testing::TestParamInfo<WireMessage>& info) {
        return std::string(1, info.param.type);
    });

TEST(DispatcherTest, PreservesDecodedDataAndHandlerStateAcrossErrors) {
    Recorder handler;
    auto bytes = add_order;
    bytes[11] = std::byte{0x81};
    bytes[18] = std::byte{0x23};
    ASSERT_TRUE(dispatch(bytes, handler).has_value());
    EXPECT_EQ(handler.last_add_reference, 0x8100000000000023ULL);

    EXPECT_FALSE(dispatch(std::span{bytes}.first<35>(), handler).has_value());
    EXPECT_EQ(handler.calls, "A");

    bytes[18] = std::byte{0x45};
    ASSERT_TRUE(dispatch(bytes, handler).has_value());
    EXPECT_EQ(handler.calls, "AA");
    EXPECT_EQ(handler.last_add_reference, 0x8100000000000045ULL);
}

TEST(DispatcherTest, OnlyInterestedHandlersReceiveTheMessage) {
    Counter<AddOrderMessage> first, last;
    Counter<OrderExecutedMessage> other;
    ASSERT_TRUE(dispatch(add_order, first, other, last).has_value());
    EXPECT_EQ(first.calls, 1);
    EXPECT_EQ(other.calls, 0);
    EXPECT_EQ(last.calls, 1);
}

TEST(DispatcherTest, ValidatesLengthEvenWithoutInterestedHandlers) {
    Counter<OrderExecutedMessage> other;
    EXPECT_TRUE(dispatch(add_order, other).has_value());
    const auto result = dispatch(std::span{add_order}.first<35>(), other);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DispatchError::InvalidLength);
    EXPECT_EQ(other.calls, 0);
}

TEST(DispatcherTest, NoHandlersProvided) {
    EXPECT_TRUE(dispatch(add_order).has_value());
}

// Exercise the generic decoder without registering a test type in dispatch().
class DecodeTest : public testing::Test {
protected:
    using Traits = MessageTraits<DummyMessage>;
    std::array<std::byte, Traits::size> bytes{};
    void SetUp() override { Traits::decode_count = 0; }
};

TEST_F(DecodeTest, NoInterestedHandlersSkipsDecode) {
    Counter<AddOrderMessage> other;
    EXPECT_TRUE(decode_and_dispatch<DummyMessage>(bytes, other).has_value());
    EXPECT_EQ(Traits::decode_count, 0);
    EXPECT_EQ(other.calls, 0);
}

TEST_F(DecodeTest, OneHandlerDecodesOnce) {
    Counter<DummyMessage> handler;
    EXPECT_TRUE(decode_and_dispatch<DummyMessage>(bytes, handler).has_value());
    EXPECT_EQ(Traits::decode_count, 1);
    EXPECT_EQ(handler.calls, 1);
}

TEST_F(DecodeTest, ThreeHandlersShareOneDecodeInArgumentOrder) {
    struct Handler {
        std::string& calls;
        char id;
        void on_message(const DummyMessage&) { calls += id; }
    };
    std::string calls;
    Handler a{calls, 'a'}, b{calls, 'b'}, c{calls, 'c'};
    EXPECT_TRUE(decode_and_dispatch<DummyMessage>(bytes, c, a, b).has_value());
    EXPECT_EQ(Traits::decode_count, 1);
    EXPECT_EQ(calls, "cab");
}

TEST_F(DecodeTest, MixedHandlersShareOneDecode) {
    Counter<DummyMessage> first, last;
    Counter<AddOrderMessage> other;
    const auto result =
        decode_and_dispatch<DummyMessage>(bytes, first, other, last);
    EXPECT_TRUE(result.has_value());
    EXPECT_EQ(Traits::decode_count, 1);
    EXPECT_EQ(first.calls, 1);
    EXPECT_EQ(other.calls, 0);
    EXPECT_EQ(last.calls, 1);
}

TEST_F(DecodeTest, InvalidLengthSkipsDecodeAndHandler) {
    Counter<DummyMessage> handler;
    const auto result =
        decode_and_dispatch<DummyMessage>(std::span{bytes}.first<1>(), handler);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DispatchError::InvalidLength);
    EXPECT_EQ(Traits::decode_count, 0);
    EXPECT_EQ(handler.calls, 0);
}
} // namespace

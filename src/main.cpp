#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <itch/dispatcher.hpp>
#include <itch/handlers.hpp>
#include <itch/mapped_file.hpp>
#include <itch/message_reader.hpp>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
#include <itch/utils.hpp>
#include <memory>
#include <replay/order_book_handler.hpp>
#include <span>
#include <utility>

static auto read_span(const itch::MessageReader& reader,
                      const std::span<const std::byte> data) {
    const auto msg_type =
        itch::read_be<std::uint8_t>(data.subspan(0, 1).data());

    // std::cout << "message type: " << msg_type << "\n";
    // std::cout << "offset: " << reader.offset() << "\n";
    // std::cout << "successful read! of " << data.size_bytes() << "bytes.\n";

    return msg_type;
}

int main() {
    const itch::MappedFile file{TEST_DATA_DIR "/12302019.NASDAQ_ITCH50"};

    itch::MessageReader reader{file.data()};

    std::array<std::uint64_t, 256> message_types{};

    auto data = reader.next();

    auto books_by_locate = std::make_unique<replay::OrderBooks>();

    itch::StatisticsHandler stats_handler;
    replay::OrderBookHandler order_book_handler{*books_by_locate};
    const auto start = std::chrono::steady_clock::now();
    while (data.has_value()) {
        if (data->size_bytes() == 0) {
            std::cout << "reached EOF\n";
            break;
        }
        auto res =
            itch::dispatch(data.value(), stats_handler, order_book_handler);
        if (!res.has_value()) {
            using itch::DispatchError;
            switch (res.error()) {
            case DispatchError::EmptyMessage:
                std::cout << "empty message\n";
                break;
            case DispatchError::InvalidLength:
                std::cout << "invalid length\n";
                break;
            default:
                break;
            }

            break;
        }
        ++message_types[read_span(reader, data.value())];
        data = reader.next();
    }

    if (!data.has_value()) {
        using itch::MessageReader;
        using ReadError = MessageReader::ReadError;

        switch (data.error()) {
        case ReadError::TruncatedLengthPrefix:
            std::cout << "truncated length prefix\n";
            break;
        case ReadError::InvalidMessageLength:
            std::cout << "invalid msg length\n";
            break;
        case ReadError::TruncatedPayload:
            std::cout << "invalid msg length\n";
            break;
        default:
            std::cout << "unknown error";
            break;
        }
    }
    const auto end = std::chrono::steady_clock::now();

    std::cout << "stats: " << stats_handler << "\n";

    for (std::size_t i = 0; i < message_types.size(); ++i) {
        if (message_types[i] == 0)
            continue;

        std::cout << "msg type: " << static_cast<char>(i)
                  << ", count: " << message_types[i] << '\n';
    }

    order_book_handler.display_results();

    const auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "duration: " << ms.count() << "ms\n";

    return 0;
}
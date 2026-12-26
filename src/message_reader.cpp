#include <cstddef>
#include <cstdint>
#include <expected>
#include <itch/message_reader.hpp>
#include <itch/utils.hpp>
#include <span>

namespace itch {

MessageReader::MessageReader(const std::span<const std::byte> buffer)
    : offset_(0), buffer_(buffer) {}

std::expected<std::span<const std::byte>, MessageReader::ReadError>
MessageReader::next() {
    constexpr std::size_t prefix_size = sizeof(std::uint16_t);
    const auto remaining = buffer_.size_bytes() - offset_;

    if (remaining == 0) {
        return std::span<const std::byte>{};
    }

    if (remaining < prefix_size) {
        return std::unexpected(MessageReader::ReadError::TruncatedLengthPrefix);
    }

    const auto length =
        read_be<std::uint16_t>(buffer_.subspan(offset_, prefix_size).data());

    if (length == 0) {
        return std::unexpected(MessageReader::ReadError::InvalidMessageLength);
    }

    if (length > remaining - prefix_size) {
        return std::unexpected(MessageReader::ReadError::TruncatedPayload);
    }

    auto res = buffer_.subspan(offset_ + prefix_size, length);
    offset_ += prefix_size + length;
    return res;
}
} // namespace ITCH
// namespace ITCH

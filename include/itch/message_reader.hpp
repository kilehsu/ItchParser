#ifndef ITCHPARSER_MESSAGEREADER_HPP
#define ITCHPARSER_MESSAGEREADER_HPP
#include <cstddef>
#include <expected>
#include <span>
namespace ITCH {
class MessageReader {

private:
    std::size_t offset_;
    std::span<const std::byte> buffer_;

public:
    enum class ReadError {
        TruncatedLengthPrefix,
        InvalidMessageLength,
        TruncatedPayload
    };

    explicit MessageReader(std::span<const std::byte>);
    std::expected<std::span<const std::byte>, ReadError> next();

    std::size_t offset() const { return offset_; }
};
} // namespace ITCH
#endif // ITCHPARSER_MESSAGEREADER_HPP

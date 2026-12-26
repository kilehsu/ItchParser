

#ifndef ITCHPARSER_MAPPED_FILE_HPP
#define ITCHPARSER_MAPPED_FILE_HPP
#include <cstddef>
#include <span>
#include <string>
namespace itch {
struct MappedFile {
private:
    void* data_;
    std::size_t size_;
    void release() noexcept;

public:
    explicit MappedFile(const std::string& path);
    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;
    MappedFile(MappedFile&&) noexcept;
    MappedFile& operator=(MappedFile&&) noexcept;
    ~MappedFile();

    std::span<const std::byte> data() const {
        return std::span{static_cast<const std::byte*>(data_), size_};
    }
    std::size_t size() const { return size_; }
};
} // namespace ITCH
#endif // ITCHPARSER_MAPPED_FILE_HPP

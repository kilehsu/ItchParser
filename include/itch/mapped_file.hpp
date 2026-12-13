

#ifndef ITCHPARSER_MAPPED_FILE_HPP
#define ITCHPARSER_MAPPED_FILE_HPP
#include <cstddef>
#include <string>
namespace ITCH {
struct MappedFile {
private:
    void* data_;
    std::size_t size_;

public:
    MappedFile(const std::string& path);
    ~MappedFile();

    void* data() const { return data_; }
    std::size_t size() const { return size_; }
};
} // namespace ITCH
#endif // ITCHPARSER_MAPPED_FILE_HPP

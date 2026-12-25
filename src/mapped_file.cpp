#include <cerrno>
#include <cstddef>
#include <itch/mapped_file.hpp>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <system_error>
#include <unistd.h>
#include <utility>

#ifdef __APPLE__
#include <sys/fcntl.h>
#else
#include <fcntl.h>
#endif

namespace ITCH {

void MappedFile::release() noexcept {
    if (data_ != nullptr && size_ > 0) {
        munmap(data_, size_);
    }

    data_ = nullptr;
    size_ = 0;
}

MappedFile::MappedFile(const std::string& path) {
    const int fd = open(path.c_str(), O_RDONLY);

    if (fd == -1) {
        throw std::system_error(errno, std::generic_category(),
                                "open failed: " + path);
    }

    struct stat statbuf{};

    if (fstat(fd, &statbuf) == -1) {
        const int err = errno;
        close(fd);

        throw std::system_error(err, std::generic_category(), "fstat failed");
    }

    size_ = static_cast<std::size_t>(statbuf.st_size);

    if (size_ == 0) {
        data_ = nullptr;
        close(fd);
        return;
    }

    data_ = mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd, 0);

    if (data_ == MAP_FAILED) {
        const int err = errno;
        close(fd);

        throw std::system_error(err, std::generic_category(), "mmap failed");
    }

    auto advise_res = madvise(data_, size_, MADV_SEQUENTIAL);

    if (advise_res != 0) {
        const int err = errno;
        close(fd);

        throw std::system_error(err, std::generic_category(), "madvise failed");
    }

    close(fd);
}

MappedFile::MappedFile(MappedFile&& other) noexcept
    : data_(std::exchange(other.data_, nullptr)),
      size_(std::exchange(other.size_, 0)) {}

MappedFile& MappedFile::operator=(MappedFile&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    release();

    data_ = std::exchange(other.data_, nullptr);
    size_ = std::exchange(other.size_, 0);

    return *this;
}

MappedFile::~MappedFile() { release(); }
} // namespace ITCH
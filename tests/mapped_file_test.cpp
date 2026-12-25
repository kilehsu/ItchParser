#include <algorithm>
#include <array>
#include <cerrno>
#include <cstddef>
#include <filesystem>
#include <gtest/gtest.h>
#include <itch/mapped_file.hpp>
#include <span>
#include <stdexcept>
#include <stdlib.h>
#include <string>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace fs = std::filesystem;

class MappedFileTest : public testing::Test {
protected:
    void SetUp() override {
        const auto* info =
            ::testing::UnitTest::GetInstance()->current_test_info();
        auto test_name = std::string{info->name()};
        test_name.append("XXXXXX");

        path_ = (fs::temp_directory_path() / test_name).string();
        fd_ = mkstemp(path_.data());

        if (fd_ == -1) {
            throw std::system_error(errno, std::generic_category(),
                                    "open failed: " + path_);
        }
    }

    void TearDown() override {
        if (fd_ == -1) {
            return;
        }

        EXPECT_EQ(close(fd_), 0);

        std::error_code ec;
        fs::remove(path_, ec);
        EXPECT_FALSE(ec) << ec.message();
    }

    void write_data(std::span<const std::byte> contents) {
        const auto written = write(fd_, contents.data(), contents.size_bytes());

        if (written == -1) {
            throw std::system_error(errno, std::generic_category(),
                                    "write failed: " + path_);
        }

        if (!std::cmp_equal(written, contents.size_bytes())) {
            throw std::runtime_error("Incomplete write: " + path_);
        }
    }

    std::string path_;
    int fd_{-1};

    static constexpr std::array file_data{
        std::byte{0x76}, // 'v'
        std::byte{0x61}, // 'a'
        std::byte{0x6C}, // 'l'
        std::byte{0x69}, // 'i'
        std::byte{0x64}, // 'd'
        std::byte{0x20}, // ' '
        std::byte{0x66}, // 'f'
        std::byte{0x69}, // 'i'
        std::byte{0x6C}, // 'l'
        std::byte{0x65}  // 'e'
    };

}; // namespace std::filesystem

TEST_F(MappedFileTest, OpenValidFile) {

    write_data(file_data);

    const ITCH::MappedFile mapped_file{path_};

    EXPECT_TRUE(std::ranges::equal(mapped_file.data(), file_data));
}

TEST_F(MappedFileTest, OpenEmptyFile) {
    const ITCH::MappedFile mapped_file{path_};

    EXPECT_EQ(mapped_file.size(), 0);
    EXPECT_EQ(mapped_file.data().size(), 0);
}

TEST_F(MappedFileTest, OpenNonexistentFile) {
    fs::remove(path_);
    EXPECT_THROW(ITCH::MappedFile{path_}, std::system_error);
}

TEST_F(MappedFileTest, MoveConstructor) {

    write_data(file_data);

    ITCH::MappedFile mapped_file{path_};

    const auto prev_addr = mapped_file.data().data();

    ITCH::MappedFile mapped_file_new{std::move(mapped_file)};

    EXPECT_FALSE(std::ranges::equal(mapped_file.data(), file_data));
    EXPECT_TRUE(std::ranges::equal(mapped_file_new.data(), file_data));

    EXPECT_EQ(mapped_file.data().data(), nullptr);
    EXPECT_EQ(mapped_file_new.data().data(), prev_addr);

    EXPECT_EQ(mapped_file.size(), 0);
    EXPECT_EQ(mapped_file_new.size(), file_data.size());
}

TEST_F(MappedFileTest, MoveAssignment) {
    write_data(file_data);

    ITCH::MappedFile a{path_};
    ITCH::MappedFile b{path_};

    const auto a_prev_addr = a.data().data();
    const auto b_prev_addr = b.data().data();

    EXPECT_NE(a_prev_addr, b_prev_addr);

    b = std::move(a);

    EXPECT_EQ(b.data().data(), a_prev_addr);
    EXPECT_NE(b.data().data(), b_prev_addr);

    EXPECT_EQ(a.data().data(), nullptr);
    EXPECT_EQ(a.size(), 0);

    EXPECT_EQ(b.size(), file_data.size());
    EXPECT_TRUE(std::ranges::equal(b.data(), file_data));
}

TEST_F(MappedFileTest, SelfMoveAssignment) {
    write_data(file_data);

    ITCH::MappedFile a{path_};
    const auto prev_addr = a.data().data();
    const auto prev_size = a.size();

    a = std::move(a);

    EXPECT_EQ(a.data().data(), prev_addr);
    EXPECT_EQ(a.size(), prev_size);
    EXPECT_TRUE(std::ranges::equal(a.data(), file_data));
}
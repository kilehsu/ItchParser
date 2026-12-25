#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <itch/utils.hpp>

TEST(UtilTest, ReadBE16) {
    constexpr std::array bytes = {std::byte{0x12}, std::byte{0x34}};
    EXPECT_EQ(0x1234, ITCH::read_be<std::uint16_t>(bytes.data()));
}

TEST(UtilTest, ReadBE32) {
    constexpr std::array bytes = {std::byte{0x12}, std::byte{0x34},
                                  std::byte{0x56}, std::byte{0x78}};
    EXPECT_EQ(0x12345678, ITCH::read_be<std::uint32_t>(bytes.data()));
}

TEST(UtilTest, ReadBE64) {
    constexpr std::array bytes = {
        std::byte{0x12}, std::byte{0x34}, std::byte{0x56}, std::byte{0x78},
        std::byte{0x9A}, std::byte{0xBC}, std::byte{0xDE}, std::byte{0xF0}};
    EXPECT_EQ(0x123456789ABCDEF0, ITCH::read_be<std::uint64_t>(bytes.data()));
}

TEST(UtilTest, ReadBEUnaligned) {
    alignas(8) constexpr std::array bytes = {
        std::byte{0x12}, std::byte{0x34}, std::byte{0x56},
        std::byte{0x78}, std::byte{0x9A}, std::byte{0xBC},
        std::byte{0xDE}, std::byte{0xF0}, std::byte{0xAB}};
    EXPECT_EQ(0x789A, ITCH::read_be<std::uint16_t>(bytes.data() + 3));
    EXPECT_EQ(0x56789ABC, ITCH::read_be<std::uint32_t>(bytes.data() + 2));
    EXPECT_EQ(0x3456789ABCDEF0AB, ITCH::read_be<std::uint64_t>(bytes.data() + 1));
}

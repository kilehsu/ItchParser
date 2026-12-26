

#ifndef ITCHPARSER_UTILS_HPP
#define ITCHPARSER_UTILS_HPP

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstring>

namespace itch {

template <typename Integer>
    requires std::unsigned_integral<Integer>
Integer read_be(const std::byte* buf) {
    Integer val;
    std::memcpy(&val, buf, sizeof(Integer));

    if constexpr (std::endian::native == std::endian::little) {
        return std::byteswap(val);
    }

    return val;
}

template <std::size_t N>
std::array<char, N> to_char_array(const std::byte* buf) {
    std::array<char, N> out;
    std::memcpy(out.data(), buf, N);
    return out;
}
} // namespace ITCH

#endif // ITCHPARSER_UTILS_HPP

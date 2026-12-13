

#ifndef ITCHPARSER_UTILS_HPP
#define ITCHPARSER_UTILS_HPP

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <string>

namespace ITCH {

constexpr int TS_SHIFT_BITS{16};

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

inline uint64_t read_ts(const std::byte* buf) {
    uint64_t ts = read_be<uint64_t>(buf);
    ts >>= TS_SHIFT_BITS;
    return ts;
}

inline uint64_t read_ts_6b(const std::byte* buf) {
    uint64_t ts = 0;
    std::memcpy(reinterpret_cast<std::byte*>(&ts) + 2, buf,
                sizeof(uint64_t) - 2);

    if constexpr (std::endian::native == std::endian::little) {
        return std::byteswap(ts);
    }

    return ts;
}

template <size_t N>
std::array<char, N> to_char_array(const std::byte* buf) {
    std::array<char, N> out;
    std::memcpy(out.data(), buf, N);
    return out;
}
} // namespace ITCH

#endif // ITCHPARSER_UTILS_HPP

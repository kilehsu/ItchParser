#ifndef ITCHPARSER_ORDER_HPP
#define ITCHPARSER_ORDER_HPP
#include <cstdint>
namespace lob {
struct Order {
    std::uint64_t id{};
    std::uint32_t remaining_qty{};
};
} // namespace LOB
#endif // ITCHPARSER_ORDER_HPP

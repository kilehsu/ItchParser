#include "itch/mapped_file.hpp"

#include <cstddef>
#include <iostream>
#include <itch/messages.hpp>
#include <itch/parser.hpp>
int main() {

    constexpr std::byte raw_message[] = {
        std::byte{0x41},

        std::byte{0x00}, std::byte{0x01},

        std::byte{0x00}, std::byte{0x2A},

        std::byte{0x1F}, std::byte{0x1A}, std::byte{0xCE}, std::byte{0xD9},
        std::byte{0xF0}, std::byte{0x00},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
        std::byte{0x07}, std::byte{0x5B}, std::byte{0xCD}, std::byte{0x15},

        std::byte{0x42},

        std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x64},

        std::byte{0x41}, std::byte{0x41}, std::byte{0x50}, std::byte{0x4C},
        std::byte{0x20}, std::byte{0x20}, std::byte{0x20}, std::byte{0x20},

        std::byte{0x00}, std::byte{0x16}, std::byte{0xED}, std::byte{0x24}};

    static_assert(sizeof(raw_message) == 36);

    const auto add_order_message = ITCH::Parser::parse_add_order(raw_message);

    std::cout << add_order_message << std::endl;

    ITCH::MappedFile file{TEST_DATA_DIR};

    std::cout << "contents: "
              << std::string_view{reinterpret_cast<const char*>(
                                      file.data().data()),
                                  file.size()}
              << std::endl;

    return 0;
}
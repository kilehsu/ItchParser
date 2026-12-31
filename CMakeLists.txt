cmake_minimum_required(VERSION 4.4)
project(ItchParser)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ItchParser src/main.cpp)
add_library(itch)
add_library(orderbook)
add_library(replay)

include(FetchContent)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

FetchContent_Declare(googlebenchmark GIT_REPOSITORY https://github.com/google/benchmark.git GIT_TAG v1.8.3)
FetchContent_MakeAvailable(googlebenchmark)

target_sources(itch
        PRIVATE
        src/parser.cpp
        src/mapped_file.cpp
        src/message_reader.cpp
        PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES include/itch/messages.hpp
        include/itch/utils.hpp
        include/itch/parser.hpp
        include/itch/mapped_file.hpp
        include/itch/message_reader.hpp
        include/itch/message_traits.hpp
        include/itch/dispatcher.hpp
        include/itch/handlers.hpp
)

target_sources(orderbook
        PRIVATE
        src/order_book.cpp
        PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES include/orderbook/order.hpp
        include/orderbook/price_level.hpp
        include/orderbook/order_book.hpp
)

target_sources(replay
        PRIVATE
        src/order_book_handler.cpp
        PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES include/replay/order_book_handler.hpp
)

target_link_libraries(replay PUBLIC itch orderbook)

target_link_libraries(ItchParser PRIVATE itch replay)

target_compile_definitions(ItchParser PRIVATE TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

add_executable(run_bench src/benchmark/bench.cpp)
target_link_libraries(run_bench PRIVATE itch benchmark::benchmark_main)

add_executable(historical_order_book_bench src/benchmark/historical_order_book_bench.cpp src/benchmark/event.hpp src/benchmark/event_collector.hpp)
target_link_libraries(historical_order_book_bench PRIVATE itch orderbook replay benchmark::benchmark_main)
target_compile_definitions(historical_order_book_bench PRIVATE TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

add_executable(order_book_microbench src/benchmark/order_book_microbench.cpp)
target_link_libraries(order_book_microbench PRIVATE orderbook benchmark::benchmark_main)

enable_testing()

add_executable(util_test tests/util_test.cpp)

target_link_libraries(util_test PRIVATE itch GTest::gtest_main)

add_executable(parser_test tests/parser_test.cpp)

target_link_libraries(parser_test PRIVATE itch GTest::gtest_main)

add_executable(dispatcher_test tests/dispatcher_test.cpp)
target_link_libraries(dispatcher_test PRIVATE itch GTest::gtest_main)

add_executable(mapped_file_test tests/mapped_file_test.cpp)
target_link_libraries(mapped_file_test PRIVATE itch GTest::gtest_main)

add_executable(order_book_test tests/order_book_test.cpp)
target_link_libraries(order_book_test PRIVATE orderbook GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(util_test)
gtest_discover_tests(parser_test)
gtest_discover_tests(dispatcher_test)
gtest_discover_tests(mapped_file_test)
gtest_discover_tests(order_book_test)


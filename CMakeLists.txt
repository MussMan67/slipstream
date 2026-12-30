cmake_minimum_required(VERSION 4.2)
project(slipstream)

add_compile_options(-Wall -Wextra -Wpedantic)
set(CMAKE_CXX_STANDARD 23)


option(BUILD_TESTS "Build all Tests" ON)

if (BUILD_TESTS)
    # GTest setup
    include(FetchContent)
    FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )
    FetchContent_MakeAvailable(googletest)
    enable_testing()

    # Test Suites setup
    add_executable(RingBufferTest tests/RingBufferTest.cpp)
    target_link_libraries(RingBufferTest
            GTest::gtest_main)

    add_executable(CodecTest tests/CodecTest.cpp)
    target_link_libraries(CodecTest
            GTest::gtest_main)

    add_executable(CSVReplayerTest tests/CSVReplayerTest.cpp)
    target_link_libraries(CSVReplayerTest
            GTest::gtest_main)

    add_executable(MarketDataClientTest tests/MarketDataClientTest.cpp)
    target_link_libraries(MarketDataClientTest
            GTest::gtest_main)

    add_executable(OrderEntryClientTest tests/OrderEntryClientTest.cpp)
    target_link_libraries(OrderEntryClientTest
            GTest::gtest_main)

    include(GoogleTest)

    # Test Discovery
    gtest_discover_tests(RingBufferTest)
    gtest_discover_tests(CodecTest)
    gtest_discover_tests(CSVReplayerTest)
    gtest_discover_tests(MarketDataClientTest)
    gtest_discover_tests(OrderEntryClientTest)
endif ()

include_directories(includes data src)
add_executable(MarketDataClient src/MarketDataClient.cpp)
add_executable(Slipstream main.cpp)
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
    add_executable(RingBufferTest)
    target_sources(RingBufferTest
            PUBLIC
            tests/RingBufferTest.cpp
            includes/Messages.h
            includes/RingBuffer.h
    )
    target_link_libraries(RingBufferTest
            GTest::gtest_main)

    add_executable(CodecTest)
    target_sources(CodecTest
            PUBLIC
            tests/CodecTest.cpp
            includes/Messages.h
            includes/RingBuffer.h
            includes/Codec.h
    )
    target_link_libraries(CodecTest
            GTest::gtest_main)

    include(GoogleTest)
    
    # Test Discovery
    gtest_discover_tests(RingBufferTest)
    gtest_discover_tests(CodecTest)
endif()
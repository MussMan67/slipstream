//
// Created by Mohnish Nanthakumar on 12/18/2026.
//
#include <gtest/gtest.h>

#include "../includes/RingBuffer.h"
#include <span>
#include <cstddef>

bool buf_cmp(std::span<const std::byte> buf1, std::span<const std::byte> buf2, const size_t num_cmps) {
    for (size_t i{}; i < num_cmps; ++i) {
        if (buf1[i] != buf2[i])
            return false;
    }
    return true;
}

TEST(RingBufferTests, AppendNormal) {
    // Arrange
    RingBuffer<6> rb;
    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr})};

    // Act
    const size_t num_written{rb.append(input_buf, 5)};

    // Assert
    EXPECT_EQ(5, num_written);
    EXPECT_EQ(6, rb.capacity());
    EXPECT_EQ(5, rb.size());
    EXPECT_FALSE(rb.isEmpty());
    EXPECT_FALSE(rb.isFull());
}

TEST(RingBufferTests, AppendFull) {
    // Arrange
    RingBuffer<5> rb;
    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr})};

    // Act
    const size_t num_written{rb.append(input_buf, 5)};

    // Assert
    EXPECT_EQ(5, num_written);
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(5, rb.size());
    EXPECT_FALSE(rb.isEmpty());
    EXPECT_TRUE(rb.isFull());
}

TEST(RingBufferTests, AppendEmpty) {
    // Arrange
    RingBuffer<5> rb;
    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr})};

    // Act
    const size_t num_written{rb.append(input_buf, 0)};

    // Assert
    EXPECT_EQ(0, num_written);
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(0, rb.size());
    EXPECT_TRUE(rb.isEmpty());
    EXPECT_FALSE(rb.isFull());
}

TEST(RingBufferTests, AppendOverflow) {
    // Arrange
    RingBuffer<4> rb;
    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr})};

    // Act
    const size_t num_written{rb.append(input_buf, 5)};

    // Assert
    EXPECT_EQ(4, num_written);
    EXPECT_EQ(4, rb.capacity());
    EXPECT_EQ(4, rb.size());
    EXPECT_FALSE(rb.isEmpty());
    EXPECT_TRUE(rb.isFull());
}

TEST(RingBufferTests, RemoveNormal) {
    // Arrange
    RingBuffer<5> rb;
    constexpr char expected_arr[]{'H', 'e', 'l'};
    const auto expected_buf{std::as_bytes(std::span{expected_arr})};

    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr})};
    char output_arr[5]{};
    const auto output_buf{std::as_writable_bytes(std::span{output_arr})};
    ASSERT_EQ(5, rb.append(input_buf, sizeof(input_buf)));

    // Act
    const size_t num_read{rb.remove(output_buf, 3)};

    // Assert
    EXPECT_EQ(3, num_read);
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(2, rb.size());
    EXPECT_FALSE(rb.isEmpty());
    EXPECT_FALSE(rb.isFull());
    EXPECT_TRUE(buf_cmp(expected_buf, output_buf, sizeof(expected_arr)));
}

TEST(RingBufferTests, RemoveFull) {
    // Arrange
    RingBuffer<5> rb;

    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr})};
    char output_arr[5]{};
    const auto output_buf{std::as_writable_bytes(std::span{output_arr})};
    ASSERT_EQ(5, rb.append(input_buf, sizeof(input_buf)));

    // Act
    const size_t num_read{rb.remove(output_buf, 5)};

    // Assert
    EXPECT_EQ(5, num_read);
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(0, rb.size());
    EXPECT_TRUE(rb.isEmpty());
    EXPECT_FALSE(rb.isFull());
    EXPECT_TRUE(buf_cmp(output_buf, input_buf, sizeof(input_arr)));
}

TEST(RingBufferTests, RemoveNone) {
    // Arrange
    RingBuffer<5> rb;
    constexpr char expected_arr[5]{};
    const auto expected_buf{std::as_bytes(std::span{expected_arr})};

    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr, sizeof(input_arr)})};
    char output_arr[5]{};
    const auto output_buf{std::as_writable_bytes(std::span{output_arr})};
    ASSERT_EQ(5, rb.append(input_buf, sizeof(input_buf)));

    // Act
    const size_t num_read{rb.remove(output_buf, 0)};

    // Assert
    EXPECT_EQ(0, num_read);
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(5, rb.size());
    EXPECT_FALSE(rb.isEmpty());
    EXPECT_TRUE(rb.isFull());
    EXPECT_TRUE(buf_cmp(expected_buf, output_buf, sizeof(expected_arr)));
}

TEST(RingBufferTests, RemoveUnderflow) {
    // Arrange
    RingBuffer<5> rb;
    constexpr char expected_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto expected_buf{std::as_bytes(std::span{expected_arr})};

    constexpr char input_arr[]{'H', 'e', 'l', 'l', 'o'};
    const auto input_buf{std::as_bytes(std::span{input_arr, sizeof(input_arr)})};
    char output_arr[6]{};
    const auto output_buf{std::as_writable_bytes(std::span{output_arr})};
    ASSERT_EQ(5, rb.append(input_buf, sizeof(input_buf)));

    // Act
    const size_t num_read{rb.remove(output_buf, 6)};

    // Assert
    EXPECT_EQ(5, num_read);
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(0, rb.size());
    EXPECT_TRUE(rb.isEmpty());
    EXPECT_FALSE(rb.isFull());
    EXPECT_TRUE(buf_cmp(expected_buf, output_buf, sizeof(expected_arr)));
}

TEST(RingBufferTests, AppendRemoveWrapAroundSynthesis) {
    // Arrange
    RingBuffer<5> rb;
    constexpr char expected_arr[10]{'C', 'h', 'i', 'm', 'p', 'a'};
    const auto expected_buf{std::as_bytes(std::span{expected_arr})};

    constexpr char input_arr[]{'C', 'h', 'i', 'm', 'p', 'a', 'n', 'z', 'e', 'e'};
    const auto input_buf{std::as_bytes(std::span{input_arr, sizeof(input_arr)})};
    char output_arr[10]{};
    const auto output_buf{std::as_writable_bytes(std::span{output_arr})};

    // Act
    EXPECT_EQ(5, rb.append(input_buf, 5));
    EXPECT_EQ(5, rb.getContiguousSize());
    EXPECT_EQ(4, rb.remove(output_buf, 4));
    EXPECT_EQ(1, rb.getContiguousSize());
    EXPECT_EQ(3, rb.append(input_buf.subspan(5), 3));
    EXPECT_EQ(1, rb.getContiguousSize());
    EXPECT_EQ(2, rb.remove(output_buf.subspan(4), 2));
    EXPECT_EQ(2, rb.getContiguousSize());

    // Assert
    EXPECT_EQ(5, rb.capacity());
    EXPECT_EQ(2, rb.size());
    EXPECT_FALSE(rb.isEmpty());
    EXPECT_FALSE(rb.isFull());
    EXPECT_TRUE(buf_cmp(expected_buf, output_buf, sizeof(expected_arr)));
}
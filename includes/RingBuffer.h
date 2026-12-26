//
// Created by Mohnish Nanthakumar on 12/16/2026.
//


#ifndef SLIPSTREAM_RING_BUFFER_H
#define SLIPSTREAM_RING_BUFFER_H

#include <span>
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <print>

/**
 * Class to store byte-streams in a circular fashion
 * @tparam kBUFF_SIZE desired size of ring buffer
 */
template<size_t kBUFF_SIZE>
class RingBuffer {
    static_assert(kBUFF_SIZE > 0, "kBUFF_SIZE must be greater than 0");

public:
    RingBuffer() = default;

    ~RingBuffer() = default;

    RingBuffer(const RingBuffer &) = delete;

    RingBuffer &operator=(const RingBuffer &) = delete;

    RingBuffer(RingBuffer &&) = delete;

    RingBuffer &operator=(RingBuffer &&) = delete;

    [[nodiscard]] bool isFull() const noexcept { return rb_size == kBUFF_SIZE; }

    [[nodiscard]] bool isEmpty() const noexcept { return rb_size == 0; }

    [[nodiscard]] size_t size() const noexcept { return rb_size; }

    [[nodiscard]] static size_t capacity() noexcept { return kBUFF_SIZE; }

    [[nodiscard]] size_t available_space() const noexcept { return capacity() - size(); }

    /**
     * @brief append as many bytes as possible to the buffer
     *
     * @param input_data byte span to copy bytes from
     * @return number of bytes actually written to ring buffer
    **/
    size_t append(std::span<const std::byte> input_data) {
        if (isFull()) return 0;

        size_t buf_capacity{capacity()};
        size_t buf_size{size()};

        size_t curr_count{};

        for (size_t i{}; i < std::min(input_data.size(), buf_capacity - buf_size); ++i, ++head) {
            if (head - buffer == kBUFF_SIZE) head = buffer;
            *head = input_data[i];
            ++curr_count;
            ++rb_size;
        }
        return curr_count;
    }

    /**
     * @brief append a specific number of bytes to the buffer
     *
     * @param input_data byte span to copy bytes from
     * @param num_bytes number of bytes to copy
     * @return number of bytes actually copied
    **/
    size_t append(std::span<const std::byte> input_data, const size_t num_bytes) {
        if (isFull()) return 0;

        size_t buf_capacity{capacity()};
        size_t buf_size{size()};

        size_t curr_count{};

        for (size_t i{}; i < std::min(input_data.size(), buf_capacity - buf_size); ++i, ++head) {
            if (curr_count >= num_bytes) return curr_count;

            if (head - buffer == kBUFF_SIZE) head = buffer;
            *head = input_data[i];
            ++curr_count;
            ++rb_size;
        }
        return curr_count;
    }

    /**
     * @brief remove as many bytes as possible from the buffer and copy them to an output buffer
     *
     * @param output_data byte span to copy bytes to
     * @return number of bytes actually removed
    **/
    size_t remove(std::span<std::byte> output_data) {
        if (isEmpty()) return 0;

        size_t buf_size{size()};
        size_t output_size{output_data.size()};

        size_t curr_count{};
        for (size_t i{}; i < std::min(output_size, buf_size); ++i, ++tail) {
            if (tail - buffer == kBUFF_SIZE) tail = buffer;
            output_data[i] = *tail;
            *tail = {};
            ++curr_count;
            --rb_size;
        }
        return curr_count;
    }

    /**
     * @brief remove a specific number of bytes from the buffer and copy them to an output buffer
     *
     * @param output_data byte span to copy bytes to
     * @param num_bytes number of bytes to remove
     * @return num of bytes actually removed
    **/
    size_t remove(std::span<std::byte> output_data, const size_t num_bytes) {
        if (isEmpty()) return 0;

        size_t buf_size{size()};
        size_t output_size{output_data.size()};

        size_t curr_count{};
        for (size_t i{}; i < std::min(output_size, buf_size); ++i, ++tail) {
            if (curr_count >= num_bytes) return curr_count;

            if (tail - buffer == kBUFF_SIZE) tail = buffer;
            output_data[i] = *tail;
            *tail = {};
            ++curr_count;
            --rb_size;
        }
        return curr_count;
    }

    /**
     * Retrieve a copy of the element stored at an index
     * @param index random access index
     * @return value stored in buffer at index
    **/
    std::optional<std::byte> get(size_t index) const noexcept {
        if (index >= size()) return std::nullopt;

        size_t offset{static_cast<size_t>(tail - buffer)};
        return buffer[(index + offset) % kBUFF_SIZE];
    }

    /**
     * Display contents of buffer byte-by-byte
    **/
    void print_bytes() const {
        for (auto byte: buffer) std::print("{} ", static_cast<int>(byte));
        std::cout << std::endl;
    }

private:
    std::byte buffer[kBUFF_SIZE]{};
    size_t rb_size{};

    // internal buffer pointers
    std::byte *head{buffer};
    std::byte *tail{head};
};

#endif //SLIPSTREAM_RING_BUFFER_H

//
// Created by Mohnish Nanthakumar on 12/20/2026.
//
#include <gtest/gtest.h>

#include "../includes/RingBuffer.h"
#include "../includes/Codec.h"
#include "../includes/Messages.h"
#include <utility>
#include <algorithm>

/**
 * Helper function to check for equality between byte-spans
**/
bool span_cmp(const std::span<const std::byte> span1, const std::span<const std::byte> span2) {
    if (span1.size() != span2.size()) return false;

    for (size_t i{}; i < span1.size(); ++i) {
        if (span1[i] != span2[i]) {
            return false;
        }
    }
    return true;
}

/**
 * Helper function to check for equality between byte-spans
**/
bool span_cmp(const std::span<const std::byte> span1, const std::span<const std::byte> span2, size_t num_cmps) {
    if (std::min(span1.size(), span2.size()) < num_cmps) return false;

    for (size_t i{}; i < num_cmps; ++i) {
        if (span1[i] != span2[i]) {
            return false;
        }
    }
    return true;
}

/**
 * Helper function to check for equality between Messages, with length specified
**/
bool msg_cmp(const Message &msg1, const Message &msg2, const size_t msg_len) {
    if (msg_len > sizeof(Message)) return false;

    const auto span1{std::as_bytes(std::span{&msg1, 1})};
    const auto span2{std::as_bytes(std::span{&msg2, 1})};
    for (size_t i{}; i < msg_len; ++i)
        if (span1[i] != span2[i])
            return false;
    return true;
}

template<typename T>
void ExpectEndcodeNormal(const T &kMsg, const uint8_t msg_type) {
    // Arrange
    const Message msg{kMsg};

    RingBuffer<512> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    const Messages::FrameHeader expected_frame_header{sizeof(T), msg_type, 1};
    const auto expected_frame_header_span{std::as_bytes(std::span{&expected_frame_header, 1})};
    const auto expected_msg_span{std::as_bytes(std::span{&kMsg, 1})};

    // Act
    const size_t num_written{Codec::encode<512>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, sizeof(Messages::FrameHeader) + sizeof(T));
    EXPECT_FALSE(tx_rb.isEmpty());

    // Assert: Frame Header output matches
    Messages::FrameHeader output_frame_header{};
    auto output_frame_header_span{std::as_writable_bytes(std::span{&output_frame_header, 1})};
    const auto frame_header_bytes_removed{tx_rb.remove(output_frame_header_span, sizeof(Messages::FrameHeader))};
    EXPECT_EQ(frame_header_bytes_removed, sizeof(Messages::FrameHeader));
    EXPECT_TRUE(span_cmp(output_frame_header_span, expected_frame_header_span));

    // Assert: Message output matches
    T output_msg{};
    auto output_msg_span{std::as_writable_bytes(std::span{&output_msg, 1})};
    EXPECT_EQ(tx_rb.remove(output_msg_span), sizeof(T));
    EXPECT_TRUE(span_cmp(output_msg_span, expected_msg_span));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodeQuoteNormal) {
    constexpr Messages::Quote kQuote{"SYNTH4", 300'000, 0, 0, 100, 6345};
    ExpectEndcodeNormal(kQuote, 1);
}

TEST(CodecTests, EncodeTradeNormal) {
    constexpr Messages::Trade kTrade{"SYNTH4", 250'000, 300, 15644, 'B', 4};
    ExpectEndcodeNormal(kTrade, 2);
}

TEST(CodecTests, EncodeHeartbeatNormal) {
    constexpr Messages::Heartbeat kHeartbeat{150'000};
    ExpectEndcodeNormal(kHeartbeat, 3);
}

TEST(CodecTests, EncodeSessionControlNormal) {
    constexpr Messages::SessionControl kSessionControl{100'000, 1};
    ExpectEndcodeNormal(kSessionControl, 4);
}

TEST(CodecTests, EncodeNewOrderNormal) {
    constexpr Messages::NewOrder kNewOrder{10, "SYNTH5", 'A', 650'000, 534, 'B', 45, 5609000};
    ExpectEndcodeNormal(kNewOrder, 10);
}

TEST(CodecTests, EncodePartialWriteFrameHeaderSmallBuffer) {
    // Arrange
    constexpr Messages::SessionControl kSessionControl{100'000, 1};
    constexpr Message msg{kSessionControl};

    RingBuffer<2> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr Messages::FrameHeader full_frame_header{sizeof(Messages::SessionControl), 4, 1};
    const auto expected_span{std::as_bytes(std::span{&full_frame_header, 1}).subspan(0, 2)};

    // Act: attempt to encode a full Message when buffer has insufficient space
    const size_t num_written{Codec::encode<2>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, tx_rb.capacity());
    EXPECT_FALSE(tx_rb.isEmpty());
    EXPECT_TRUE(tx_rb.isFull());

    // Assert: ring buffer contents matches
    std::byte output_data[2]{};
    const auto output_span{std::span{output_data, sizeof(output_data)}};
    const auto bytes_removed{tx_rb.remove(output_span, tx_rb.capacity())};
    EXPECT_EQ(bytes_removed, tx_rb.capacity());
    EXPECT_TRUE(span_cmp(output_span, expected_span, tx_rb.capacity()));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodePartialWriteFrameHeaderPartiallyFullBuffer) {
    // Arrange
    constexpr Messages::SessionControl kSessionControl{100'000, 1};
    constexpr Message msg{kSessionControl};

    RingBuffer<24> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr std::byte dummy_data[22]{};
    const auto dummy_span{std::as_bytes(std::span{&dummy_data, 1})};

    const auto expected_dummy_span{dummy_span};

    constexpr auto expected_frame_data{static_cast<uint16_t>(sizeof(Messages::SessionControl))};
    const auto expected_frame_span{std::as_bytes(std::span{&expected_frame_data, 1})};

    tx_rb.append(dummy_span);

    // Act: attempt to encode a full Message when buffer has insufficient space
    const size_t num_written{Codec::encode<24>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, 2);
    EXPECT_FALSE(tx_rb.isEmpty());
    EXPECT_TRUE(tx_rb.isFull());

    // Assert: ring buffer contents matches
    std::byte output_dummy_data[22]{};
    const auto output_dummy_span{std::span{output_dummy_data, sizeof(output_dummy_data)}};
    const auto bytes_removed1{tx_rb.remove(output_dummy_span)};
    EXPECT_EQ(bytes_removed1, 22);
    EXPECT_TRUE(span_cmp(output_dummy_span, expected_dummy_span, output_dummy_span.size()));

    std::byte output_frame_data[2]{};
    const auto output_frame_span{std::span{output_frame_data, sizeof(output_frame_data)}};
    const auto bytes_removed2{tx_rb.remove(output_frame_span)};
    EXPECT_EQ(bytes_removed2, 2);
    EXPECT_TRUE(span_cmp(output_frame_span, expected_frame_span, output_frame_span.size()));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodePartialWriteFrameHeaderFullBuffer) {
    // Arrange
    constexpr Messages::SessionControl kSessionControl{100'000, 1};
    constexpr Message msg{kSessionControl};

    RingBuffer<24> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr std::byte dummy_data[24]{};
    const auto dummy_span{std::as_bytes(std::span{&dummy_data, 1})};

    const auto expected_span{dummy_span};

    tx_rb.append(dummy_span);

    // Act: attempt to encode a full Message when buffer has insufficient space
    const size_t num_written{Codec::encode<24>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, 0);
    EXPECT_FALSE(tx_rb.isEmpty());
    EXPECT_TRUE(tx_rb.isFull());

    // Assert: ring buffer contents matches
    std::byte output_data[24]{};
    const auto output_span{std::span{output_data, sizeof(output_data)}};
    const auto bytes_removed{tx_rb.remove(output_span)};
    EXPECT_EQ(bytes_removed, 24);
    EXPECT_TRUE(span_cmp(output_span, expected_span, output_span.size()));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodePartialWriteFrameHeaderMultipleAttempts) {
    // Arrange
    RingBuffer<24> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr std::byte dummy_data[22]{};
    const auto dummy_span{std::as_bytes(std::span{&dummy_data, 1})};
    const auto expected_dummy_span{dummy_span};

    constexpr Messages::FrameHeader kFrameHeader{sizeof(Messages::SessionControl), 4, 1};
    const auto expected_frame_header_span{std::as_bytes(std::span{&kFrameHeader, 1})};

    constexpr Messages::SessionControl kSessionControl{100'000, 1};
    constexpr Message msg{kSessionControl};
    const auto expected_frame_body_span{std::as_bytes(std::span{&kSessionControl, 1})};

    std::byte output_data[sizeof(dummy_data) + sizeof(Messages::FrameHeader) + sizeof(Messages::SessionControl)]{};
    auto output_span{std::as_writable_bytes(std::span{output_data})};

    tx_rb.append(dummy_span);

    // Act
    size_t num_written1{Codec::encode<24>(msg, tx_rb, 0)};
    size_t num_removed1{tx_rb.remove(output_span)};
    size_t num_written2{Codec::encode<24>(msg, tx_rb, num_written1)};
    size_t num_removed2{tx_rb.remove(output_span.subspan(num_removed1))};
    size_t num_written3{Codec::encode<24>(msg, tx_rb, num_written2)};
    size_t num_removed3{tx_rb.remove(output_span.subspan(num_removed1 + num_removed2))};

    // Assert: return values
    EXPECT_EQ(num_written1, 2);
    EXPECT_EQ(num_removed1, 24);
    EXPECT_EQ(num_written2, 4 + 9);
    EXPECT_EQ(num_removed2, 11);
    EXPECT_EQ(num_written3, 4 + 9);
    EXPECT_EQ(num_removed3, 0);

    EXPECT_TRUE(tx_rb.isEmpty());
    EXPECT_FALSE(tx_rb.isFull());

    // Assert: ring buffer state
    EXPECT_TRUE(span_cmp(output_span.subspan(0, sizeof(dummy_data)), expected_dummy_span));
    EXPECT_TRUE(
        span_cmp(output_span.subspan(sizeof(dummy_data), sizeof(Messages::FrameHeader)), expected_frame_header_span));
    EXPECT_TRUE(
        span_cmp(output_span.subspan(sizeof(dummy_data) + sizeof(Messages::FrameHeader), sizeof(Messages::SessionControl
        )), expected_frame_body_span, sizeof(Messages::SessionControl)));
}

TEST(CodecTests, EncodePartialWriteFrameBodySmallBuffer) {
    // Arrange
    constexpr Messages::Quote kQuote{"SYNTH4", 300'000, 0, 0, 100, 6345};
    constexpr Message msg{kQuote};

    RingBuffer<6> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr Messages::FrameHeader full_frame_header{sizeof(Messages::Quote), 1, 1};
    const auto expected_frame_header_span{std::as_bytes(std::span{&full_frame_header, 1})};
    const auto expected_frame_body_span{std::as_bytes(std::span{&kQuote, 1})};

    // Act: attempt to encode a full Message when buffer has insufficient space
    const size_t num_written{Codec::encode<6>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, tx_rb.capacity());
    EXPECT_FALSE(tx_rb.isEmpty());
    EXPECT_TRUE(tx_rb.isFull());

    // Assert: ring buffer contents matches
    std::byte output_data[6]{};
    const auto output_span{std::span{output_data, sizeof(output_data)}};
    const auto bytes_removed{tx_rb.remove(output_span, tx_rb.capacity())};
    EXPECT_EQ(bytes_removed, tx_rb.capacity());
    EXPECT_TRUE(
        span_cmp(output_span.subspan(0, sizeof(Messages::FrameHeader)), expected_frame_header_span, sizeof(Messages::
            FrameHeader)));
    EXPECT_TRUE(span_cmp(output_span.subspan(sizeof(Messages::FrameHeader)), expected_frame_body_span, 2));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodePartialWriteFrameBodyPartiallyFullBuffer) {
    // Arrange
    constexpr Messages::Quote kQuote{"SYNTH4", 300'000, 0, 0, 100, 6345};
    constexpr Message msg{kQuote};

    RingBuffer<24> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr std::byte dummy_data[18]{};
    const auto dummy_span{std::as_bytes(std::span{&dummy_data, 1})};

    const auto expected_dummy_span{dummy_span};

    tx_rb.append(dummy_span);

    constexpr Messages::FrameHeader full_frame_header{sizeof(Messages::Quote), 1, 1};
    const auto expected_frame_header_span{std::as_bytes(std::span{&full_frame_header, 1})};
    const auto expected_frame_body_span{std::as_bytes(std::span{&kQuote, 1})};

    // Act: attempt to encode a full Message when buffer has insufficient space
    const size_t num_written{Codec::encode<24>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, tx_rb.capacity() - sizeof(dummy_data));
    EXPECT_FALSE(tx_rb.isEmpty());
    EXPECT_TRUE(tx_rb.isFull());

    // Assert: ring buffer contents matches
    std::byte output_data[24]{};
    const auto output_span{std::span{output_data, sizeof(output_data)}};
    const auto bytes_removed{tx_rb.remove(output_span)};
    EXPECT_EQ(bytes_removed, tx_rb.capacity());
    EXPECT_TRUE(span_cmp(output_span.subspan(0, sizeof(dummy_data)), expected_dummy_span, sizeof(dummy_data)));
    EXPECT_TRUE(
        span_cmp(output_span.subspan(sizeof(dummy_data), sizeof(Messages::FrameHeader)), expected_frame_header_span,
            sizeof(Messages::FrameHeader)));
    EXPECT_TRUE(
        span_cmp(output_span.subspan(sizeof(dummy_data) + sizeof(Messages::FrameHeader)), expected_frame_body_span, 2));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodePartialWriteFrameBodyFullBuffer) {
    // Arrange
    constexpr Messages::Quote kQuote{"SYNTH4", 300'000, 0, 0, 100, 6345};
    constexpr Message msg{kQuote};

    RingBuffer<24> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr std::byte dummy_data[24]{};
    const auto dummy_span{std::as_bytes(std::span{&dummy_data, 1})};

    const auto expected_span{dummy_span};

    tx_rb.append(dummy_span);

    // Act: attempt to encode a full Message when buffer has insufficient space
    const size_t num_written{Codec::encode<24>(msg, tx_rb)};

    // Assert: return value and ring buffer state
    EXPECT_EQ(num_written, 0);
    EXPECT_FALSE(tx_rb.isEmpty());
    EXPECT_TRUE(tx_rb.isFull());

    // Assert: ring buffer contents matches
    std::byte output_data[24]{};
    const auto output_span{std::as_writable_bytes(std::span{output_data})};
    const auto bytes_removed{tx_rb.remove(output_span)};
    EXPECT_EQ(bytes_removed, tx_rb.capacity());
    EXPECT_TRUE(span_cmp(output_span, expected_span));

    EXPECT_TRUE(tx_rb.isEmpty());
}

TEST(CodecTests, EncodePartialWriteFrameBodyMultipleAttempts) {
    // Arrange
    RingBuffer<24> tx_rb{};
    ASSERT_TRUE(tx_rb.isEmpty());

    constexpr std::byte dummy_data[18]{};
    const auto dummy_span{std::as_bytes(std::span{dummy_data})};
    const auto expected_dummy_span{dummy_span};

    constexpr Messages::FrameHeader kFrameHeader{sizeof(Messages::SessionControl), 4, 1};
    const auto expected_frame_header_span{std::as_bytes(std::span{&kFrameHeader, 1})};

    constexpr Messages::SessionControl kSessionControl{100'000, 1};
    constexpr Message msg{kSessionControl};
    const auto expected_frame_body_span{std::as_bytes(std::span{&kSessionControl, 1})};

    std::byte output_data[sizeof(dummy_data) + sizeof(Messages::FrameHeader) + sizeof(Messages::SessionControl)]{};
    auto output_span{std::as_writable_bytes(std::span{output_data})};

    tx_rb.append(dummy_span);

    // Act
    size_t num_written1{Codec::encode<24>(msg, tx_rb, 0)};
    size_t num_removed1{tx_rb.remove(output_span)};
    size_t num_written2{Codec::encode<24>(msg, tx_rb, num_written1)};
    size_t num_removed2{tx_rb.remove(output_span.subspan(num_removed1))};
    size_t num_written3{Codec::encode<24>(msg, tx_rb, num_written2)};
    size_t num_removed3{tx_rb.remove(output_span.subspan(num_removed1 + num_removed2))};

    // Assert: return values
    EXPECT_EQ(num_written1, 4 + 2);
    EXPECT_EQ(num_removed1, 24);
    EXPECT_EQ(num_written2, 4 + 9);
    EXPECT_EQ(num_removed2, 7);
    EXPECT_EQ(num_written3, 4 + 9);
    EXPECT_EQ(num_removed3, 0);

    EXPECT_TRUE(tx_rb.isEmpty());
    EXPECT_FALSE(tx_rb.isFull());

    // Assert: ring buffer state
    EXPECT_TRUE(span_cmp(output_span.subspan(0, sizeof(dummy_data)), expected_dummy_span));
    EXPECT_TRUE(
        span_cmp(output_span.subspan(sizeof(dummy_data), sizeof(Messages::FrameHeader)), expected_frame_header_span));
    EXPECT_TRUE(
        span_cmp(output_span.subspan(sizeof(dummy_data) + sizeof(Messages::FrameHeader), sizeof(Messages::SessionControl
        )), expected_frame_body_span, sizeof(Messages::SessionControl)));
}

template <typename T>
void ExpectDecodeNormal(const T& kMsg, const uint8_t msg_type) {
    // Arrange
    RingBuffer<512> rx_rb{};
    const Messages::FrameHeader frame_header{
        sizeof(T), msg_type, 1
    };
    const Message expected_msg{kMsg};

    rx_rb.append(std::as_bytes(std::span{&frame_header, 1}));
    rx_rb.append(std::as_bytes(std::span{&kMsg, 1}));
    ASSERT_FALSE(rx_rb.isEmpty());

    // Act
    const std::optional<std::pair<Message, size_t> > output_msg{Codec::decode<512>(rx_rb)};

    // Assert
    EXPECT_TRUE(rx_rb.isEmpty());
    ASSERT_TRUE(output_msg.has_value());
    EXPECT_TRUE(msg_cmp((output_msg.value().first), expected_msg, output_msg.value().second));
}

TEST(CodecTests, DecodeQuoteNormal) {
    constexpr Messages::Quote kQuote{"SYNTH4", 300'000, 0, 0, 100, 6345};
    ExpectDecodeNormal(kQuote, 1);
}

TEST(CodecTests, DecodeTradeNormal) {
    constexpr Messages::Trade kTrade{"SYNTH4", 350'000, 90, 460, 'S', 14};
    ExpectDecodeNormal(kTrade, 2);
}

TEST(CodecTests, DecodeHeartbeatNormal) {
    constexpr Messages::Heartbeat kHeartbeat{600'000};
    ExpectDecodeNormal(kHeartbeat, 3);
}

TEST(CodecTests, DecodeSessionControlNormal) {
    constexpr Messages::SessionControl kSessionControl{600'000, 2};
    ExpectDecodeNormal(kSessionControl, 4);

}

TEST(CodecTests, DecodeNewOrderNormal) {
    constexpr Messages::NewOrder kNewOrder{10, "SYNTH5", 'A', 650'000, 534, 'B', 45, 5609000};
    ExpectDecodeNormal(kNewOrder, 10);

}

TEST(CodecTests, DecodeReadEmptyBuffer) {
    // Arrange
    RingBuffer<512> rx_rb{};
    ASSERT_TRUE(rx_rb.isEmpty());

    // Act
    const std::optional<std::pair<Message, size_t> > output_msg{Codec::decode<512>(rx_rb)};

    // Assert
    EXPECT_TRUE(rx_rb.isEmpty());
    ASSERT_FALSE(output_msg.has_value());
}

TEST(CodecTests, DecodePartialReadFrameHeader) {
    // Arrange
    RingBuffer<512> rx_rb{};
    const Messages::FrameHeader frame_header{
        sizeof(Messages::Trade), 2, 1
    };
    const auto partial_frame_header_span{std::as_bytes(std::span{&frame_header, 1}).subspan(0, 2)};

    rx_rb.append(partial_frame_header_span);
    ASSERT_FALSE(rx_rb.isEmpty());

    // Act
    const std::optional<std::pair<Message, size_t> > output_msg{Codec::decode<512>(rx_rb)};

    // Assert
    EXPECT_FALSE(rx_rb.isEmpty());
    ASSERT_FALSE(output_msg.has_value());

}

TEST(CodecTests, DecodePartialReadFrameBody) {
    // Arrange
    RingBuffer<512> rx_rb{};
    constexpr Messages::FrameHeader frame_header{
        sizeof(Messages::Trade), 2, 1
    };
    const auto frame_header_span{std::as_bytes(std::span{&frame_header, 1})};

    constexpr Messages::Trade kTrade{"SYNTH4", 350'000, 90, 460, 'S', 14};
    const auto partial_frame_body_span{std::as_bytes(std::span{&kTrade, 1}).subspan(0, 2)};

    rx_rb.append(frame_header_span);
    rx_rb.append(partial_frame_body_span);
    ASSERT_FALSE(rx_rb.isEmpty());

    // Act
    const std::optional<std::pair<Message, size_t> > output_msg{Codec::decode<512>(rx_rb)};

    // Assert
    EXPECT_FALSE(rx_rb.isEmpty());
    ASSERT_FALSE(output_msg.has_value());
}


TEST(CodecTests, DecodePartialReadMultipleAttempts) {
    // Arrange
    RingBuffer<512> rx_rb{};
    constexpr Messages::FrameHeader frame_header{
        sizeof(Messages::Trade), 2, 1
    };
    const auto partial_frame_header_span1{std::as_bytes(std::span{&frame_header, 1}).subspan(0, 2)};
    const auto partial_frame_header_span2{std::as_bytes(std::span{&frame_header, 1}).subspan(2)};

    constexpr Messages::Trade kTrade{"SYNTH4", 350'000, 90, 460, 'S', 14};
    const auto partial_frame_body_span1{std::as_bytes(std::span{&kTrade, 1}).subspan(0, 2)};
    const auto partial_frame_body_span2{std::as_bytes(std::span{&kTrade, 1}).subspan(2)};

    const auto expected_span{std::as_bytes(std::span(&kTrade, 1))};

    // Act
    rx_rb.append(partial_frame_header_span1);
    const auto output_msg1{Codec::decode<512>(rx_rb)};

    rx_rb.append(partial_frame_header_span2);
    const auto output_msg2{Codec::decode<512>(rx_rb)};

    rx_rb.append(partial_frame_body_span1);
    const auto output_msg3{Codec::decode<512>(rx_rb)};

    rx_rb.append(partial_frame_body_span2);
    const auto output_msg4{Codec::decode<512>(rx_rb)};
    const auto output_span{std::as_bytes(std::span{&output_msg4.value().first, 1})};

    // Assert
    EXPECT_FALSE(output_msg1.has_value());
    EXPECT_FALSE(output_msg2.has_value());
    EXPECT_FALSE(output_msg3.has_value());
    EXPECT_TRUE(output_msg4.has_value());

    EXPECT_TRUE(rx_rb.isEmpty());

    EXPECT_TRUE(span_cmp(output_span, expected_span, output_msg4.value().second));
}
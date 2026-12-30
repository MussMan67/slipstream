//
// Created by Mohnish Nanthakumar on 12/13/2026.
//

#ifndef SLIPSTREAM_CODEC_H
#define SLIPSTREAM_CODEC_H

#include "Messages.h"
#include "RingBuffer.h"
#include <utility>
#include <bit>
#include <span>
#include <cstdint>
#include <optional>

/**
 * Library to serialize and deserialize Messages for transport to and from byte-stream buffers
**/
namespace Codec {
    template<typename... Ts>
    struct overloads : Ts... {
        using Ts::operator()...;
    };

    /**
     * Serialize a Message and write as many bytes as possible from it to a buffer
     *
     * @tparam kBUFF_SIZE maximum size of output buffer
     * @param input_msg Message to serialize
     * @param tx_ringbuf ring buffer to write serialized Message to
     * @param total_written number of bytes written for this message so far across encode calls
     * @return number of bytes written to buffer
     */
    template<size_t kBUFF_SIZE>
    size_t encode(const Message &input_msg, RingBuffer<kBUFF_SIZE> &tx_ringbuf, size_t total_written = 0) {
        // determine frame header metadata by using the input Message's custom visitors
        uint16_t frame_body_len{
            std::visit(overloads{
                           [&](Messages::Quote)-> uint16_t { return sizeof(Messages::Quote); },
                           [&](Messages::Trade)-> uint16_t { return sizeof(Messages::Trade); },
                           [&](Messages::Heartbeat)-> uint16_t { return sizeof(Messages::Heartbeat); },
                           [&](Messages::SessionControl)-> uint16_t { return sizeof(Messages::SessionControl); },
                           [&](Messages::NewOrder)-> uint16_t { return sizeof(Messages::NewOrder); }
                       }, input_msg)
        };

        uint8_t frame_msg_type{
            std::visit(overloads{
                           [&](Messages::Quote)-> uint8_t { return 1; },
                           [&](Messages::Trade)-> uint8_t { return 2; },
                           [&](Messages::Heartbeat)-> uint8_t { return 3; },
                           [&](Messages::SessionControl)-> uint8_t { return 4; },
                           [&](Messages::NewOrder)-> uint8_t { return 10; }
                       }, input_msg)

        };
        auto frame_header{
            Messages::FrameHeader{.body_len{frame_body_len}, .msg_type{frame_msg_type}, .version{1}}
        };

        // retrieve header and body as byte-spans
        auto frame_header_bytes{std::as_bytes(std::span{&frame_header, 1})};
        auto frame_body_bytes{
            std::visit(overloads{
                           [](const Messages::Quote& quote) {
                               return std::as_bytes(std::span{&quote, 1});
                           },
                           [](const Messages::Trade& trade) { return std::as_bytes(std::span{&trade, 1}); },
                           [](const Messages::Heartbeat& heartbeat) { return std::as_bytes(std::span{&heartbeat, 1}); },
                           [](const Messages::SessionControl& session_control) {
                               return std::as_bytes(std::span{&session_control, 1});
                           },
                           [](const Messages::NewOrder& new_order) {
                               return std::as_bytes(std::span{&new_order, 1});
                           }
                       }, input_msg)
        };

        size_t curr_written{};

        if (total_written < frame_header_bytes.size() + frame_body_bytes.size()) {
            // write the rest of the frame header
            if (total_written < frame_header_bytes.size()) {
                curr_written += tx_ringbuf.append(frame_header_bytes.subspan(total_written));
            }

            if (total_written + curr_written < frame_header_bytes.size()) return curr_written;

            // write the rest of the message body
            const size_t num_msg_bytes_written{total_written + curr_written - frame_header_bytes.size()};
            curr_written += tx_ringbuf.append(frame_body_bytes.subspan(num_msg_bytes_written));
        }
        return total_written + curr_written;
    }

    /**
     * Deserialize and return a Message if there is a full Frame Header + Message
     * Assume input ring buffer is big enough to hold both and always starts with a frame header
     *
     * @tparam kBUFF_SIZE maximum size of output buffer
     * @param rx_ringbuf ring buffer to deserialize Message from
     * @return a valid Message and size if there is one
    **/
    template<size_t kBUFF_SIZE>
    std::optional<std::pair<Message, size_t> > decode(RingBuffer<kBUFF_SIZE> &rx_ringbuf) {
        if (rx_ringbuf.size() < sizeof(uint16_t) / sizeof(std::byte)) return std::nullopt;

        // account for endianness when determining message length from frame header
        uint_fast16_t msg_len{
            [&rx_ringbuf]() {
                if constexpr (std::endian::native == std::endian::big) {
                    return static_cast<uint_fast16_t>(rx_ringbuf.get(0).value()) << 8 | static_cast<uint_fast16_t>(
                               rx_ringbuf.get(1).value());
                }
                return static_cast<uint_fast16_t>(rx_ringbuf.get(1).value()) << 8 | static_cast<uint_fast16_t>(
                           rx_ringbuf.get(0).value());
            }()
        };

        // check that the buffer contains a full header + message
        if (rx_ringbuf.size() >= (sizeof(Messages::FrameHeader) + msg_len) && rx_ringbuf.get(2).
            has_value()) {
            auto msg_type{static_cast<int>(rx_ringbuf.get(2).value())};

            // discard frame header
            Messages::FrameHeader frame_header{};
            auto _{
                rx_ringbuf.remove(std::as_writable_bytes(std::span{&frame_header, 1}), sizeof(Messages::FrameHeader))
            };

            // write byte-stream to a new struct and return it
            switch (msg_type) {
                case 1: {
                    Messages::Quote quote{};
                    size_t num_bytes_written{
                        rx_ringbuf.remove(std::as_writable_bytes((std::span{&quote, 1})), sizeof(Messages::Quote))
                    };
                    if (num_bytes_written > 0) return std::pair{quote, sizeof(Messages::Quote)};
                    return std::nullopt;
                }

                case 2: {
                    Messages::Trade trade{};
                    auto num_bytes_written{
                        rx_ringbuf.remove(std::as_writable_bytes(std::span{&trade, 1}), sizeof(Messages::Trade))
                    };
                    if (num_bytes_written > 0) return std::pair{trade, sizeof(Messages::Trade)};
                    return std::nullopt;
                }

                case 3: {
                    Messages::Heartbeat heartbeat{};
                    auto num_bytes_written{
                        rx_ringbuf.remove(std::as_writable_bytes(std::span{&heartbeat, 1}), sizeof(Messages::Heartbeat))
                    };
                    if (num_bytes_written > 0) return std::pair{heartbeat, sizeof(Messages::Heartbeat)};
                    return std::nullopt;
                }

                case 4: {
                    Messages::SessionControl session_control{};
                    auto num_bytes_written{
                        rx_ringbuf.remove(std::as_writable_bytes(std::span{&session_control, 1}),
                                          sizeof(Messages::SessionControl))
                    };
                    if (num_bytes_written > 0) return std::pair{session_control, sizeof(Messages::SessionControl)};
                    return std::nullopt;
                }

                case 10: {
                    Messages::NewOrder new_order{};
                    auto num_bytes_written{
                        rx_ringbuf.remove(std::as_writable_bytes(std::span{&new_order, 1}),
                                          sizeof(Messages::NewOrder))
                    };
                    if (num_bytes_written > 0) return std::pair{new_order, sizeof(Messages::NewOrder)};
                    return std::nullopt;
                }
            }
        }

        // default return value
        return std::nullopt;
    }
}


#endif //SLIPSTREAM_CODEC_H

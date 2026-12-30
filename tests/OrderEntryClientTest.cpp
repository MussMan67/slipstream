//
// Created by Mohnish Nanthakumar on 12/29/2026.
//

#include <gtest/gtest.h>

#include "../includes/CSVReplayer.h"
#include "../includes/Messages.h"
#include "../includes/RingBuffer.h"
#include "../includes/Codec.h"
#include <optional>
#include <print>
#include <string>

TEST(OrderEntryClientTests, CompareClientServerReplayerDecode) {
    // Arrange
    CSVReplayer<Messages::Trade> replayer("../data/QandT.csv");
    RingBuffer<512> client_tx_ringbuf{};
    RingBuffer<512> server_rx_ringbuf{};
    const int TCP_BUFFER_SIZE{512};

    // Act
    int counter{};
    while (replayer.has_next_line() && counter < 10) {
        replayer.read_line();
        replayer.wait_next_timestamp();
        if (replayer.matches_msg_type()) {
            ++counter;

            Messages::Trade trade{replayer.create_message()};
            size_t bytes_encoded{};
            while ((bytes_encoded = Codec::encode(trade, client_tx_ringbuf, bytes_encoded)) < sizeof(Messages::Trade));

            std::byte TCP_send_buffer[TCP_BUFFER_SIZE]{};
            client_tx_ringbuf.remove(TCP_send_buffer);

            std::byte TCP_recv_buffer[TCP_BUFFER_SIZE]{};
            std::copy(std::begin(TCP_send_buffer), std::end(TCP_send_buffer), std::begin(TCP_recv_buffer));
            server_rx_ringbuf.append(TCP_recv_buffer, bytes_encoded);

            std::optional<std::pair<Message, size_t> > msg{Codec::decode(server_rx_ringbuf)};

            if (msg.has_value()) {
                Messages::Trade msg_decode{*get_if<Messages::Trade>(&msg.value().first)};
                std::string replayer_msg{
                    std::format("{0}  {1}  {2}  {3}  {4}  {5}", trade.symbol, trade.ts_ns, trade.px,
                             trade.qty, trade.aggressor, trade.id)
                };
                std::string decoder_msg{
                    std::format("{0}  {1}  {2}  {3}  {4}  {5}", msg_decode.symbol, trade.ts_ns,
                             msg_decode.px, msg_decode.qty, msg_decode.aggressor, msg_decode.id)
                };

                // Assert
                std::println("CLIENT-SIDE REPLAYER Message {}: {}", counter, replayer_msg);
                std::println("SERVER-SIDE DECODED Message  {}: {}", counter, decoder_msg);
                bool cmp_result{replayer_msg == decoder_msg};
                cmp_result? std::println("MESSAGES MATCH") : std::println("MESSAGES DIFFER");
                std::cout << std::endl;

                EXPECT_TRUE(cmp_result);
            }
        }
    }
}

TEST(OrderEntryClientTests, CompareServerClientNewOrderDecode) {
    // Arrange
    RingBuffer<512> server_tx_ringbuf{};
    RingBuffer<512> client_rx_ringbuf{};
    const int TCP_BUFFER_SIZE{512};
    std::byte TCP_send_buffer[TCP_BUFFER_SIZE]{};
    std::byte TCP_recv_buffer[TCP_BUFFER_SIZE]{};

    Messages::NewOrder new_order{5, "SYNTH3", 'R', 750'000, 6, 'B', 37, 6423000};
    size_t bytes_encoded{};
    while ((bytes_encoded = Codec::encode(new_order, server_tx_ringbuf, bytes_encoded)) < sizeof(Messages::NewOrder));

    server_tx_ringbuf.remove(TCP_send_buffer);

    std::copy(std::begin(TCP_send_buffer), std::end(TCP_send_buffer), std::begin(TCP_recv_buffer));
    client_rx_ringbuf.append(TCP_recv_buffer, bytes_encoded);

    std::optional<std::pair<Message, size_t> > msg{Codec::decode(client_rx_ringbuf)};

    // Act
    if (msg.has_value()) {
        Messages::NewOrder msg_decode{*get_if<Messages::NewOrder>(&msg.value().first)};
        std::string replayer_msg{
            std::format("{0}  {1}  {2}  {3}  {4}  {5}  {6}  {7}", new_order.client_order_id, new_order.symbol, new_order.status, new_order.ts_ns, new_order.trade_id, new_order.side, new_order.qty, new_order.limit_px)
        };
        std::string decoder_msg{
            std::format("{0}  {1}  {2}  {3}  {4}  {5}  {6}  {7}", msg_decode.client_order_id, msg_decode.symbol, msg_decode.status, msg_decode.ts_ns, msg_decode.trade_id, msg_decode.side, msg_decode.qty, msg_decode.limit_px)
        };

        // Assert
        int counter{1};
        std::println("SERVER-SIDE Message          {}: {}", counter, replayer_msg);
        std::println("CLIENT-SIDE DECODED Message  {}: {}", counter, decoder_msg);
        bool cmp_result{replayer_msg == decoder_msg};
        cmp_result? std::println("MESSAGES MATCH") : std::println("MESSAGES DIFFER");
        std::cout << std::endl;

        EXPECT_TRUE(cmp_result);
    }
}
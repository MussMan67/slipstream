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

TEST(MarketDataClientTests, CompareClientServerReplayerDecode) {
    // Arrange
    CSVReplayer<Messages::Quote> replayer("../data/QandT.csv");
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

            Messages::Quote quote{replayer.create_message()};
            size_t bytes_encoded{};
            while ((bytes_encoded = Codec::encode(quote, client_tx_ringbuf, bytes_encoded)) < sizeof(Messages::Quote));

            std::byte TCP_send_buffer[TCP_BUFFER_SIZE]{};
            client_tx_ringbuf.remove(TCP_send_buffer);

            std::byte TCP_recv_buffer[TCP_BUFFER_SIZE]{};
            std::copy(std::begin(TCP_send_buffer), std::end(TCP_send_buffer), std::begin(TCP_recv_buffer));
            server_rx_ringbuf.append(TCP_recv_buffer, bytes_encoded);

            std::optional<std::pair<Message, size_t> > msg{Codec::decode(server_rx_ringbuf)};

            if (msg.has_value()) {
                Messages::Quote msg_decode{*get_if<Messages::Quote>(&msg.value().first)};
                std::string replayer_msg{
                    std::format("{0}  {1}  {2}  {3}  {4}  {5}", quote.symbol, quote.ts_ns,
                                quote.bid_qty, quote.bid_px, quote.ask_qty, quote.ask_px)
                };
                std::string decoder_msg{
                    std::format("{0}  {1}  {2}  {3}  {4}  {5}", msg_decode.symbol, quote.ts_ns,
                                msg_decode.bid_qty, msg_decode.bid_px, msg_decode.ask_qty, msg_decode.ask_px)
                };

                // Assert
                std::println("CLIENT-SIDE REPLAYER Message {}: {}", counter, replayer_msg);
                std::println("SERVER-SIDE DECODED Message  {}: {}", counter, decoder_msg);
                bool cmp_result{replayer_msg == decoder_msg};
                cmp_result ? std::println("MESSAGES MATCH") : std::println("MESSAGES DIFFER");
                std::cout << std::endl;

                EXPECT_TRUE(cmp_result);
            }
        }
    }
}

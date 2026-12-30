//
// Created by Mohnish Nanthakumar on 12/28/2026.
//

#include "CSVReplayer.h"
#include "Messages.h"
#include "RingBuffer.h"
#include "Codec.h"
#include <optional>
#include <print>

int main() {
    CSVReplayer<Messages::Quote> replayer("../data/QandT.csv");
    RingBuffer<512> tx_ringbuf{};

    std::println("STARTING MARKET DATA CLIENT...");

    while (replayer.has_next_line()) {
        replayer.read_line();
        replayer.wait_next_timestamp();
        if (replayer.matches_msg_type()) {
            Messages::Quote quote{replayer.create_message()};
            size_t bytes_encoded{};
            while ((bytes_encoded = Codec::encode(quote, tx_ringbuf, bytes_encoded)) < sizeof(Messages::Quote));
            std::optional<std::pair<Message, size_t> > msg{Codec::decode(tx_ringbuf)};

            if (msg.has_value()) {
                Messages::Quote msg_decode{*get_if<Messages::Quote>(&msg.value().first)};
                std::println("ENCODED MESSAGE:      {0}  {1}  {2}  {3}  {4}  {5}", quote.symbol, quote.ts_ns,
                             quote.bid_qty, quote.bid_px, quote.ask_qty, quote.ask_px);
                std::println("DECODED MESSAGE:      {0}  {1}  {2}  {3}  {4}  {5}", msg_decode.symbol, quote.ts_ns,
                             msg_decode.bid_qty, msg_decode.bid_px, msg_decode.ask_qty, msg_decode.ask_px);
                std::println();
                std::fflush(stdout);
            }
        }
    }

    std::println("STOPPING MARKET DATA CLIENT...");

    return 0;
}

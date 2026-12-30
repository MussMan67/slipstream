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
    CSVReplayer<Messages::Trade> replayer("../data/QandT.csv");
    RingBuffer<512> tx_ringbuf{};

    std::println("STARTING ORDER ENTRY CLIENT...");

    while (replayer.has_next_line()) {
        replayer.read_line();
        replayer.wait_next_timestamp();
        if (replayer.matches_msg_type()) {
            Messages::Trade trade{replayer.create_message()};
            size_t bytes_encoded{};
            while ((bytes_encoded = Codec::encode(trade, tx_ringbuf, bytes_encoded)) < sizeof(Messages::Trade));
            std::optional<std::pair<Message, size_t> > msg{Codec::decode(tx_ringbuf)};

            if (msg.has_value()) {
                Messages::Trade msg_decode{*get_if<Messages::Trade>(&msg.value().first)};
                std::println("ENCODED MESSAGE:      {0}  {1}  {2}  {3}  {4}  {5}", trade.symbol, trade.ts_ns, trade.px,
                             trade.qty, trade.aggressor, trade.id);
                std::println("DECODED MESSAGE:      {0}  {1}  {2}  {3}  {4}  {5}", msg_decode.symbol, trade.ts_ns,
                             msg_decode.px, msg_decode.qty, msg_decode.aggressor, msg_decode.id);
                std::println();
                std::fflush(stdout);
            }
        }
    }

    std::println("STOPPING ORDER ENTRY CLIENT...");

    return 0;
}

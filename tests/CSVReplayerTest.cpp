//
// Created by Mohnish Nanthakumar on 12/29/2026.
//

#include <gtest/gtest.h>
#include <span>

#include "../includes/CSVReplayer.h"

// helper function to compare messages byte-by-byte
template <typename T>
bool msg_cmp(T msg1, T msg2) {
    auto msg1_span{std::as_bytes(std::span{&msg1, 1})};
    auto msg2_span{std::as_bytes(std::span{&msg2, 1})};

    if (msg1_span.size() != msg2_span.size()) return false;

    for (size_t i{}; i < msg1_span.size(); ++i) {
        if (msg1_span[i] != msg2_span[i]) return false;
    }
    return true;
}

TEST(CSVReplayerTests, ReplayQuote) {
    // Arrange
    CSVReplayer<Messages::Quote> replayer("../data/QandT.csv");
    Messages::Quote expected_quote{"SYNTH3", 0, 55, 873700, 50, 874900};

    while (replayer.has_next_line()) {
        replayer.read_line();
        replayer.wait_next_timestamp();
        if (replayer.matches_msg_type()) {

            // Act
            Messages::Quote result_quote{replayer.create_message()};
            result_quote.ts_ns = 0;
            replayer.stop();

            // Assert
            EXPECT_TRUE(msg_cmp(result_quote, expected_quote));
        }
    }
}

TEST(CSVReplayerTests, ReplayTrade) {
    // Arrange
    CSVReplayer<Messages::Trade> replayer("../data/QandT.csv");
    Messages::Trade expected_trade{"SYNTH2", 0, 65, 2485300, 'B', 1};

    while (replayer.has_next_line()) {
        replayer.read_line();
        replayer.wait_next_timestamp();
        if (replayer.matches_msg_type()) {

            // Act
            Messages::Trade result_trade{replayer.create_message()};
            result_trade.ts_ns = 0;
            replayer.stop();

            // Assert
            EXPECT_TRUE(msg_cmp(result_trade, expected_trade));
        }
    }
}
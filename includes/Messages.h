//
// Created by Mohnish Nanthakumar on 12/1/2026.
//

#ifndef SLIPSTREAM_MESSAGES_H
#define SLIPSTREAM_MESSAGES_H

#include <cstdint>
#include <variant>
#include <span>

#pragma pack(1)
namespace Messages {
    struct FrameHeader {
        uint16_t body_len; // length of body of message; excludes header
        uint8_t msg_type; // 1=Quote, 2=Trade, 3=Heartbeat, 4=SessionControl;
        uint8_t version; // protocol revision: 1
    };

    struct Quote {
        char symbol[12]; // ASCII, null-padded, not-null-terminated if full
        uint64_t ts_ns; // nanoseconds since Unix epoch
        uint32_t bid_qty;
        int64_t bid_px;
        uint32_t ask_qty;
        int64_t ask_px;
    };


    struct Trade {
        char symbol[12];
        uint64_t ts_ns; // nanoseconds since Unix epoch
        uint32_t qty;
        int64_t px;
        char aggressor; // 'B' or 'S' or '?' if unknown
        int64_t id;
    };

    struct Heartbeat {
        uint64_t ts_ns; // server send time
    };

    struct SessionControl {
        uint64_t ts_ns;
        uint8_t state; // 0=OPEN, 1=HALT, 2=CLOSE
    };

    struct NewOrder {
        uint64_t client_order_id;
        char symbol[12];
        char status;
        uint64_t ts_ns;
        int64_t trade_id;
        char side;
        uint32_t qty;
        int64_t limit_px;
    };
}

using Message = std::variant<Messages::Quote, Messages::Trade, Messages::Heartbeat, Messages::SessionControl, Messages::NewOrder>;

#endif //SLIPSTREAM_MESSAGES_H

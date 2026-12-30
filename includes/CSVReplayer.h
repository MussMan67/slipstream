//
// Created by Mohnish Nanthakumar on 12/27/2026.
//

#ifndef SLIPSTREAM_CSVREPLAYER_H
#define SLIPSTREAM_CSVREPLAYER_H
#include <algorithm>
#include <chrono>
#include <fstream>
#include <string>
#include <type_traits>
#include "Messages.h"
#include <iostream>

#endif //SLIPSTREAM_CSVREPLAYER_H

using Clock = std::chrono::system_clock;

/**
 * Class for reading Quotes or Trades from a market feed on a wall-time-relative basis
 * and returning the Messages written
 * @tparam T  Message type -- determines what kind of data a CSVReplayer object pulls
 */
template<typename T>
    requires (std::is_same_v<T, Messages::Quote> || std::is_same_v<T, Messages::Trade>)
class CSVReplayer {
public:
    /**
     * Initialize internal storage, setup and advance file stream
     * @param file_name CSV data file to read from
    **/
    CSVReplayer(const std::string &file_name) : line{std::make_unique<std::string>()},
                                                line_members{std::make_unique<std::vector<std::string> >()},
                                                next_csv_time{} {
        if (std::is_same_v<T, Messages::Quote>) msg_type = 'Q';
        else if (std::is_same_v<T, Messages::Trade>) msg_type = 'T';

        // setup CSV data input file stream and advance past non-data lines
        csv_data.open(file_name, std::ios::in);
        while (!csv_data.is_open());
        advance_csv_lines();

        // allocated internal CSV data storage members a fixed amount of memory
        line->reserve(60 * sizeof(char));
        line_members->reserve(10);
        for (int i{}; i < 10; ++i) { line_members->push_back(std::string{}); }

        // set the starting time to the first line's time
        const auto file_pos{csv_data.tellg()};
        std::getline(csv_data, *line);
        csv_data.seekg(file_pos);
        split_line();
        start_csv_time = get_new_timestamp();
    }

    ~CSVReplayer() {
        csv_data.close();
    }

    void stop() {
        csv_data.close();
    }

    bool has_next_line() {
        return csv_data.is_open() || csv_data.peek() != EOF;
    }

    void read_line() {
        std::getline(csv_data, *line);
        split_line();
        next_csv_time = get_new_timestamp();
    }

    void wait_next_timestamp() {
        const auto diff{next_csv_time - start_csv_time};
        const auto target_system_time{Clock::now() + diff};
        while (Clock::now() < target_system_time);
        start_csv_time = next_csv_time;
    }

    bool matches_msg_type() {
        return (*line_members)[1][0] == msg_type;
    }

    T create_message() {
        if constexpr (std::is_same_v<T, Messages::Quote>) {
            return create_quote();
        } else if constexpr (std::is_same_v<T, Messages::Trade>) {
            return create_trade();
        }
        return T{};
    }

    void print_line_members() const {
        std::ranges::for_each(*line_members, [](auto item) { std::cout << item << "   "; });
        std::cout << std::endl;
    }

private:
    std::ifstream csv_data;

    std::unique_ptr<std::string> line;
    std::unique_ptr<std::vector<std::string> > line_members;

    std::chrono::nanoseconds start_csv_time;
    std::chrono::nanoseconds next_csv_time;

    char msg_type{};
    int64_t trade_id_counter{};

    void advance_csv_lines() {
        std::string _{};
        while (csv_data.peek() == '#' || isalpha(csv_data.peek())) { std::getline(csv_data, _); }
    }

    void split_line() {
        std::istringstream ss{*line};
        for (auto i{0uz}; i < 10; ++i) { std::getline(ss, (*line_members)[i], ','); }
    }

    std::chrono::nanoseconds get_new_timestamp() const {
        std::istringstream time_stream{(*line_members)[0]};
        std::string big_time_portion{}, little_time_portion{};
        std::chrono::seconds big_time{};
        std::chrono::milliseconds little_time{};

        std::getline(time_stream, big_time_portion, '.');
        std::getline(time_stream, little_time_portion);
        std::istringstream big_time_stream{big_time_portion};

        big_time_stream >> std::chrono::parse("%H:%M:%S", big_time);
        little_time = std::chrono::milliseconds{stoi(little_time_portion)};

        return big_time + little_time;
    }

    Messages::Quote create_quote() {
        Messages::Quote quote{};

        std::string symbol_data = (*line_members)[2];
        symbol_data.copy(quote.symbol, 12);

        auto ts_ns_data{std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count()};
        quote.ts_ns = static_cast<uint64_t>(ts_ns_data);

        std::string bid_qty_data{(*line_members)[4]};
        quote.bid_qty = static_cast<uint32_t>(stoi(bid_qty_data));

        std::string bid_px_data{(*line_members)[3]};
        quote.bid_px = static_cast<int64_t>(std::stof(bid_px_data) * 10'000);

        std::string ask_qty_data{(*line_members)[6]};
        quote.ask_qty = static_cast<uint32_t>(stoi(ask_qty_data));

        std::string ask_px_data{(*line_members)[5]};
        quote.ask_px = static_cast<int64_t>(std::stof(ask_px_data) * 10'000);

        return quote;
    }

    Messages::Trade create_trade() {
        Messages::Trade trade{};

        std::string symbol_data = (*line_members)[2];
        symbol_data.copy(trade.symbol, 12);

        auto ts_ns_data{std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count()};
        trade.ts_ns = static_cast<uint64_t>(ts_ns_data);

        std::string px_data{(*line_members)[7]};
        trade.px = static_cast<int64_t>(std::stof(px_data) * 10'000);

        std::string qty_data{(*line_members)[8]};
        trade.qty = static_cast<uint32_t>(stoi(qty_data));

        std::string aggressor_data{(*line_members)[9]};
        if (aggressor_data.empty()) aggressor_data = "?";
        trade.aggressor = aggressor_data[0];

        trade.id = ++trade_id_counter;

        return trade;
    }
};

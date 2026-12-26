#ifndef ITCHFIXTURE_H
#define ITCHFIXTURE_H

#include "../include/ITCH/ItchLengths.h"
#include <vector>
#include <cassert>
#include <string_view>
#include <filesystem>
#include <initializer_list>
#include <chrono>
#include <fstream>

namespace fix {

using vec = vector<uint8_t>;


inline void put8(vec& v, uint8_t u) {v.push_back(u); }
inline void putch(vec& v, char c) {v.push_back(static_cast<uint8_t>(c));}

inline void put16(vec& v, uint16_t u){
    v.push_back(static_cast<uint8_t>(u >> 8));
    v.push_back(static_cast<uint8_t>(u));
}

inline void put32(vec& v, uint32_t u){
    for (int s = 24; s >= 0; s -= 8) v.push_back(static_cast<uint8_t>(u >> s));
}

inline void put48(vec& v, uint64_t u){
    assert( u < (1ull << 48) && "timestamp does not fit in 48 bits");
    for (int s = 40; s >= 0; s -= 8) v.push_back(static_cast<uint8_t>(u >> s));
}

inline void put64(vec& v, uint64_t u){
    for (int s = 56; s >= 0; s -= 8) v.push_back(static_cast<uint8_t>(u >> s));

}

inline void ascii(vec& v, string_view s, size_t width){
    for(size_t i = 0; i < width; i++){
        v.push_back(i < s.size() ? static_cast<uint8_t>(s[i]) : 0x20);
    }
}


inline void put_sym(vec& v, string_view sym){ascii(v, sym, 8);}


inline vec header(char type, uint16_t locate, uint64_t ts_ns){
    vec v;
    putch(v, type);
    put16(v, locate);
    put16(v, 0); //ignoring the tracking
    put48(v, ts_ns);
    assert(v.size() == 11);
    return v;
}

inline vec finish(vec v){
    assert(!v.empty());
    const uint16_t expect = kItchMsgLen[v[0]];
    assert((expect == 0 || v.size() == expect) && "fixture produced wrong length for message type");
    (void)expect;
    return v;
}

inline vec system_event(uint64_t ts_ns, char code, uint16_t locate = 0){
    vec v = header('S', locate, ts_ns);
    putch(v, code);
    return finish(std::move(v));
}

inline vec stock_directory(uint16_t locate, uint64_t ts_ns, string_view sym){
    vec v = header('R', locate, ts_ns);
    put_sym(v, sym);
    putch(v, 'Q');            // market category
    putch(v, 'N');            // financial status indicator
    put32(v, 100);            // round lot size
    putch(v, 'N');            // round lots only
    putch(v, 'C');            // issue classification
    ascii(v, "", 2);          // issue sub-type
    putch(v, 'P');            // authenticity: live
    putch(v, 'N');            // short sale threshold indicator
    putch(v, ' ');            // IPO flag
    putch(v, '1');            // LULD reference price tier
    putch(v, 'N');            // ETP flag
    put32(v, 0);              // ETP leverage factor
    putch(v, 'N');            // inverse indicator
    return finish(std::move(v));
}


inline vec trading_action(uint16_t locate, uint64_t ts_ns, string_view sym, char state, string_view reason = ""){
    vec v = header('H', locate, ts_ns);
    put_sym(v, sym);
    putch(v, state);
    putch(v, ' ');
    ascii(v, reason, 4);
    return finish(std::move(v));
}

inline vec add(uint16_t locate, uint64_t ts_ns, uint64_t ref, char side,
                 uint32_t shares, std::string_view sym, uint32_t price_e4){
    vec v = header('A', locate, ts_ns);
    put64(v, ref);
    putch(v, side);           // 'B' or 'S' which is buy or sell
    put32(v, shares);
    put_sym(v, sym);
    put32(v, price_e4);
    return finish(std::move(v));
}

inline vec add_mpid(uint16_t locate, uint64_t ts_ns, uint64_t ref, char side,
                      uint32_t shares, std::string_view sym, uint32_t price_e4,
                      std::string_view mpid = "NITE"){
    vec v = header('F', locate, ts_ns);
    put64(v, ref);
    putch(v, side);
    put32(v, shares);
    put_sym(v, sym);
    put32(v, price_e4);
    ascii(v, mpid, 4);
    return finish(std::move(v));
}


inline vec executed(uint16_t locate, uint64_t ts_ns, uint64_t ref,
                      uint32_t shares, uint64_t match){
    vec v = header('E', locate, ts_ns);
    put64(v, ref);
    put32(v, shares);
    put64(v, match);
    return finish(std::move(v));
}

inline vec executed_price(uint16_t locate, uint64_t ts_ns, uint64_t ref,
                            uint32_t shares, uint64_t match,
                            char printable, uint32_t exec_price_e4){
    vec v = header('C', locate, ts_ns);
    put64(v, ref);
    put32(v, shares);
    put64(v, match);
    putch(v, printable);      // 'Y' or 'N'
    put32(v, exec_price_e4);  // tape price, NOT the resting price
    return finish(std::move(v));
}

inline vec cancel(uint16_t locate, uint64_t ts_ns, uint64_t ref,
                    uint32_t shares){
    vec v = header('X', locate, ts_ns);
    put64(v, ref);
    put32(v, shares);
    return finish(std::move(v));
}

inline vec del(uint16_t locate, uint64_t ts_ns, uint64_t ref){
    vec v = header('D', locate, ts_ns);
    put64(v, ref);
    return finish(std::move(v));
}

inline vec replace(uint16_t locate, uint64_t ts_ns, uint64_t old_ref,
                     uint64_t new_ref, uint32_t shares, uint32_t price_e4){
    vec v = header('U', locate, ts_ns);
    put64(v, old_ref);
    put64(v, new_ref);
    put32(v, shares);
    put32(v, price_e4);
    return finish(std::move(v));                     // note: no side field
}

inline vec hidden_trade(uint16_t locate, uint64_t ts_ns, uint64_t ref,
                          char side, uint32_t shares, std::string_view sym,
                          uint32_t price_e4, uint64_t match){
    vec v = header('P', locate, ts_ns);
    put64(v, ref);
    putch(v, side);
    put32(v, shares);
    put_sym(v, sym);
    put32(v, price_e4);
    put64(v, match);
    return finish(std::move(v));
}

inline vec cross(uint16_t locate, uint64_t ts_ns, uint64_t shares,
                   std::string_view sym, uint32_t price_e4,
                   uint64_t match, char cross_type){
    vec v = header('Q', locate, ts_ns);
    put64(v, shares);         // eight bytes here, not four
    put_sym(v, sym);
    put32(v, price_e4);
    put64(v, match);
    putch(v, cross_type);     // 'O' 'C' 'H' 'I'
    return finish(std::move(v));
}

inline vec broken_trade(uint16_t locate, uint64_t ts_ns, uint64_t match){
    vec v = header('B', locate, ts_ns);
    put64(v, match);          // names a trade, not an order
    return finish(std::move(v));
}

inline vec opaque(char type, uint16_t locate, uint64_t ts_ns){
    const uint16_t len = kItchMsgLen[static_cast<uint8_t>(type)];
    assert(len >= 12 && "opaque() needs a type with a known length");
    vec v = header(type, locate, ts_ns);
    v.resize(len, 0xAA);
    return finish(std::move(v));
}

inline vec frame(const vec& msg){
    assert(!msg.empty() && msg.size() <= 0xFFFFu);
    vec res;
    res.reserve(msg.size() + 2);
    put16(res, static_cast<uint16_t>(msg.size()));
    res.insert(res.end(), msg.begin(), msg.end());
    return res;
}

inline vec stream(std::initializer_list<vec> msgs){
    vec out;
    for (const vec& m : msgs) {
        const vec f = frame(m);
        out.insert(out.end(), f.begin(), f.end());
    }
    return out;
}

inline vec truncated(vec v, size_t n){
    assert(n <= v.size());
    v.resize(v.size() - n);
    return v;
}


inline vec trailing(vec v, std::initializer_list<uint8_t> extra){
    v.insert(v.end(), extra);
    return v;
}

inline vec system_event_day(){
    return stream({
        system_event( 4ull * 3600 * 1000000000ull, 'O'),   // 04:00 start of messages
        system_event( 7ull * 3600 * 1000000000ull, 'S'),   // 07:00 system hours
        system_event(34200ull    * 1000000000ull,  'Q'),   // 09:30 market open
        system_event(57600ull    * 1000000000ull,  'M'),   // 16:00 market close
        system_event(20ull * 3600 * 1000000000ull, 'E'),   // 20:00 system hours end
        system_event(20ull * 3600 * 1000000000ull + 1, 'C')
    });
}


class TempItch {
public:
    explicit TempItch(const vec& v){
        static int counter = 0;
        const auto tick =
            std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("lobsim_fixture_" + std::to_string(tick) + "_" +
                 std::to_string(counter++) + ".itch");

        std::ofstream f(path_, std::ios::binary | std::ios::trunc);
        assert(f.is_open() && "could not open fixture temp file");
        if (!v.empty())
            f.write(reinterpret_cast<const char*>(v.data()),
                    static_cast<std::streamsize>(v.size()));
        f.close();
        assert(std::filesystem::file_size(path_) == v.size());
    }

    ~TempItch(){
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }

    TempItch(const TempItch&)            = delete;
    TempItch& operator=(const TempItch&) = delete;

    std::string path() const { return path_.string(); }
    uintmax_t   size() const { return std::filesystem::file_size(path_); }

private:
    std::filesystem::path path_;
};

}
#endif
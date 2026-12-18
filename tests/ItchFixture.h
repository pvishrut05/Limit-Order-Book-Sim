#ifndef ITCHFIXTURE_H
#define ITCHFIXTURE_H

#include "../include/ITCH/ItchLengths.h"
#include <vector>
#include <cassert>
#include <string_view>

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




}













#endif
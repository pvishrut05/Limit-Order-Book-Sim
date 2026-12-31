#ifndef ITCHLENGTHS_H
#define ITCHLENGTHS_H

#include "be.h"
#include <array>
#include <cstddef>
#include <cstdint>
using namespace std;
inline constexpr size_t maxItchMesLen = 64;

inline constexpr auto kItchMsgLen = []{
    std::array<uint16_t, 256> len{};

    len['S'] = 12;
    len['R'] = 39;
    len['H'] = 25;
    len['A'] = 36;
    len['F'] = 40;
    len['E'] = 31;
    len['C'] = 36;
    len['X'] = 23;
    len['D'] = 19;
    len['U'] = 35;
    len['P'] = 44;
    len['h'] = 21;
    len['B'] = 19;
    len['Q'] = 40;
    len['Y'] = 20;
    len['L'] = 26;
    len['V'] = 35;
    len['W'] = 12;
    len['K'] = 28;
    len['J'] = 35;
    len['I'] = 50;
    len['N'] = 20;
    len['O'] = 52;

    return len;
}();

inline bool itchLengthOk(uint8_t type, uint16_t len){
    uint16_t expect = kItchMsgLen[type];
    return expect == 0 || expect == len;
}

inline constexpr bool itchTypeKnown(uint8_t type){
    return kItchMsgLen[type] != 0;
}

#endif
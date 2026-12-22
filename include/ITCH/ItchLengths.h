#ifndef ITCHLENGTHS_H
#define ITCHLENGTHS_H

#include "be.h"
#include <cstddef>
using namespace std;
inline constexpr size_t maxItchMesLen = 64; //this will include the 2 byte length at the beginning

inline constexpr uint16_t kItchMsgLen[256] = {

    ['S'] = 12,
    ['R'] = 39,
    ['H'] = 25,
    ['A'] = 36,
    ['F'] = 40,
    ['E'] = 31,
    ['C'] = 36,
    ['X'] = 23,
    ['D'] = 19,
    ['U'] = 35,
    ['P'] = 44,
    ['h'] = 21,
    ['B'] = 19,
    ['Q'] = 40,
    ['Y'] = 20,
    ['L'] = 26,
    ['V'] = 35,
    ['W'] = 12,
    ['K'] = 28,
    ['J'] = 35,
    ['I'] = 50,
    ['N'] = 20,
    ['O'] = 52
};

inline bool itchLengthOk(uint8_t type, uint16_t len){
    uint16_t expect = kItchMsgLen[type];
    return expect == 0 || expect == len;
}

inline constexpr bool itchTypeKnown(uint8_t type){
    return kItchMsgLen[type] != 0;
}

#endif
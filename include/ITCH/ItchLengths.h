#ifndef ITCHLENGTHS_H
#define ITCHLENGTHS_H

#include "be.h"
#include <cstddef>

inline constexpr size_t maxItchMesLen = 48;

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
    ['P'] = 44
};

inline bool itchLengthOk(uint8_t type, uint16_t len){
    if(static_cast<uint16_t>(type) == len){
        return true;
    }
    return false;
}

#endif
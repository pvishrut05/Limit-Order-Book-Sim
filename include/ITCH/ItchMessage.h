#ifndef ITCHMESSAGE_H
#define ITCHMESSAGE_H

#include <cstdint>

struct ItchMessage{
    uint8_t type = 0;
    uint16_t locate = 0;
    uint64_t timestamp = 0;
    const uint8_t* msg = nullptr;
    uint16_t length = 0;
    uint64_t offset = 0;
};

#endif
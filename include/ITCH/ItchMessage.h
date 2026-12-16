#ifndef ITCHMESSAGE_H
#define ITCHMESSAGE_H

#include <cstdint>

struct ItchMessage{
    uint8_t type;
    uint16_t locate;
    uint64_t timestamp;
    const uint8_t* msg;
    uint16_t length;
    uint64_t offset;
};

#endif
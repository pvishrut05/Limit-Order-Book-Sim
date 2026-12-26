
#ifndef NORMALIZEDMESSAGE_H
#define NORMALIZEDMESSAGE_H

#include <string>
#include <cstdint>
using namespace std;

struct NormalizedMessage {
    uint64_t timestamp_ns = 0;
    uint8_t type = 0;
    uint64_t order_id = 0;
    uint64_t new_order_id = 0;
    uint64_t size = 0;
    int64_t price = 0;
    int64_t exec_price = 0;
    int8_t side = 0;

};


inline constexpr int64_t PRICE_ABSENT = INT64_MIN;
inline constexpr int8_t SIDE_ABSENT = 0;


#endif
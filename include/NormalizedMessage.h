
#ifndef NORMALIZEDMESSAGE_H
#define NORMALIZEDMESSAGE_H

#include <string>
#include <cstdint>
using namespace std;

struct NormalizedMessage {
    uint64_t timestamp_ns;
    uint8_t type;
    uint64_t order_id;
    uint64_t new_order_id;
    uint64_t size;
    int64_t price;
    int64_t exec_price;
    int8_t side;

};

inline constexpr int64_t PRICE_ABSENT = INT64_MIN;
inline constexpr int8_t SIDE_ABSENT = 0;



#endif
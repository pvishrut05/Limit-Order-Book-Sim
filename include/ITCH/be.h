#ifndef BE_H
#define BE_h


#include <cstdint>

inline uint16_t be16(const uint8_t* i){
    return static_cast<uint16_t>(i[0] << 8) | static_cast<uint16_t>(i[1]);
}



inline uint32_t be32(const uint8_t* i){
    return (static_cast<uint32_t>(i[0])) << 24 
            | (static_cast<uint32_t>(i[1])) << 16 
            | (static_cast<uint32_t>(i[2])) << 8 
            | (static_cast<uint32_t>(i[3]));
}



inline uint64_t be48(const uint8_t* i){ //ths is for the timestamp in ns
    return (static_cast<uint64_t>(i[0])) << 40 
         | (static_cast<uint64_t>(i[1])) << 32 
         | (static_cast<uint64_t>(i[2])) << 24 
         | (static_cast<uint64_t>(i[3])) << 16
         | (static_cast<uint64_t>(i[4])) << 8
         | (static_cast<uint64_t>(i[5]));
          
}


inline uint64_t be64(const uint8_t* i){
    return (static_cast<uint64_t>(i[0])) << 56 
         | (static_cast<uint64_t>(i[1])) << 48 
         | (static_cast<uint64_t>(i[2])) << 40 
         | (static_cast<uint64_t>(i[3])) << 32
         | (static_cast<uint64_t>(i[4])) << 24
         | (static_cast<uint64_t>(i[5])) << 16
         | (static_cast<uint64_t>(i[6])) << 8
         | (static_cast<uint64_t>(i[7]));
}



#endif
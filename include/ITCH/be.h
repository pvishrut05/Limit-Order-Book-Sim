#ifndef BE_H
#define BE_h


#include <cstdint>

inline uint16_t be16(const uint8_t* i);
inline uint32_t be32(const uint8_t* i);
inline uint64_t be48(const uint8_t* i); //ths is for the timestamp in ns
inline uint64_t be64(const uint8_t* i);

#endif
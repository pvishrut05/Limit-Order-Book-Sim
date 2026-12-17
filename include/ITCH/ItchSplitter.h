#ifndef ITCHSPLITTER_H
#define ITCHSPLITTER_H

#include <cstdint>
#include <string>
struct ItchSplitter
{
    uint64_t messages_kept   = 0;
    uint64_t bytes_written   = 0;
    uint64_t system_kept     = 0;   
    uint64_t locate_kept     = 0;

};

bool split_by_locate(const std::string& in_path,
                     const std::string& out_path,
                     uint16_t locate,
                     ItchSplitter& out,
                     std::string& error);


#endif
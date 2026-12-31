#ifndef ITCHLOCATES_H
#define ITCHLOCATES_H

#include "ItchReader.h"




#include <string>
#include<cstdint>
#include <unordered_map>
#include <optional>
#include <string_view>


using LocateMap = std::unordered_map<uint16_t, std::string>;

struct LocateScan{ 
    uint64_t messagesRead     = 0;
    uint64_t bytesRead        = 0;
    uint64_t directoryEntries = 0;
    uint64_t duplicateLocates = 0;   
    bool     stoppedEarly     = false;
};


string trimSymbol(const uint8_t* p);   


bool buildLocateMap(const string& path, LocateMap& out, string& error, LocateScan* scan = nullptr, bool stop = true);

optional<uint16_t> findLocate(const LocateMap& m, string_view symbol);

#endif

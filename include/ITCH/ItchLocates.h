#ifndef ITCHLOCATES_H
#define ITCHLOCATES_H

#include <string>
#include<cstdint>
#include <unordered_map>


using LocateMap = std::unordered_map<uint16_t, std::string>;

std::string trimSymbol(const uint8_t* p);   


bool buildLocateMap(const std::string& path, LocateMap& out, std::string& error);

std::optional<uint16_t> findLocate(const LocateMap& m, std::string_view symbol);

#endif
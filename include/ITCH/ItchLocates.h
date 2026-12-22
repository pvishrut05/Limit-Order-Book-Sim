#ifndef ITCHLOCATES_H
#define ITCHLOCATES_H

#include <string>
#include<cstdint>
#include <unordered_map>
#include <vector>
#include <fstream>
#include <optional>

using namespace std;
using LocateMap = std::unordered_map<uint16_t, std::string>;

string trimSymbol(const uint8_t* p);   


bool buildLocateMap(const string& path, LocateMap& out, string& error);

optional<uint16_t> findLocate(const LocateMap& m, string_view symbol);

#endif

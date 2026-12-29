#ifndef REPORT_H
#define REPORT_H

#include<iosfwd>
#include<vector>
#include <cstdint>
#include"NormalizedMessage.h"
#include"BookDiff.h"

#include "../include/ITCH/ScanStats.h"
#include "../include/ITCH/ItchLocates.h"
#include "../include/ITCH/ItchReplay.h"

void print_histogram(ostream& os, vector<NormalizedMessage>& nm, size_t ref_row);

void print_mismatch(ostream& os, size_t event_idx, const NormalizedMessage& nm, const DiffResult& d, const TopOfBook& mine, const TopOfBook& ref, int lvl); 

std::string hhmmss(uint64_t ns);
std::string secondsNs(uint64_t ns);

//Itch MP1
void print_scan_summary(ostream& os, const ScanStats& s, uint64_t fileBytes);
void print_type_histogram(ostream& os, const ScanStats& s);
void print_system_events(ostream& os, const ScanStats& s);

//Itch MP2
void print_locate_summary(ostream& os, const LocateMap& m, const LocateScan& scan, string_view sym, optional<uint16_t> locate);

//Itch MP3

void print_normalized_histogram(ostream& os, const ScanStats& s);
void print_replay(ostream& os, const ReplayStats& s, int lvl);

#endif


#ifndef REPORT_H
#define REPORT_H

#include<iosfwd>
#include<vector>
#include <cstdint>
#include"NormalizedMessage.h"
#include"BookDiff.h"

#include "../include/ITCH/ScanStats.h"

void print_histogram(ostream& os, vector<NormalizedMessage>& nm, size_t ref_row);

void print_mismatch(ostream& os, size_t event_idx, const NormalizedMessage& nm, const DiffResult& d, const TopOfBook& mine, const TopOfBook& ref, int lvl); 

std::string hhmmss(uint64_t ns);
std::string secondsNs(uint64_t ns);

void print_scan_summary(const ScanStats& s);
void print_type_histogram(const ScanStats& s);
void print_system_events(const ScanStats& s);


#endif


#ifndef ITCHSCAN_H
#define ITCHSCAN_H

#include <string>
#include "ScanStats.h"
#include "ItchDecode.h"

bool itchScan(const string& filename, ScanStats& stats, string& err);


#endif
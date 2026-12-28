#ifndef SCANSTATS_H
#define SCANSTATS_H

#include <cstdint>
#include "ItchReader.h"


struct SystemEvent {
    char code;
    uint64_t timestamp_ns;


};

struct ScanStats {
    uint64_t byType[256] = {}; 
    uint64_t messages = 0; 
    uint64_t bytesConsumed = 0; 
    uint64_t firstTsNs = 0; 
    uint64_t lastTsNs = 0;
    uint64_t tsRegressions = 0;
    uint64_t unknownTypes = 0;
    uint64_t lengthMismatches = 0; 
    vector<SystemEvent> systemEvents;


    ItchReader::Termination termination = ItchReader::Termination::Running;
    size_t trailingBytes = 0;

    uint64_t byNormType[9] = {};
    uint64_t decodeAsserts = 0;
    
};


#endif
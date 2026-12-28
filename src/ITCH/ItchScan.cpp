#include "../../include/ITCH/ItchScan.h"
#include <cassert>

bool itchScan(const string& filename, ScanStats& stats, string& err){


    ItchReader r(filename);

    if(!r.is_open()){
        err = "Error opening file" + filename; 
        stats.termination = r.termination();
        return false;
    }

    ItchMessage m;
    bool first = true;
    uint64_t prevTs = 0;
    while(r.next(m)){

        ++stats.byType[m.type];

        if(!itchTypeKnown(m.type)) ++stats.unknownTypes;

        if(first){
            stats.firstTsNs = m.timestamp;
            first = false;
        }else if(prevTs > m.timestamp){
            ++stats.tsRegressions;
        }
        prevTs = m.timestamp;
        
        if(m.type == 'S' && m.length > 11){
            stats.systemEvents.push_back(SystemEvent{static_cast<char>(m.msg[11]), m.timestamp});
        }

        NormalizedMessage nm{};
        if(decodeItch(m, nm)){
            if(nm.type >= 1 && nm.type <= 8) ++stats.byNormType[nm.type];
            else ++stats.byNormType[0];
        } else ++stats.byNormType[0];
    }

    stats.messages = r.messagesSeen();
    stats.bytesConsumed = r.bytesConsumed();
    stats.lengthMismatches = r.lengthMismatch();
    stats.lastTsNs = first ? 0 : prevTs;
    stats.termination = r.termination();
    stats.trailingBytes = r.trailingBytes();

    uint64_t histogramTotal = 0;
    for(size_t t = 0; t < 256; ++t) histogramTotal += stats.byType[t];
    assert(histogramTotal == stats.messages &&
           "histogram disagrees with the reader's own count");
    (void)histogramTotal;

    if(r.termination() != ItchReader::Termination::CleanEOF){
        err = r.cerror();
        return false;
    } 

    return true;
}


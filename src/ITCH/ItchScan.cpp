#include "../../include/ITCH/ItchScan.h"

bool itchScan(const string& filename, ScanStats& stats, string& err){


    ItchReader r(filename);

    if(!r.is_open()){err = "Error opening file" + filename; return false;}

    ItchMessage m;
    int firstTs = 0;
    uint64_t prevTs = 0;
    while(r.next(m)){

        ++stats.byType[m.type];

        if(firstTs == 0){
            stats.firstTsNs = m.timestamp;
            prevTs = m.timestamp;
            firstTs++;
        }

        if(prevTs > m.timestamp){
            stats.tsRegressions++;
        }
        prevTs = m.timestamp;
        if(m.type == 'S' && m.length > 11){
            stats.systemEvents.push_back(SystemEvent{static_cast<char>(m.msg[11]), m.timestamp});
        }
        
        

    }

    stats.messages = r.messagesSeen();
    stats.bytesConsumed = r.bytesConsumed();
    stats.lengthMismatches = r.lengthMismatch();
    stats.lastTsNs = prevTs;
    stats.termination = r.termination();
    stats.trailingBytes = r.trailingBytes();

    if(r.termination() != ItchReader::Termination::CleanEOF){
        err = r.cerror();
        return false;
    } 

    return true;
}


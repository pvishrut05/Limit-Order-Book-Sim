#include "../../include/ITCH/ItchLocates.h"
#include "../../include/ITCH/be.h"

namespace {

// Messages that can only appear after the directory block is complete.
bool isOrderBookType(uint8_t t){
    switch(t){
        case 'A': case 'F': case 'E': case 'C':
        case 'X': case 'D': case 'U': case 'P': case 'Q':
            return true;
        default:
            return false;
    }
}

}

string trimSymbol(const uint8_t* p){

    int n = 8;
    while(n > 0 && p[n-1] == ' ') --n;
    return string(reinterpret_cast<const char*>(p), n); 

}

//using LocateMap = std::unordered_map<uint16_t, std::string>;
//uint16_t is the locate, the number and the string is the letter itself.
bool buildLocateMap(const string& path, LocateMap& out, string& error, LocateScan* scan, bool stop){
    ItchReader r(path);
    if(!r.is_open()){
        error = "could not open " + path;
        return false;
    }

    LocateScan local;
    ItchMessage m;

    while(r.next(m)){
        ++local.messagesRead;

        if(m.type == 'R'){
            // 11 header bytes plus the 8-byte symbol.
            if(m.length < 19){
                error = "Stock Directory message too short at byte offset "
                      + std::to_string(m.offset);
                return false;
            }

            std::string sym = trimSymbol(m.msg + 11);

            auto it = out.find(m.locate);
            if(it != out.end()){
                ++local.duplicateLocates;
                it->second = std::move(sym);        // last announcement wins
            } else {
                out.emplace(m.locate, std::move(sym));
            }
            continue;
        }

        if(stop && isOrderBookType(m.type)){
            local.stoppedEarly = true;
            break;
        }
    }

    local.bytesRead = r.bytesConsumed();
    local.directoryEntries = out.size();
    if(scan) *scan = local;

    
    if(!local.stoppedEarly && r.termination() != ItchReader::Termination::CleanEOF){
        error = r.cerror();
        return false;
    }

    if(out.empty()){
        error = "no Stock Directory messages found in " + path;
        return false;
    }

    return true;

}

optional<uint16_t> findLocate(const LocateMap& m, string_view symbol){
    for(const auto& [k, v] : m){
        if(v == symbol){
            return k;
        }
    }

    return nullopt;
}

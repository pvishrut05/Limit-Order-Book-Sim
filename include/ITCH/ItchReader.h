#ifndef ITCHREADER_H
#define ITCHREADER_H


#include <string>
#include <cstdint>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cstring>
#include <utility>

#include "ItchMessage.h"
using namespace std;

class ItchReader{
public:
    enum class Termination { Running, CleanEOF, TrailingBytes, TruncatedBody };
                                                        //1u is unsigned 2, doing << by 20 is basically 2^20
    explicit ItchReader(const string& filename, size_t bytes = 1u << 20){

        ifstream file(filename, std::ios::binary);

    // if(!isOpen()){
    //     error = "Failed to open file name: ";
        
    // }
    }

    bool next(ItchMessage& out);

    Termination termination() const{
        return termStatus;
    }

    size_t trailingBytes() const{
        return trailingB;
    }

    uint64_t bytesConsumed() const{
        return bytesConsed;
    }
    
    uint64_t messagesSeen() const{
        return msgSeen;
    }
    
    bool isOpen() const{
        return filename.is_open();
    }



private:
    void refill();
    size_t available(size_t want);
    void stop(Termination t, string y, uint64_t at);



    std::vector<uint8_t> buf_;
    size_t pos = 0;
    size_t end = 0;
    ifstream filename;
    bool fileExhausted = false;

    uint64_t bytesConsed = 0;
    uint64_t msgSeen  = 0;
    Termination termStatus = Termination::Running;
    size_t trailingB = 0;
    uint64_t lenMismatch = 0;
    uint64_t errorOffset = 0;
    string error;

};



#endif
#include "../../include/ITCH/ItchReader.h"
#include "../../include/ITCH/be.h"

#include <iostream>
#include <fstream>


namespace{

constexpr size_t maxWin = maxItchMesLen + 2;
constexpr size_t minWin = 11;

}


ItchReader::ItchReader(const string& path, size_t bytes) 
:buff(max(bytes, maxWin)), filename(path, ios::binary){


    if(!filename.is_open()){
        stop(Termination::OpenFailed, "could not open" + path, 0);
    }
}

void ItchReader::refill(){
    const size_t r = end - pos;

    if(r > 0 && pos > 0){
        memmove(buff.data(), buff.data() + pos, r);
    }
    pos = 0;
    end = r;

    filename.read(reinterpret_cast<char*>(buff.data() + end), static_cast<streamsize>(buff.size() - end));
    const streamsize gcount = filename.gcount();

    if(gcount <= 0) {fileExhausted = true; return;}
    end += static_cast<size_t>(gcount);
    if(filename.eof()) fileExhausted = true;

}

size_t ItchReader::available(size_t w){
    if(end - pos < w && !fileExhausted) refill();
    return end - pos;
}

void ItchReader::stop(Termination t, string y, uint64_t at){
    termStatus = t;
    error = std::move(y);
    errorOffset = at;
}

bool ItchReader::next(ItchMessage& out){
    if(termStatus != Termination::Running) return false;

    const size_t avail = available(maxWin);
    if(avail == 0){
        termStatus = Termination::CleanEOF;
        return false;
    }

    if(avail < 2){
        trailingB = avail;
        stop(Termination::TrailingBytes, "file ends with " 
            + to_string(avail) + 
            " bytes where a length prefix should be", 
            bytesConsed);
        return false;
    }

    const uint64_t off = bytesConsed;
    const uint16_t len = be16(buff.data() + pos);

    if(len < minWin || len > maxWin){
        stop(Termination::BadFraming,
        "implausible length prefix " + to_string(len) 
        + " expected inbetween " + to_string(minWin) 
        + " to " + to_string(maxWin), off);

        return false;
    }

    if(avail - 2 < len){
        trailingB = avail;
        stop(Termination::TruncatedBody,
             "length prefix says " + std::to_string(len) + " but only " +
             std::to_string(avail - 2) + " body byte(s) remain",
             off);
        return false;
    }

    
    //
    //
    //This is the main logic of next;
    //
    //
    const uint8_t* ptr = buff.data() + pos + 2;

    if(!itchLengthOk(ptr[0], len)) ++lenMismatch;
    out.type = ptr[0];
    out.locate = be16(ptr + 1);
    out.timestamp = be48(ptr+5);
    out.msg = ptr;
    out.length = len;
    out.offset = off;

    pos += 2u + len;
    bytesConsed += 2u + len;
    ++msgSeen;
    return true;
}

const char* ItchReader::termination_io(Termination t){
    switch(t){
        case Termination::Running : return "Running";
        case Termination::CleanEOF:      return "CleanEof";
        case Termination::TrailingBytes: return "TrailingBytes";
        case Termination::TruncatedBody: return "TruncatedBody";
        case Termination::BadFraming:    return "BadFraming";
        case Termination::OpenFailed:    return "OpenFailed";
    } 

    return "unknown";

}
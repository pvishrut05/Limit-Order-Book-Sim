#include "../../include/ITCH/ItchReader.h"
#include "../../include/ITCH/be.h"

#include <iostream>
#include <fstream>


namespace{

constexpr size_t maxWin = maxItchMesLen;
constexpr size_t minWin = 11;

}


ItchReader::ItchReader(const string& path, size_t bytes = 1u << 20) 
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
    error = move(y);
    errorOffset = at;
}




bool next(ItchMessage& out){

}
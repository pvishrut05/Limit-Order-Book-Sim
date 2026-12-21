#include "../../include/ITCH/ItchReader.h"
#include "../../include/ITCH/be.h"

#include <iostream>
#include <fstream>


namespace{

constexpr size_t maxWin = maxItchMesLen;
constexpr size_t minWin = 11;

}


ItchReader::ItchReader(const string& path, size_t bytes = 1u << 20) 
:buf_(max(bytes, maxWin)), filename(path, ios::binary){


    if(!filename.is_open()){
        stop(Termination::OpenFailed, "could not open" + path, 0);
    }
}



bool next(ItchMessage& out){

}
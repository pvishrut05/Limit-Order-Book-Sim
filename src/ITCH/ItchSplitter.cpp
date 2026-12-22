#include "../../include/ITCH/ItchSplitter.h"
#include "../../include/ITCH/ItchReader.h"

bool split_by_locate(const std::string& in_path,
    const std::string& out_path, uint16_t locate, 
    ItchSplitter& out, std::string& error){

    ItchReader r(in_path);
    if(!r.is_open()){
        error = "Path could not be opened in split_by_locate: " + in_path;
        return false;
    }

    ofstream o(out_path, ios::binary | ios::trunc);
    if(!o.is_open()){
        error = "Out path couldn't be opened in split_by_locate: " + out_path;
        return false;
    }

    uint8_t pre[2];
    ItchMessage m;

    while(r.next(m)){

        const bool sys = (m.type == 'S' || m.type == 'R');
        const bool loc = (m.locate == locate);

        if(!sys && !loc) continue;

        pre[0] = static_cast<uint8_t>(m.length >> 8); //changing into big endian thats why >> rather than << 
        pre[1] = static_cast<uint8_t>(m.length);

        o.write(reinterpret_cast<const char*>(pre), 2);
        o.write(reinterpret_cast<const char*>(m.msg), m.length);

        if(sys) ++out.system_kept;
        else ++out.locate_kept;

        ++out.messages_kept;
        out.bytes_written += 2u + m.length;
    }

    o.flush(); 
    if(!o){
        error = "writing failed in split_by_locate: " + out_path;
        return false;

    }

    o.close();
    if(r.termination() != ItchReader::Termination::CleanEOF){
        error = r.cerror();
        return false;
    } 
    

    return true;
}
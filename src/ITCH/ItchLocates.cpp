#include "../../include/ITCH/ItchLocates.h"
#include "../../include/ITCH/be.h"


string trimSymbol(const uint8_t* p){
   

    string ticker(reinterpret_cast<const char*>(p), 8);

    return ticker.substr(0, ticker.find(' '));

}

//using LocateMap = std::unordered_map<uint16_t, std::string>;
//uint16_t is the locate, the number and the string is the letter itself.
bool buildLocateMap(const string& path, LocateMap& out, string& error){

    ifstream file(path, std::ios::binary);

    if(!file.is_open()){
        error = "Failed to open file name: " + path;
        return false;
    }

    constexpr size_t chunkSize = 1024*1024; // this is the MB
    vector<uint8_t> buffer(chunkSize);
    size_t leftover = 0;

    while(file){
        file.read(reinterpret_cast<char*>(buffer.data() + leftover), chunkSize - leftover);
        streamsize bytesRead = file.gcount();

        if(bytesRead == 0 && leftover == 0){
            break;
        }

        size_t validBytes = leftover + static_cast<size_t>(bytesRead);
        const uint8_t* ptr = buffer.data();
        const uint8_t* end = ptr + validBytes;

        while(true){
            if (ptr + 2 > end){
                break;
            }

            uint16_t msgLen = be16(ptr);

            if(ptr + 2 + msgLen > end){
                if(file.eof()){
                    error = "Truncated message at end of file";
                    return false;
                }
                break;
            }
            ptr += 2;
            if(msgLen == 39 && ptr[0] == 'R'){
           
                uint16_t locate = be16(ptr + 1);
              

                string ticker = trimSymbol(ptr+11);

                out[locate] = std::move(ticker);
            }
            if((msgLen == 36 && ptr[0] == 'A') || (msgLen == 40 && ptr[0] == 'F') || (msgLen == 44 && ptr[0] == 'P')){
                return true;
            }


            ptr += msgLen;
        }

        leftover = static_cast<size_t>(end - ptr);
        if(leftover > 0) memmove(buffer.data(), ptr, leftover);
    }

    if(file.bad()){
        error = "input /output error";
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

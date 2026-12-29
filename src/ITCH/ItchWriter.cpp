#include "../../include/ITCH/ItchWriter.h"
#include "../../include/NormalizedMessage.h"


ReplayWriter::ReplayWriter(const string& msgPath, const string& bookPath, int lvl): msg_(msgPath, ios::trunc), book_(bookPath, ios::trunc), lvls(lvl){

    if(!is_open()) return;

    msg_ << "time,type,id,new_id,size,price,direction,exec_price\n";

    book_ << "time";
    for(int i = 1; i <= lvls; ++i){
        book_ << ',' << i << "_ask_price"
              << ',' << i << "_ask_vol"
              << ',' << i << "_bid_price"
              << ',' << i << "_bid_vol";
    }
    book_ << '\n';

}

string secNs(uint64_t ns){
    char buf[32];
    std::snprintf(buf, sizeof buf, "%llu.%09llu",
                  static_cast<unsigned long long>(ns / 1000000000ull),
                  static_cast<unsigned long long>(ns % 1000000000ull));
    return buf;
}

void ReplayWriter::writeMessage(uint64_t ts_ns, uint8_t type, 
    uint64_t id, uint64_t new_id, uint64_t size,
    int64_t price, int8_t direction, int64_t exec_price){
    

        msg_ << secNs(ts_ns) << ','
         << static_cast<int>(type) << ','
         << id << ','
         << new_id << ','
         << size << ',';

    
    if(price != PRICE_ABSENT) msg_ << price;
    msg_ << ',';

    msg_ << static_cast<int>(direction) << ','
         << exec_price << '\n';

    ++rows_;
}


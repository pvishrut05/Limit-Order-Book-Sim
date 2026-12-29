#include "../../include/ITCH/ItchWriter.h"
#include "../../include/NormalizedMessage.h"


ReplayWriter::ReplayWriter(const string& msgPath, const string& bookPath, int lvl): msg_(msgPath, ios::trunc), book_(bookPath, ios::trunc), lvls(lvl){

    if(!is_open()) return;

    msg_ << "time,type,id,new_id,size,price,direction,exec_price\n";

    book_ << "time";
    for(int i = 1; i <= levels_; ++i){
        book_ << ',' << i << "_ask_price"
              << ',' << i << "_ask_vol"
              << ',' << i << "_bid_price"
              << ',' << i << "_bid_vol";
    }
    book_ << '\n';

}


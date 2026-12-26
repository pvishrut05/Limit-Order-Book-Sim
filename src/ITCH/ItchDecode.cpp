#include "../../include/ITCH/ItchDecode.h"



bool decodeItch(const ItchMessage& im, NormalizedMessage& nm){

    switch (im.type){
        case 'S':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.order_id = 0;
            nm.price = 0;
            nm.side = 0;
            nm.size = 0;
            nm.timestamp_ns = im.timestamp;
            nm.type = 0;
            return false;
        // case 'R':
        //     nm.exec_price = 0;
        //     nm.new_order_id = 0;
        //     nm.order_id = 0;
        //     nm.price = 0;
        //     nm.side = 0;
        //     nm.size = 0;
        //     nm.timestamp_ns = im.timestamp;
        //     nm.type = im.type;
        //     return false;
        // case 'B':
        //     nm.exec_price = 0;
        //     nm.new_order_id = 0;
        //     nm.order_id = 0;
        //     nm.price = 0;
        //     nm.side = 0;
        //     nm.size = 0;
        //     nm.timestamp_ns = im.timestamp;
        //     nm.type = im.type;
        //     return false;
        default:
            return false;
    }

}

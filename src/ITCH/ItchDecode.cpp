#include "../../include/ITCH/ItchDecode.h"
#include <cassert>


bool decodeItch(const ItchMessage& im, NormalizedMessage& nm){

    nm = NormalizedMessage{};
    nm.timestamp_ns = im.timestamp;

    assert((!itchTypeKnown(im.type) || im.length == kItchMsgLen[im.type])
           && "message length disagrees with the table for its type");


    switch (im.type){
        case 'S':
        case 'R':
        case 'B':
            return false;

        case 'A': case 'F':
            nm.type = 1;
            nm.order_id = be64(im.msg+11);
            if(static_cast<uint8_t>(*(im.msg+19)) == 'S'){
                nm.side = -1;
            }else if(static_cast<uint8_t>(*(im.msg+19)) == 'B'){
                nm.side = 1; 
            }
            else assert(false && "add order has no valid buy/sell indicator");
            nm.size = be32(im.msg+20);
            nm.price = be32(im.msg+32);
            return true;

        case 'X':
            nm.type = 2;
            nm.order_id = be64(im.msg+11);
            nm.side = SIDE_ABSENT;
            nm.size = be32(im.msg+19);
            nm.price = PRICE_ABSENT;

            return true;

        case 'D':
            nm.type = 3;
            nm.order_id = be64(im.msg+11);
            nm.side = SIDE_ABSENT;
            nm.price = PRICE_ABSENT;
            nm.size = 0;

            return true;

        case 'E':
            nm.type = 4;
            nm.order_id = be64(im.msg+11);
            nm.size = be32(im.msg+19);
            nm.side = SIDE_ABSENT;
            nm.price = PRICE_ABSENT;

            return true;

        case 'C':
            nm.exec_price = be32(im.msg+32);
            nm.type = 4;
            nm.order_id = be64(im.msg+11);
            nm.size = be32(im.msg+19);
            nm.price = PRICE_ABSENT;
            nm.side = SIDE_ABSENT;
            
            return true;


        case 'P':
            nm.type = 5;
            nm.order_id = be64(im.msg + 11);
            if (im.msg[19] == 'S') nm.side =  -1;
            else if (im.msg[19] == 'B') nm.side =   1;
            else assert(false && "hidden trade has no valid buy/sell indicator");
            nm.size = be32(im.msg + 20);
            nm.price = be32(im.msg + 32);
            return true; 

        case 'Q':
            nm.type  = 6;
            nm.size  = be64(im.msg + 11);
            nm.price = be32(im.msg + 27);
            nm.side  = SIDE_ABSENT;

            return true;

        case 'H':
            nm.type = 7;
            switch (im.msg[19]){
                case 'H': nm.price = STATE_HALTED;  break;
                case 'P': nm.price = STATE_PAUSED;  break;
                case 'Q': nm.price = STATE_QUOTE;   break;
                case 'T': nm.price = STATE_TRADING; break;
                default: assert(false && "unknown trading state code"); break;
            }
            nm.side = -1;
            

            return true;
        case 'U':
            nm.type = 8;
            nm.order_id = be64(im.msg+11); 
            nm.new_order_id = be64(im.msg+19);
            nm.size = be32(im.msg+27);
            nm.price = be32(im.msg+31);
            nm.side = SIDE_ABSENT;

            return true;

        default:
            return false;
    }

}

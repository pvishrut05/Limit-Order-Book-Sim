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

        case 'R':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.order_id = 0;
            nm.price = 0;
            nm.side = 0;
            nm.size = 0;
            nm.timestamp_ns = im.timestamp;
            nm.type = 0;
            return false;

        case 'B':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.order_id = 0;
            nm.price = 0;
            nm.side = 0;
            nm.size = 0;
            nm.timestamp_ns = im.timestamp;
            nm.type = 0;
            return false;

        case 'A': case 'F':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.type = im.type;
            nm.timestamp_ns = im.timestamp;
            nm.order_id = be64(im.msg+11);
            if(static_cast<uint8_t>(*(im.msg+19)) == 'S'){
                nm.side = -1;
            }else if(static_cast<uint8_t>(*(im.msg+19)) == 'B'){
                nm.side = 1; 
            }
            nm.size = be32(im.msg+20);
            nm.price = be32(im.msg+32);
            return true;

        case 'X':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.type = im.type;
            nm.timestamp_ns = im.timestamp;
            nm.order_id = be64(im.msg+11);
            nm.side = SIDE_ABSENT;
            nm.size = be32(im.msg+19);
            nm.price = PRICE_ABSENT;

            return true;

        case 'D':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.type = im.type;
            nm.timestamp_ns = im.timestamp;
            nm.order_id = be64(im.msg+11);
            nm.side = SIDE_ABSENT;
            nm.price = PRICE_ABSENT;
            nm.size = 0;

            return true;

        case 'E':
            nm.exec_price = 0;
            nm.new_order_id = 0;
            nm.type = im.type;
            nm.timestamp_ns = im.timestamp;
            nm.order_id = be64(im.msg+11);
            nm.size = be32(im.msg+19);
            nm.side = SIDE_ABSENT;
            nm.price = PRICE_ABSENT;

            return true;

        case 'C':
            nm.exec_price = be32(im.msg+32);
            nm.new_order_id = 0;
            nm.type = im.type;
            nm.timestamp_ns = im.timestamp;
            nm.order_id = be64(im.msg+11);
            nm.size = be32(im.msg+19);
            nm.price = PRICE_ABSENT;
            nm.side = SIDE_ABSENT;
            
            return true;

        case 'U':
            nm.exec_price = 0;
            nm.type = im.type;
            nm.timestamp_ns = im.timestamp;
            nm.order_id = be64(im.msg+11); 
            nm.new_order_id = be64(im.msg+19);
            nm.size = be32(im.msg+27);
            nm.price = be32(im.msg+31);

            return true;

        default:
            return false;
    }

}

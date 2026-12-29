#include "../../include/ITCH/ItchReplay.h"
#include "../../include/ITCH/ItchDecode.h"
#include "../../include/Apply.h"
// #include "../../include/MsgType.h"

#include <string>

bool itchReplay(const std::string& path, OrderBook& book, ReplayStats& stats,
                std::string& err, int levels, ReplayWriter* writer){

    ItchReader r(path);
    if(!r.is_open()){
        err = "could not open " + path;
        stats.termination = r.termination();
        return false;
    }

    ItchMessage m;

    while(r.next(m)){
        ++stats.messages;

        // Sample the book at the phase boundaries, before applying anything
        // else at that timestamp.
        if(m.type == 'S' && m.length > 11){
            switch(static_cast<char>(m.msg[11])){
                case 'Q': stats.live_at_open  = book.live_orders(); break;
                case 'M': stats.live_at_close = book.live_orders(); break;
                default: break;
            }
        }

        //main logic of calling apply()

        NormalizedMessage nm{};
        if(!decodeItch(m, nm)){
            ++stats.skipped;
            continue;
        }

        // apply() raw-casts into MsgType, values between 1-8.
        if(nm.type < 1 || nm.type > 8){
            err = "decoder produced normalized type " + std::to_string(nm.type)
                + " at byte offset " + std::to_string(m.offset);
            return false;
        }
        ++stats.byNormType[nm.type];

        uint64_t outSize  = nm.size;
        int64_t  outPrice = nm.price;
        int8_t   outDir   = nm.side;

        if(nm.type == 2 || nm.type == 3 || nm.type == 4 || nm.type == 8){
            RestingOrder ro;
            if(book.lookUp(nm.order_id, ro)){
                if(outPrice == PRICE_ABSENT) outPrice = ro.price_e4;
                if(outDir   == SIDE_ABSENT)  outDir   = ro.side;
                if(nm.type == 3) outSize  = ro.size;
            }
        }

        if(nm.type == 5 || nm.type == 6 || nm.type == 7) ++stats.noop;
        else        ++stats.applied;

        apply(book, nm);

        //i am skipping trading halts or type 7 because the reference doesn't handle that
        if(writer && nm.type != 7){
            writer->writeMessage(nm.timestamp_ns, nm.type,
                nm.order_id, nm.new_order_id,
                outSize, outPrice, outDir, nm.exec_price);
            writer->writeBook(nm.timestamp_ns, book.top(levels));
        }
    }

    stats.bytesConsumed = r.bytesConsumed();
    stats.termination = r.termination();
    stats.live_at_end = book.live_orders();
    stats.peak_live = book.peak_live_orders();
    stats.shares_added = book.shares_added();
    stats.shares_removed = book.shares_removed();
    stats.level_shares = book.level_shares();
    stats.order_shares = book.order_shares();
    stats.unknown_id_hits = book.unknown_id_hits();
    stats.final_book = book.top(levels);

    if(stats.termination != ItchReader::Termination::CleanEOF){
        err = r.cerror();
        return false;
    }

    return true;
}

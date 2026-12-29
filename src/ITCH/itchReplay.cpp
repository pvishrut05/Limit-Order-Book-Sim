#include "../../include/ITCH/ItchReplay.h"
#include "../../include/ITCH/ItchDecode.h"
#include "../../include/Apply.h"
// #include "../../include/MsgType.h"

#include <string>

bool itchReplay(const std::string& path, OrderBook& book, ReplayStats& stats,
                std::string& err, int levels){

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
        if(nm.type == 5 || nm.type == 6 || nm.type == 7) ++stats.noop;
        else ++stats.applied;

        apply(book, nm);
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
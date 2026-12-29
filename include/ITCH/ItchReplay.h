#ifndef ITCHREPLAY_H
#define ITCHREPLAY_H

#include "ItchReader.h"
#include "../OrderBook.h"
#include "../TopOfBook.h"
#include "ItchWriter.h"

#include <cstdint>
#include <string>



struct ReplayStats {

    uint64_t messages       = 0;
    uint64_t skipped        = 0;      
    uint64_t applied        = 0;      //book mutator
    uint64_t noop           = 0;      // types 5, 6, 7
    uint64_t byNormType[9]  = {};
    uint64_t bytesConsumed  = 0;
    ItchReader::Termination termination = ItchReader::Termination::Running;
    uint64_t live_at_open   = 0;      
    uint64_t live_at_close  = 0;      
    uint64_t live_at_end    = 0;
    uint64_t peak_live      = 0;
    uint64_t shares_added   = 0;
    uint64_t shares_removed = 0;
    uint64_t level_shares   = 0;
    uint64_t order_shares   = 0;
    uint64_t unknown_id_hits = 0;
    TopOfBook final_book{};

};

bool itchReplay(const std::string& path, OrderBook& book, ReplayStats& stats,
                std::string& err, int levels = 10, ReplayWriter* writer = nullptr);

#endif
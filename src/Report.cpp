#include "Report.h"
#include "MsgType.h"
#include <ostream>
#include <iomanip>
#include <unordered_set>
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdio>


// ---------------------------------------------------------------- ITCH scan

namespace {

const char* itchTypeName(uint8_t t){
    switch(t){
        case 'S': return "System Event";
        case 'R': return "Stock Directory";
        case 'H': return "Stock Trading Action";
        case 'h': return "Operational Halt";
        case 'Y': return "Reg SHO Restriction";
        case 'L': return "Market Participant Position";
        case 'A': return "Add Order";
        case 'F': return "Add Order with MPID";
        case 'E': return "Order Executed";
        case 'C': return "Order Executed with Price";
        case 'X': return "Order Cancel (partial)";
        case 'D': return "Order Delete (full)";
        case 'U': return "Order Replace";
        case 'P': return "Trade, non-displayable";
        case 'Q': return "Cross Trade";
        case 'B': return "Broken Trade";
        case 'I': return "Net Order Imbalance";
        case 'N': return "Retail Price Improvement";
        case 'V': return "MWCB Decline Level";
        case 'W': return "MWCB Status";
        case 'K': return "IPO Quoting Period";
        case 'J': return "LULD Auction Collar";
        case 'O': return "Direct Listing Capital Raise";
        default:  return "(unlisted)";
    }
}

const char* systemEventName(char c){
    switch(c){
        case 'O': return "start of messages";
        case 'S': return "start of system hours";
        case 'Q': return "start of market hours";
        case 'M': return "end of market hours";
        case 'E': return "end of system hours";
        case 'C': return "end of messages";
        default:  return "(unknown code)";
    }
}

const char* flag(bool ok){ return ok ? "OK" : "FAIL"; }

} // namespace


std::string hhmmss(uint64_t ns){
    const unsigned long long s = ns / 1000000000ull;
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02llu:%02llu:%02llu",
                  s / 3600, (s / 60) % 60, s % 60);
    return buf;
}

std::string secondsNs(uint64_t ns){
    char buf[32];
    std::snprintf(buf, sizeof buf, "%llu.%09llu",
                  static_cast<unsigned long long>(ns / 1000000000ull),
                  static_cast<unsigned long long>(ns % 1000000000ull));
    return buf;
}

void print_scan_summary(ostream& os, const ScanStats& s, uint64_t fileBytes){
    const bool eofOk   = (s.termination == ItchReader::Termination::CleanEOF);
    const bool bytesOk = (fileBytes != 0 && s.bytesConsumed == fileBytes);

    os << "\n=== ITCH scan summary ===\n";
    os << "  messages           " << s.messages << '\n';

    os << "  bytes consumed     " << s.bytesConsumed;
    if(fileBytes) cout << " of " << fileBytes;
    os << "   [" << flag(bytesOk) << "]\n";

    os << "  termination        " << ItchReader::termination_io(s.termination)
         << "   [" << flag(eofOk) << "]\n";

    if(s.trailingBytes)
        os << "  trailing bytes     " << s.trailingBytes << '\n';

    os << "  first timestamp    " << hhmmss(s.firstTsNs)
         << "  (" << secondsNs(s.firstTsNs) << ")\n";
    os << "  last timestamp     " << hhmmss(s.lastTsNs)
         << "  (" << secondsNs(s.lastTsNs) << ")\n";

    os << "  ts regressions     " << s.tsRegressions
         << "   [" << flag(s.tsRegressions == 0) << "]\n";
    os << "  length mismatches  " << s.lengthMismatches
         << "   [" << flag(s.lengthMismatches == 0) << "]\n";
    os << "  unknown types      " << s.unknownTypes
         << "   [" << flag(s.unknownTypes == 0) << "]\n";
    os << "  system events      " << s.systemEvents.size()
         << "   [" << flag(s.systemEvents.size() == 6) << "]\n";
}

void print_type_histogram(ostream& os, const ScanStats& s){
    os << "\n=== message types ===\n";
    for(int t = 0; t < 256; ++t){
        if(s.byType[t] == 0) continue;

        const double pct = s.messages
            ? 100.0 * static_cast<double>(s.byType[t])
                    / static_cast<double>(s.messages)
            : 0.0;

        const char c = (t >= 32 && t < 127) ? static_cast<char>(t) : '.';

        os << "  " << c << "  "
             << std::left  << std::setw(30) << itchTypeName(static_cast<uint8_t>(t))
             << std::right << std::setw(13) << s.byType[t]
             << std::setw(9) << std::fixed << std::setprecision(2) << pct << "%\n";
        os.unsetf(std::ios::fixed);
    }
}

void print_system_events(ostream& os, const ScanStats& s){
    os << "\n=== system events ===\n";

    std::string codes;
    for(const SystemEvent& e : s.systemEvents){
        codes.push_back(e.code);
        os << "  " << e.code << "  " << hhmmss(e.timestamp_ns)
             << "  " << systemEventName(e.code) << '\n';
    }
    if(s.systemEvents.empty()) cout << "  (none)\n";

    const bool ok = (codes == "OSQMEC");
    os << "  sequence \"" << codes << "\" expected \"OSQMEC\"   ["
         << flag(ok) << "]\n";
}


//ITCH MP2

void print_locate_summary(ostream& os, const LocateMap& m, const LocateScan& scan, string_view sym, optional<uint16_t> locate){
    os << "\n=== stock directory ===\n";
    os << "  directory entries  " << scan.directoryEntries << '\n';
    os << "  messages read      " << scan.messagesRead << '\n';
    os << "  bytes read         " << scan.bytesRead << '\n';
    os << "  stopped early      " << (scan.stoppedEarly ? "yes" : "no")
       << (scan.stoppedEarly ? "  (broke at the first order-book message)"
                              : "  (walked to EOF)") << '\n';
    if(scan.duplicateLocates)
        os << "  duplicate locates  " << scan.duplicateLocates << '\n';

    // A handful of entries, so a wrong symbol offset is obvious on sight.
    os << "  sample entries\n";
    int shown = 0;
    for(const auto& [code, sym] : m){
        if(shown++ >= 6) break;
        os << "      " << code << "  \"" << sym << "\"\n";
    }

    os << "  requested symbol   \"" << sym << "\"  ->  ";
    if(locate) os << *locate << "   [OK]\n";
    else       os << "not in this venue's directory   [FAIL]\n";
}

//ITCH MP3

const char* normTypeName(int t){
    switch(t){
        case 0: return "no normalized message";
        case 1: return "new limit order";
        case 2: return "partial cancel";
        case 3: return "full delete";
        case 4: return "visible execution";
        case 5: return "hidden execution";
        case 6: return "cross";
        case 7: return "trading action";
        case 8: return "replace";
        default: return "(out of range)";
    }
}

void print_normalized_histogram(ostream& os, const ScanStats& s){

    // What each normalized type must equal, derived from the raw histogram
    // collected on the same walk. No external reference, no hardcoded numbers.
    uint64_t expect[9] = {};
    expect[1] = s.byType['A'] + s.byType['F'];
    expect[2] = s.byType['X'];
    expect[3] = s.byType['D'];
    expect[4] = s.byType['E'] + s.byType['C'];
    expect[5] = s.byType['P'];
    expect[6] = s.byType['Q'];
    expect[7] = s.byType['H'];
    expect[8] = s.byType['U'];

    uint64_t mapped = 0;
    for(int t = 1; t <= 8; ++t) mapped += expect[t];
    expect[0] = (s.messages >= mapped) ? s.messages - mapped : 0;

    const auto savedFlags = os.flags();

    os << "\n=== normalized types ===\n";

    bool allOk = true;
    for(int t = 1; t <= 8; ++t){
        const bool ok = (s.byNormType[t] == expect[t]);
        allOk = allOk && ok;
        os << "  " << t << "  "
           << std::left  << std::setw(24) << normTypeName(t)
           << std::right << std::setw(13) << s.byNormType[t]
           << "   expected " << std::setw(13) << expect[t]
           << "   [" << (ok ? "OK" : "FAIL") << "]\n";
    }

    const bool zeroOk = (s.byNormType[0] == expect[0]);
    allOk = allOk && zeroOk;
    os << "  -  "
       << std::left  << std::setw(24) << normTypeName(0)
       << std::right << std::setw(13) << s.byNormType[0]
       << "   expected " << std::setw(13) << expect[0]
       << "   [" << (zeroOk ? "OK" : "FAIL") << "]\n";

    uint64_t total = 0;
    for(int t = 0; t <= 8; ++t) total += s.byNormType[t];
    const bool totalOk = (total == s.messages);
    allOk = allOk && totalOk;

    os << "     "
       << std::left  << std::setw(24) << "total"
       << std::right << std::setw(13) << total
       << "   messages  " << std::setw(13) << s.messages
       << "   [" << (totalOk ? "OK" : "FAIL") << "]\n";

    os << "  mapping " << (allOk
        ? "agrees with the raw type histogram\n"
        : "DISAGREES with the raw type histogram -- see the FAIL lines\n");

    os.flags(savedFlags);
}



//MP4

void print_replay(ostream& os, const ReplayStats& s, int lvls){

    const uint64_t net      = s.shares_added - s.shares_removed;
    const bool levelsOk     = (net == s.level_shares);
    const bool ordersOk     = (net == s.order_shares);
    const bool eofOk        = (s.termination == ItchReader::Termination::CleanEOF);
    const bool unknownOk    = (s.unknown_id_hits == 0);

    os << "\n=== replay ===\n";
    os << "  messages           " << s.messages << '\n';
    os << "  applied to book    " << s.applied << '\n';
    os << "  no-ops (5,6,7)     " << s.noop << '\n';
    os << "  skipped (S,R,B,..) " << s.skipped << '\n';
    os << "  termination        " << ItchReader::termination_io(s.termination)
       << "   [" << (eofOk ? "OK" : "FAIL") << "]\n";
    os << "  unknown references " << s.unknown_id_hits
       << "   [" << (unknownOk ? "OK" : "FAIL") << "]\n";

    os << "\n=== order population ===\n";
    os << "  live at open (Q)   " << s.live_at_open << '\n';
    os << "  live at close (M)  " << s.live_at_close << '\n';
    os << "  live at end        " << s.live_at_end << '\n';
    os << "  peak concurrent    " << s.peak_live << '\n';

    os << "\n=== share conservation ===\n";
    os << "  shares added       " << s.shares_added << '\n';
    os << "  shares removed     " << s.shares_removed << '\n';
    os << "  net (add - remove) " << net << '\n';
    os << "  sum of levels      " << s.level_shares
       << "   [" << (levelsOk ? "OK" : "FAIL") << "]\n";
    os << "  sum of orders      " << s.order_shares
       << "   [" << (ordersOk ? "OK" : "FAIL") << "]\n";

    if(!levelsOk && ordersOk)
        os << "  -> the price levels disagree; suspect remove_from_level\n";
    if(levelsOk && !ordersOk)
        os << "  -> the order records disagree; suspect a mutator's size math\n";
    if(!levelsOk && !ordersOk)
        os << "  -> both disagree; suspect the add path or double counting\n";

    os << "\n=== final book, top " << lvls << " ===\n";
    os << "  lvl           ask        sz           bid        sz\n";
    const int n = std::max<int>(s.final_book.n_ask, s.final_book.n_bid);
    for(int i = 0; i < n && i < lvls; ++i){
        os << "  " << std::setw(3) << (i + 1) << "  ";
        if(i < s.final_book.n_ask)
            os << std::setw(12) << s.final_book.ask[i].price
               << std::setw(10) << s.final_book.ask[i].size;
        else
            os << std::setw(12) << "-" << std::setw(10) << "-";
        if(i < s.final_book.n_bid)
            os << std::setw(14) << s.final_book.bid[i].price
               << std::setw(10) << s.final_book.bid[i].size;
        else
            os << std::setw(14) << "-" << std::setw(10) << "-";
        os << '\n';
    }
    if(n == 0) os << "  (book empty at end of day)\n";
}


//void print_mismatch(ostream& os, NormalizedMessage& nm, DiffResult& d, TopOfBook& mine, TopOfBook& ref, int lvl); 

// std::string hhmmss(uint64_t ts_ns) {
//     uint64_t s = ts_ns / 1'000'000'000ULL;
//     char buf[16];
//     std::snprintf(buf, sizeof buf, "%02llu:%02llu:%02llu",
//                   static_cast<unsigned long long>(s / 3600),
//                   static_cast<unsigned long long>((s / 60) % 60),
//                   static_cast<unsigned long long>(s % 60));
//     return buf;
// }

std::string dollars(int64_t ticks) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", static_cast<double>(ticks) / 10000.0);
    return buf;
}

void print_side_by_side(std::ostream& os, const TopOfBook& mine,
                        const TopOfBook& ref, int levels) {
    os << "\n         " << std::setw(28) << "MINE"
       << "   |   " << std::setw(28) << "REFERENCE" << "\n";
    os << "  lvl  " << std::setw(12) << "ask" << std::setw(8) << "sz"
       << std::setw(12) << "bid" << std::setw(8) << "sz"
       << "  | " << std::setw(12) << "ask" << std::setw(8) << "sz"
       << std::setw(12) << "bid" << std::setw(8) << "sz" << "\n";

    for (int i = 0; i < levels; ++i) {
        os << "  " << std::setw(3) << (i + 1) << "  ";
        auto cell = [&](const TopOfBook& b) {
            if (i < b.n_ask)
                os << std::setw(12) << (b.ask[i].price)
                   << std::setw(8)  << b.ask[i].size;
            else
                os << std::setw(12) << "--" << std::setw(8) << "--";
            
            if (i < b.n_bid)
                os << std::setw(12) << (b.bid[i].price)
                   << std::setw(8)  << b.bid[i].size;
            else
                os << std::setw(12) << "--" << std::setw(8) << "--";
            
        };
        cell(mine);
        os << "  | ";
        cell(ref);
        os << "\n";
    }
    os << "  n_ask " << static_cast<int>(mine.n_ask)
       << " n_bid " << static_cast<int>(mine.n_bid)
       << "   |   n_ask " << static_cast<int>(ref.n_ask)
       << " n_bid " << static_cast<int>(ref.n_bid) << "\n";
}


void print_histogram(ostream& os, vector<NormalizedMessage>& msgs, size_t ref_row){
    size_t counts[8] = {};
    int64_t min_px = std::numeric_limits<int64_t>::max();
    int64_t max_px = std::numeric_limits<int64_t>::min();
    std::unordered_set<uint64_t> add_ids;

    for (const NormalizedMessage& m : msgs) {
        if (m.type >= 1 && m.type <= 7) ++counts[m.type];
        if (m.price > 0) {
            min_px = std::min(min_px, m.price);
            max_px = std::max(max_px, m.price);
        }
        if (static_cast<MsgType>(m.type) == MsgType::New) add_ids.insert(m.order_id);
    }

    os << "=== load summary ===\n";
    os << "  messages        " << msgs.size() << "\n";
    os << "  reference rows  " << ref_row
       << (msgs.size() == ref_row ? "  (match)\n" : "  *** MISMATCH ***\n");

    if (!msgs.empty()) {
        os << "  first ts        " << hhmmss(msgs.front().timestamp_ns) << "\n";
        os << "  last ts         " << hhmmss(msgs.back().timestamp_ns)  << "\n";
        os << "  price range     $" << dollars(min_px)
           << " .. $" << dollars(max_px) << "\n";
    }
    os << "  distinct add ids " << add_ids.size() << "\n";

    os << "\n=== message types ===\n";
    for (int t = 1; t <= 7; ++t) {
        double pct = msgs.empty() ? 0.0
                   : 100.0 * static_cast<double>(counts[t]) / static_cast<double>(msgs.size());
        os << "  " << std::left << std::setw(13)
           << msgToChar(static_cast<MsgType>(t)) << std::right
           << std::setw(10) << counts[t]
           << std::setw(8)  << std::fixed << std::setprecision(2) << pct << "%\n";
    }

    size_t leave = counts[2] + counts[3];
    if (counts[4] > 0){
        os << "\n  (reduce+delete) / execute = "
           << std::fixed << std::setprecision(1)
           << static_cast<double>(leave) / static_cast<double>(counts[4]) << "\n";
        os << "\n";
    }

}



void print_mismatch(std::ostream& os, size_t event_idx, const NormalizedMessage& m, const DiffResult& d, const TopOfBook& mine, const TopOfBook& ref, int levels) {
    const char* field = d.field == Field::Occupancy ? "OCCUPANCY"
                      : d.field == Field::Price     ? "PRICE" : "SIZE";
    const char* side  = d.side  == BookSide::Bid ? "BID" : "ASK";

    os << "\n*** MISMATCH at event " << event_idx << " ***\n";
    os << "  message   " << msgToChar(static_cast<MsgType>(m.type))
       << "  id " << m.order_id
       << "  " << (m.side == 1 ? 'B' : 'S')
       << "  $" << dollars(m.price) << " (" << m.price << " ticks)"
       << "  x" << m.size
       << "  @ " << hhmmss(m.timestamp_ns) << "\n";
    os << "  field     " << side << " " << field;
    if (d.field != Field::Occupancy) os << " level " << d.level;
    os << "\n";
    os << "  expected  " << d.expected << "\n";
    os << "  actual    " << d.actual   << "\n";

    print_side_by_side(os, mine, ref, levels);
}

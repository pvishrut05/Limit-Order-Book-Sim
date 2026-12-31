#include "NormalizedMessage.h"
#include "LobsterMessageReader.h"
#include "ReferenceBook.h"
#include "ReferenceBookReader.h"
#include "Report.h"
#include "OrderBook.h"
#include "BookDiff.h"
#include "Apply.h"

//Itch
#include "../include/ITCH/ItchReader.h"
#include "../include/ITCH/ItchScan.h"
#include "../include/ITCH/ItchLocates.h"
#include "../include/ITCH/ItchSplitter.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <map>
#include <filesystem>
#include <iomanip>
#include <memory>
#include <optional>


namespace{

    uint64_t fileBytesOf(const string& path){
        error_code ec;
        const auto sz = filesystem::file_size(path, ec);
        return ec ? 0 : static_cast<uint64_t>(sz);
    }

    bool scanAndReport(const string& itchPath, const char* label, ScanStats& stats){
        uint64_t fileBytes = fileBytesOf(itchPath);
        string err;

        using sclock = chrono::steady_clock;
        const auto t0 = sclock::now();
        const bool ok = itchScan(itchPath, stats, err);
        const auto t1 = sclock::now();

        cout << "\n---- " << label << ": " << itchPath << " ----\n";
        print_scan_summary(cout, stats, fileBytes);
        print_type_histogram(cout, stats);
        print_system_events(cout, stats);
        print_normalized_histogram(cout, stats);

        const auto ms =
            chrono::duration_cast<chrono::milliseconds>(t1 - t0).count();
        cout << "\nscan time " << ms << " ms";
        if(ms > 0){
            const double mps = static_cast<double>(stats.messages)
                             / (static_cast<double>(ms) / 1000.0) / 1e6;
            const auto f = cout.flags();
            const auto p = cout.precision();
            cout << "   (" << std::fixed << std::setprecision(2) << mps << "M msg/s)";
            cout.flags(f);
            cout.precision(p);
        }
        cout << '\n';

        if(!ok){
            cerr << "\nscan failed: " << err;
            if(stats.termination != ItchReader::Termination::OpenFailed)
                cerr << "  at byte offset in the error above";
            cerr << '\n';
            return false;
        }
        uint64_t normTotal = 0;
        for(int t = 0; t <= 8; ++t) normTotal += stats.byNormType[t];

        const bool clean =
            stats.bytesConsumed == fileBytes &&
            stats.tsRegressions == 0 &&
            stats.lengthMismatches == 0 &&
            stats.unknownTypes == 0 &&
            stats.systemEvents.size() == 6 &&
            normTotal  == stats.messages;

        return clean;
    }

    int runItchMode(const string& itchPath, const string& symbol, 
        const string& splitPath, bool full, 
        bool replay, int lvls, const string& outMsg, const string& outBook){
        if(replay){
            OrderBook ob;                      // empty. Never seeded.
            ReplayStats rs;
            string err;

            std::unique_ptr<ReplayWriter> writer;
            if(!outMsg.empty() && !outBook.empty()){
                writer = std::make_unique<ReplayWriter>(outMsg, outBook, lvls);
                if(!writer->is_open()){
                    cerr << "could not open output files\n";
                    return 2;
                }
            }

            using sclock = chrono::steady_clock;
            const auto t0 = sclock::now();
            const bool ok = itchReplay(itchPath, ob, rs, err, lvls, writer.get());
            const auto t1 = sclock::now();

            

            print_replay(cout, rs, lvls);

            const auto ms = chrono::duration_cast<chrono::milliseconds>(t1 - t0).count();
            cout << "\nreplay time " << ms << " ms";
            if(ms > 0){
                const double mps = static_cast<double>(rs.applied)
                                / (static_cast<double>(ms) / 1000.0) / 1e6;
                const auto f = cout.flags();
                const auto p = cout.precision();
                cout << "   (" << std::fixed << std::setprecision(2) << mps
                    << "M book events/s)";
                cout.flags(f);
                cout.precision(p);
            }
            cout << '\n';

            if(!ok){
                cerr << "\nreplay failed: " << err << '\n';
                return 2;
            }

            const uint64_t net = rs.shares_added - rs.shares_removed;
            const bool clean = rs.termination == ItchReader::Termination::CleanEOF
                            && rs.unknown_id_hits == 0
                            && net == rs.level_shares
                            && net == rs.order_shares;

            cout << (clean
                ? "\nMP4a clean: replayed from an empty book with every reference "
                "resolved and shares conserved\n"
                : "\nMP4a incomplete: see the FAIL lines above\n");

            if(writer) cout << "\nwrote " << writer->rows() << " rows to\n"
                    << "  " << outMsg  << '\n'
                    << "  " << outBook << '\n';

            return clean ? 0 : 1;
        }
        
        if(symbol.empty()){
            ScanStats stats;
            const bool clean = scanAndReport(itchPath, "raw venue file", stats);
            cout << (clean ? "\nMP1 clean: framing, lengths, monotonicity and "
                            "system events all pass\n"
                        : "\nMP1 incomplete: see the FAIL lines above\n");
            if(stats.termination == ItchReader::Termination::OpenFailed) return 2;
            return clean ? 0 : 1;
        }

        LocateMap    locates;
        LocateScan   lscan;
        string       err;

        if(!buildLocateMap(itchPath, locates, err, &lscan, !full)){
            cerr << "locate map failed: " << err << '\n';
            return 2;
        }

        const std::optional<uint16_t> locate = findLocate(locates, symbol);
        print_locate_summary(cout, locates, lscan, symbol, locate);

        if(!locate){
            cerr << "\nsymbol \"" << symbol << "\" has no directory entry; "
                    "nothing to split\n";
            return 1;
        }

        if(splitPath.empty()) return 0;

        ItchSplitter sp;
        if(!split_by_locate(itchPath, splitPath, *locate, sp, err)){
            cerr << "split failed: " << err << '\n';
            return 2;
        }

        cout << "\n=== split ===\n";
        cout << "  locate             " << *locate << "  (" << symbol << ")\n";
        cout << "  messages kept      " << sp.messages_kept << '\n';
        cout << "      system (S,R)   " << sp.system_kept << '\n';
        cout << "      this locate    " << sp.locate_kept << '\n';
        cout << "  bytes written      " << sp.bytes_written << '\n';
        cout << "  output             " << splitPath << '\n';

        // The expected S+R count: six system events plus one R per directory entry.
        const uint64_t expectedSystem = 6 + lscan.directoryEntries + lscan.duplicateLocates;
        if(!full){
            cout << "  (S+R check skipped: the directory pass stopped early, so "
                    "its entry count is\n   only a lower bound unless --full-directory "
                    "was used)\n";
        } else {
            cout << "  expected S+R       " << expectedSystem
                << "   [" << (sp.system_kept == expectedSystem ? "OK" : "FAIL")
                << "]\n";
        }

        ScanStats sstats;
        const bool clean = scanAndReport(splitPath, "split file", sstats);

        const bool msgMatch   = (sstats.messages      == sp.messages_kept);
        const bool byteMatch  = (sstats.bytesConsumed == sp.bytes_written);

        cout << "\n=== split cross-check ===\n";
        cout << "  messages           " << sstats.messages << " vs "
            << sp.messages_kept << "   [" << (msgMatch ? "OK" : "FAIL") << "]\n";
        cout << "  bytes              " << sstats.bytesConsumed << " vs "
            << sp.bytes_written << "   [" << (byteMatch ? "OK" : "FAIL") << "]\n";

        const bool allOk = clean && msgMatch && byteMatch;
        cout << (allOk ? "\nMP2 clean: directory parsed, locate resolved, split "
                        "file re-reads to EOF\n"
                    : "\nMP2 incomplete: see the FAIL lines above\n");

        return allOk ? 0 : 1;








    }

}









//0 on clean
//1 on mismatch
//2 on usage or file error

int main(int argc, char* argv[]){
    size_t start = 0;
    size_t limit = 624040;
    size_t seedr = 0;
    int level = 10;
    string message, book, itchPath, symbol, splitPath, msgPath, bookPath;
    bool no_seed = false;
    bool diffCheck = true;
    bool fullDirectory = false;
    bool doReplay = false;
   

//maybe seed and start are the same, will have to come back to this
    for(int i = 1; i < argc; i++){
        string a = argv[i];
        if(a == "--levels" && argc > i + 1) level = stoi(argv[++i]);
        //itch
        else if(a == "--itch" && argc > i + 1) itchPath = argv[++i];
        else if(a == "--symbol" && argc > i + 1) symbol = argv[++i];
        else if(a == "--split" && argc > i + 1) splitPath = argv[++i];
        else if(a == "--full-directory") fullDirectory = true;
        else if(a == "--replay") doReplay = true;
        else if(a == "--out-messages" && argc > i + 1) msgPath = argv[++i];
        else if(a == "--out-book" && argc > i + 1) bookPath = argv[++i];
        
        //lobster
        else if(a == "--start" && argc > i + 1) start = stoi(argv[++i]);
        else if(a == "--limit" && argc > i + 1) limit = stoi(argv[++i]);
        else if(a == "--messages" && argc > i + 1) message = argv[++i];
        else if(a == "--book" && argc > i + 1) book = argv[++i];
        else if( a == "--no-seed") no_seed = true;
        else if(a == "--seed" && argc > i + 1) seedr = stoull(argv[++i]);
        else if( a == "--no-diff") diffCheck = false;
        
        else {cerr << "Unknown command line argument " << argv[i]; return 2;}
    }
    
//Itch

    //Itch
    if(!itchPath.empty()){
        return runItchMode(itchPath, symbol, splitPath, fullDirectory, doReplay, level, msgPath, bookPath);
    }
    

    





    if(message.empty() || book.empty()){
        cerr << "Usage Note: replay --messages <csv> --book <csv>\n"
                "You can also use, --limit N, --level N, --start N\n"
                "Look at ReadMe for more information\n";
        return 2;
    }


    if(level < 1 || level > 10){
        cerr << "Min level is 1 & Max level is 10\n";
        return 2;
    }

    using clock = chrono::steady_clock;

    vector<NormalizedMessage> msg;
    vector<TopOfBook> b;

    

    auto t_load_start = clock::now();
    if(LobsterMessageReader(msg, message) != 0){
        cerr << "LOBSTER Message Filename was not found / File couldn't be opened" << endl;
        return 2;
    }
    if(referenceBookReader(b, book) != 0){
        cerr << "LOBSTER Book Filename was not found / File couldn't be opened" << endl;
        return 2;
    }
    auto t_load_end = clock::now();


    print_histogram(cout, msg, b.size());

    if(msg.size() != b.size()){
        cerr << "Message and Order Book size are different";
        return 2;
    }

    OrderBook ob;
    ob.set_tolerate_unknown(true);
    int errorRecord = 0;
    auto t_run_start = clock::now();


    size_t first_event = start;
    if (!no_seed) {
        if (seedr >= b.size()) {
            std::cerr << "--seed-row " << seedr << " is past the end ("
                    << b.size() << " rows)\n";
            return 2;
        }
        
        ob.seed(b[seedr]);
        
        

        // Prove the seed landed: compare against the row we copied, before
        // applying anything.
        DiffResult d0 = BookDiff(ob.top(level), b[seedr], level);
        if (!d0.match) {
            std::cout << "seed did not reproduce reference row " << seedr << "\n";
            print_mismatch(std::cout, seedr, msg[seedr], d0,
                        ob.top(level), b[seedr], level);
            return 1;
        }
        std::cout << "seeded from reference row " << seedr << " -- exact match\n";
        first_event = std::max(start, seedr + 1);
    }

    size_t end = b.size();
    if(limit > 0 && first_event + limit < end) end = first_event + limit;

    if(diffCheck == false){
        cout << "Not Checking for differences with reference book\n";
    }

    
    for(auto i = first_event; i < end; i++){
        
        apply(ob, msg[i]);
        
        
        TopOfBook mine = ob.top(level);
        DiffResult d = BookDiff(mine, b[i], level);

        if(!d.match && diffCheck == true){
            print_mismatch(cout, i, msg[i], d, mine, b[i], level);
            errorRecord = 1;
            break;
        }


    }

    auto t_run_end = clock::now();

    auto ms = [](auto a, auto b){
        return chrono::duration_cast<chrono::milliseconds>(b-a).count();
    };

    if(errorRecord == 0 && diffCheck == true) cout << "\nclean match over " << (end - first_event) << " events\n";

    std::cout << "\nTime Measurement\nload  " << ms(t_load_start, t_load_end) << " ms\n"
         << "replay " << ms(t_run_start, t_run_end)   << " ms\n";

    return errorRecord;
}


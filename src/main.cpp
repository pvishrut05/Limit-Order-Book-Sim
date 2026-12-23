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


namespace{

    uint64_t fileBytesOf(const string& path){
        error_code ec;
        const auto sz = filesystem::file_size(path);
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

        const bool clean =
            stats.bytesConsumed      == fileBytes &&
            stats.tsRegressions      == 0 &&
            stats.lengthMismatches   == 0 &&
            stats.unknownTypes       == 0 &&
            stats.systemEvents.size() == 6;

        return clean;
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
    string message, book, itchPath, symbol, splitPath;
    bool no_seed = false;
    bool diffCheck = true;
    bool fullDirectory = false;
   

//maybe seed and start are the same, will have to come back to this
    for(int i = 1; i < argc; i++){
        string a = argv[i];
        if(a == "--levels" && argc > i + 1) level = stoi(argv[++i]);
        else if(a == "--itch" && argc > i + 1) itchPath = argv[++i];
        else if(a == "--symbol" && argc > i + 1) symbol = argv[++i];
        else if(a == " --split" && argc > i + 1) splitPath = argv[++i];
        else if(a == "--full-directory" && argc > i + 1) fullDirectory = true;
        else if(a == "--start" && argc > i + 1) start = stoi(argv[++i]);
        else if(a == "--limit" && argc > i + 1) limit = stoi(argv[++i]);
        else if(a == "--messages" && argc > i + 1) message = argv[++i];
        else if(a == "--book" && argc > i + 1) book = argv[++i];
        else if( a == "--no-seed") no_seed = true;
        else if(a == "--seed" && argc > i + 1) seedr = stoull(argv[++i]);
        else if( a == "--no-diff") diffCheck = false;
        else {cerr << "Unknown command line argument "; return 2;}
    }
    
//Itch

    //Itch
    if(!itchPath.empty()){

        uint64_t fileBytes = 0;
        {
            std::error_code ec;
            const auto sz = std::filesystem::file_size(itchPath, ec);
            if(!ec) fileBytes = static_cast<uint64_t>(sz);
        }

        ScanStats stats;
        string err;

        using sclock = chrono::steady_clock;
        const auto t0 = sclock::now();
        const bool ok = itchScan(itchPath, stats, err);
        const auto t1 = sclock::now();

        print_scan_summary(cout, stats, fileBytes);
        print_type_histogram(cout, stats);
        print_system_events(cout, stats);

        const auto ms =
            chrono::duration_cast<chrono::milliseconds>(t1 - t0).count();
        cout << "\nscan time " << ms << " ms";
        if(ms > 0){
            const double mps = static_cast<double>(stats.messages)
                             / (static_cast<double>(ms) / 1000.0) / 1e6;
            cout << "   (" << std::fixed << std::setprecision(2) << mps
                 << "M msg/s)";
            cout.unsetf(std::ios::fixed);
        }
        cout << '\n';

        if(!ok){
            cerr << "\nscan failed: " << err;
            if(stats.termination != ItchReader::Termination::OpenFailed)
                cerr << "  at byte offset in the error above";
            cerr << '\n';
            return stats.termination == ItchReader::Termination::OpenFailed ? 2 : 1;
        }

        const bool clean =
            stats.bytesConsumed      == fileBytes &&
            stats.tsRegressions      == 0 &&
            stats.lengthMismatches   == 0 &&
            stats.unknownTypes       == 0 &&
            stats.systemEvents.size() == 6;

        cout << (clean ? "\nMP1 clean: framing, lengths, monotonicity and "
                         "system events all pass\n"
                       : "\nMP1 incomplete: see the FAIL lines above\n");

        return clean ? 0 : 1;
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


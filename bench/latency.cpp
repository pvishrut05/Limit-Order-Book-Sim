#include "Apply.h"
#include "ITCH/ItchDecode.h"
#include "ITCH/ItchReader.h"
#include "MsgType.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;

struct Event {
    uint16_t locate;
    NormalizedMessage msg;
};

static int64_t elapsedNs(Clock::time_point from, Clock::time_point to){
    return std::chrono::duration_cast<std::chrono::nanoseconds>(to - from).count();
}

static int64_t clockTick(){
    int64_t best = INT64_MAX;
    for(int i = 0; i < 1000; ++i){
        const auto start = Clock::now();
        auto now = Clock::now();
        while(now == start) now = Clock::now();
        best = std::min(best, elapsedNs(start, now));
    }
    return best;
}

static bool touchesBook(uint8_t type){
    switch(static_cast<MsgType>(type)){
        case MsgType::New:
        case MsgType::Cancel:
        case MsgType::Delete:
        case MsgType::Execute:
        case MsgType::Replace:
            return true;
        default:
            return false;
    }
}

static bool fill(ItchReader& reader, std::vector<Event>& events, size_t want){
    events.clear();
    ItchMessage raw;
    Event e;
    while(events.size() < want && reader.next(raw)){
        if(!decodeItch(raw, e.msg) || !touchesBook(e.msg.type)) continue;
        e.locate = raw.locate;
        events.push_back(e);
    }
    return !events.empty();
}

int main(int argc, char** argv){
    std::string path;
    size_t batch = 64;

    for(int i = 1; i < argc; ++i){
        if(std::strcmp(argv[i], "--batch") == 0 && i + 1 < argc){
            const char* arg = argv[++i];
            const char* end = arg + std::strlen(arg);
            const auto parsed = std::from_chars(arg, end, batch);
            if(parsed.ec != std::errc() || parsed.ptr != end) batch = 0;
        }else{
            path = argv[i];
        }
    }

    if(path.empty() || batch == 0 || batch > 8192){
        std::fprintf(stderr, "usage: latency [--batch 1..8192] <itch file>\n");
        return 2;
    }

    ItchReader reader(path);
    if(!reader.is_open()){
        std::fprintf(stderr, "could not open %s\n", path.c_str());
        return 2;
    }

    std::vector<OrderBook> books(65536);
    std::vector<Event> events;
    std::vector<int64_t> samples;
    const size_t chunk = 8192 / batch * batch;
    events.reserve(chunk);

    uint64_t applied = 0;
    int64_t busy = 0;

    while(fill(reader, events, chunk)){
        for(size_t i = 0; i < events.size(); i += batch){
            const size_t stop = std::min(i + batch, events.size());

            const auto start = Clock::now();
            for(size_t k = i; k < stop; ++k) apply(books[events[k].locate], events[k].msg);
            const int64_t ns = elapsedNs(start, Clock::now());

            busy += ns;
            applied += stop - i;
            if(stop - i == batch) samples.push_back(ns);
        }
    }

    if(reader.termination() != ItchReader::Termination::CleanEOF){
        std::fprintf(stderr, "read failed: %s\n", reader.cerror().c_str());
        return 1;
    }
    if(samples.empty()){
        std::fprintf(stderr, "not enough events for one batch\n");
        return 1;
    }

    std::sort(samples.begin(), samples.end());
    auto percentile = [&](double p){
        const size_t i = static_cast<size_t>(p * static_cast<double>(samples.size() - 1));
        return static_cast<double>(samples[i]) / static_cast<double>(batch);
    };

    std::printf("events        %llu\n", static_cast<unsigned long long>(applied));
    std::printf("batch size    %zu\n", batch);
    std::printf("clock tick    %lld ns\n", static_cast<long long>(clockTick()));
    std::printf("throughput    %.2fM events/s\n", static_cast<double>(applied) * 1e3 / static_cast<double>(busy));
    std::printf("mean          %.1f ns/event\n", static_cast<double>(busy) / static_cast<double>(applied));
    std::printf("p50           %.1f ns/event\n", percentile(0.50));
    std::printf("p90           %.1f ns/event\n", percentile(0.90));
    std::printf("p99           %.1f ns/event\n", percentile(0.99));
    std::printf("p99.9         %.1f ns/event\n", percentile(0.999));
    std::printf("max           %.1f ns/event\n", percentile(1.0));
    return 0;
}

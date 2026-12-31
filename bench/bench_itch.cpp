#include "Apply.h"
#include "ITCH/ItchDecode.h"
#include "ITCH/ItchReader.h"

#include <benchmark/benchmark.h>

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

static std::string itchPath;

struct Totals {
    int64_t messages = 0;
    int64_t bytes = 0;

    void add(benchmark::State& state, const ItchReader& reader){
        if(reader.termination() != ItchReader::Termination::CleanEOF){
            state.SkipWithError("file did not read cleanly to the end");
        }
        messages += static_cast<int64_t>(reader.messagesSeen());
        bytes += static_cast<int64_t>(reader.bytesConsumed());
    }

    void report(benchmark::State& state) const{
        state.SetItemsProcessed(messages);
        state.SetBytesProcessed(bytes);
    }
};

static void BM_Read(benchmark::State& state){
    Totals totals;
    for(auto _ : state){
        ItchReader reader(itchPath);
        ItchMessage raw;
        while(reader.next(raw)) benchmark::DoNotOptimize(raw);
        totals.add(state, reader);
    }
    totals.report(state);
}

static void BM_ReadDecode(benchmark::State& state){
    Totals totals;
    for(auto _ : state){
        ItchReader reader(itchPath);
        ItchMessage raw;
        NormalizedMessage m;
        while(reader.next(raw)){
            decodeItch(raw, m);
            benchmark::DoNotOptimize(m);
        }
        totals.add(state, reader);
    }
    totals.report(state);
}

static void BM_Replay(benchmark::State& state){
    Totals totals;
    for(auto _ : state){
        state.PauseTiming();
        auto books = std::make_unique<std::vector<OrderBook>>(65536);
        state.ResumeTiming();

        ItchReader reader(itchPath);
        ItchMessage raw;
        NormalizedMessage m;
        while(reader.next(raw)){
            if(decodeItch(raw, m)) apply((*books)[raw.locate], m);
        }

        state.PauseTiming();
        books.reset();
        state.ResumeTiming();
        totals.add(state, reader);
    }
    totals.report(state);
}

int main(int argc, char** argv){
    benchmark::Initialize(&argc, argv);
    if(argc != 2){
        std::cerr << "usage: bench_itch [benchmark flags] <itch file>\n";
        return 2;
    }
    itchPath = argv[1];
    if(!ItchReader(itchPath).is_open()){
        std::cerr << "could not open " << itchPath << '\n';
        return 2;
    }

    benchmark::RegisterBenchmark("BM_Read", BM_Read)->Unit(benchmark::kMillisecond)->UseRealTime();
    benchmark::RegisterBenchmark("BM_ReadDecode", BM_ReadDecode)->Unit(benchmark::kMillisecond)->UseRealTime();
    benchmark::RegisterBenchmark("BM_Replay", BM_Replay)->Unit(benchmark::kMillisecond)->UseRealTime();
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return 0;
}

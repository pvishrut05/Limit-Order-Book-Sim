#include "Apply.h"
#include "OrderFlow.h"

#include <benchmark/benchmark.h>

#include <memory>

static void BM_BookUpdates(benchmark::State& state){
    auto flow = makeOrderFlow(500000, static_cast<size_t>(state.range(0)));

    for(auto _ : state){
        state.PauseTiming();
        auto book = std::make_unique<OrderBook>();
        state.ResumeTiming();

        for(auto& m : flow) apply(*book, m);
        benchmark::DoNotOptimize(book->live_orders());

        state.PauseTiming();
        book.reset();
        state.ResumeTiming();
    }

    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(flow.size()));
}
BENCHMARK(BM_BookUpdates)->Arg(100)->Arg(1000)->Arg(10000)->Arg(50000)->Unit(benchmark::kMillisecond);

static void BM_TopOfBook(benchmark::State& state){
    OrderBook book;
    auto flow = makeOrderFlow(100000, 1000);
    for(auto& m : flow) apply(book, m);

    const int levels = static_cast<int>(state.range(0));
    for(auto _ : state){
        TopOfBook top = book.top(levels);
        benchmark::DoNotOptimize(top);
    }
}
BENCHMARK(BM_TopOfBook)->Arg(1)->Arg(5)->Arg(10);

BENCHMARK_MAIN();

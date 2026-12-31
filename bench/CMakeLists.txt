include(FetchContent)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(benchmark
    URL https://github.com/google/benchmark/archive/refs/tags/v1.9.4.tar.gz
)
FetchContent_MakeAvailable(benchmark)
target_compile_definitions(benchmark PRIVATE NDEBUG)

add_executable(bench_book bench_book.cpp OrderFlow.cpp)
target_link_libraries(bench_book PRIVATE LOBSim benchmark::benchmark)
target_compile_options(bench_book PRIVATE -Wall -Wextra)

add_executable(bench_itch bench_itch.cpp)
target_link_libraries(bench_itch PRIVATE LOBSim benchmark::benchmark)
target_compile_options(bench_itch PRIVATE -Wall -Wextra)

add_executable(latency latency.cpp)
target_link_libraries(latency PRIVATE LOBSim)
target_compile_options(latency PRIVATE -Wall -Wextra)

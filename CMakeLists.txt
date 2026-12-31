cmake_minimum_required(VERSION 3.20)
project(LOBSim LANGUAGES CXX)

option(LOBSIM_ASSERTS "Keep assertions on in every build type" ON)
option(LOBSIM_BENCH "Build the benchmarks" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -fsanitize=address,undefined -fno-sanitize-recover=undefined")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g")

if(NOT LOBSIM_ASSERTS)
    add_compile_definitions(NDEBUG)
endif()

add_library(LOBSim STATIC
    src/LobsterMessageReader.cpp
    src/ReferenceBookReader.cpp
    src/BookDiff.cpp
    src/OrderBook.cpp
    src/Apply.cpp
    src/Report.cpp
    src/IsSane.cpp
    src/ITCH/ItchReader.cpp
    src/ITCH/ItchScan.cpp
    src/ITCH/ItchLocates.cpp
    src/ITCH/ItchSplitter.cpp
    src/ITCH/ItchDecode.cpp
    src/ITCH/itchReplay.cpp
    src/ITCH/ItchWriter.cpp
)
target_include_directories(LOBSim PUBLIC include)
target_compile_options(LOBSim PRIVATE -Wall -Wextra)

add_executable(replay src/main.cpp)
target_link_libraries(replay PRIVATE LOBSim)
target_compile_options(replay PRIVATE -Wall -Wextra)

add_executable(lobsim_tests
    tests/test_main.cpp
    tests/test_book_diff.cpp
    tests/test_order_book.cpp
    tests/test_order_book_remove.cpp
    tests/test_lobster_reader.cpp
    tests/test_itch_length.cpp
    tests/test_be.cpp
    tests/test_itch_reader.cpp
    tests/test_itch_splitter.cpp
    tests/test_itch_locates.cpp
    tests/test_itch_decode.cpp
    tests/test_itch_scan.cpp
    tests/test_itch_replay.cpp
)
set_target_properties(lobsim_tests PROPERTIES OUTPUT_NAME test)
target_link_libraries(lobsim_tests PRIVATE LOBSim)
target_include_directories(lobsim_tests PRIVATE third_party)

enable_testing()
add_test(NAME unit COMMAND lobsim_tests)

if(LOBSIM_BENCH)
    add_subdirectory(bench)
endif()

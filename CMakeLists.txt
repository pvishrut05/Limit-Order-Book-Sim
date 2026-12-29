cmake_minimum_required(VERSION 3.20)
project(LOBSim)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_FLAGS "")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -fsanitize=address,undefined")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g")


add_library(LOBSim
    src/LOBSim.cpp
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
    src/ITCH/ItchReplay.cpp
    src/ITCH/ItchWriter.cpp

    include/NormalizedMessage.h
    include/ReferenceBook.h
    include/TopOfBook.h
    include/DiffResult.h
    include/OrderBook.h
    include/Apply.h
    include/Report.h
    include/IsSane.h
    include/ITCH/ItchReader.h
    include/ITCH/be.h
    include/ITCH/ItchLengths.h
    include/ITCH/ItchMessage.h
    include/ITCH/ScanStats.h
    include/ITCH/ItchScan.h
    include/ITCH/ItchLocates.h
    include/ITCH/ItchSplitter.h
    include/ITCH/ItchDecode.h
    include/ITCH/ItchReplay.h
    include/ITCH/ItchWriter.h
)

target_include_directories(LOBSim PUBLIC include)
target_compile_options(LOBSim PRIVATE -Wall -Wextra)


add_executable(replay src/main.cpp)
target_link_libraries(replay PRIVATE LOBSim)
target_compile_options(replay PRIVATE -Wall -Wextra)

add_executable(test 
    tests/test_main.cpp 
    tests/test_book_diff.cpp 
    tests/test_order_book.cpp 
    tests/test_order_book_remove.cpp
    tests/test_itch_length.cpp
    tests/test_be.cpp
    tests/test_itch_reader.cpp
    tests/test_itch_splitter.cpp
    tests/test_itch_locates.cpp
    tests/test_itch_decode.cpp
    tests/test_itch_scan.cpp


)
target_link_libraries(test PRIVATE LOBSim)
target_include_directories(test PRIVATE third_party)



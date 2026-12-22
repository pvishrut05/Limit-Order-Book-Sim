// tests/test_itch_splitter.cpp
#include "doctest.h"
#include "ItchFixture.h"
#include "../include/ITCH/ItchSplitter.h"
#include "../include/ITCH/ItchReader.h"

#include <filesystem>
#include <string>

using fix::vec;
using Term = ItchReader::Termination;

namespace {

constexpr uint16_t kMine  = 1532;
constexpr uint16_t kOther = 99;
constexpr uint64_t kOpen  = 4ull * 3600 * 1000000000ull;
constexpr uint64_t kT     = 34200000000000ull;

// Two symbols interleaved, plus the system and directory messages.
vec mixedStream(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kMine,  kOpen + 1, "INTC"),
        fix::stock_directory(kOther, kOpen + 2, "AAPL"),
        fix::add(kMine,  kT + 1, 1001, 'B', 100, "INTC", 265000),
        fix::add(kOther, kT + 2, 2001, 'S', 200, "AAPL", 150000),
        fix::add(kMine,  kT + 3, 1002, 'S', 300, "INTC", 265100),
        fix::executed(kOther, kT + 4, 2001, 50, 7000),
        fix::executed(kMine,  kT + 5, 1001, 40, 7001),
        fix::system_event(57600ull * 1000000000ull, 'M')
    });
}

std::string tempOut(){
    static int n = 0;
    return (std::filesystem::temp_directory_path() /
            ("lobsim_split_" + std::to_string(n++) + ".itch")).string();
}

struct OutFile {
    std::string p = tempOut();
    ~OutFile(){ std::error_code ec; std::filesystem::remove(p, ec); }
};

} // namespace


TEST_CASE("the split keeps system, directory and matching messages only") {
    fix::TempItch in(mixedStream());
    OutFile out;

    ItchSplitter st;
    std::string err;
    REQUIRE(split_by_locate(in.path(), out.p, kMine, st, err));
    CHECK(err.empty());

    // 2 system events + 2 directory entries = 4; INTC contributes 3.
    CHECK(st.system_kept   == 4);
    CHECK(st.locate_kept   == 3);
    CHECK(st.messages_kept == 7);
    CHECK(st.bytes_written == std::filesystem::file_size(out.p));
}

TEST_CASE("the split file re-reads cleanly under ItchReader") {
    fix::TempItch in(mixedStream());
    OutFile out;

    ItchSplitter st;
    std::string err;
    REQUIRE(split_by_locate(in.path(), out.p, kMine, st, err));

    ItchReader r(out.p);
    REQUIRE(r.is_open());

    ItchMessage m;
    uint64_t n = 0;
    while(r.next(m)) ++n;

    // This is the real test: any error in the writer shows up here.
    CHECK(r.termination() == Term::CleanEOF);
    CHECK(n == st.messages_kept);
    CHECK(r.bytesConsumed() == st.bytes_written);
    CHECK(r.lengthMismatch() == 0);
}

TEST_CASE("no message from another locate survives") {
    fix::TempItch in(mixedStream());
    OutFile out;

    ItchSplitter st;
    std::string err;
    REQUIRE(split_by_locate(in.path(), out.p, kMine, st, err));

    ItchReader r(out.p);
    ItchMessage m;
    while(r.next(m)){
        if(m.type == 'S' || m.type == 'R') continue;
        CHECK(m.locate == kMine);
    }
    CHECK(r.termination() == Term::CleanEOF);
}

TEST_CASE("kept messages are byte-identical to the originals") {
    fix::TempItch in(mixedStream());
    OutFile out;

    ItchSplitter st;
    std::string err;
    REQUIRE(split_by_locate(in.path(), out.p, kMine, st, err));

    ItchReader r(out.p);
    ItchMessage m;

    REQUIRE(r.next(m));                 // S 'O'
    CHECK(m.type == 'S');
    CHECK(m.timestamp == kOpen);

    REQUIRE(r.next(m));                 // R INTC
    CHECK(m.type == 'R');
    CHECK(m.locate == kMine);

    REQUIRE(r.next(m));                 // R AAPL, kept on purpose
    CHECK(m.type == 'R');
    CHECK(m.locate == kOther);

    REQUIRE(r.next(m));                 // A 1001
    CHECK(m.type == 'A');
    CHECK(m.locate == kMine);
    CHECK(m.length == 36);
    CHECK(m.timestamp == kT + 1);
}

TEST_CASE("a locate with no messages still yields a valid file") {
    fix::TempItch in(mixedStream());
    OutFile out;

    ItchSplitter st;
    std::string err;
    REQUIRE(split_by_locate(in.path(), out.p, 4242, st, err));

    CHECK(st.locate_kept == 0);
    CHECK(st.system_kept == 4);

    ItchReader r(out.p);
    ItchMessage m;
    while(r.next(m)) {}
    CHECK(r.termination() == Term::CleanEOF);
}

TEST_CASE("a missing input is reported, not crashed through") {
    OutFile out;
    ItchSplitter st;
    std::string err;

    CHECK_FALSE(split_by_locate("/nonexistent/in.itch", out.p, kMine, st, err));
    CHECK_FALSE(err.empty());
    CHECK(st.messages_kept == 0);
}
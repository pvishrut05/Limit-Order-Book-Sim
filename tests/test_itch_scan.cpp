// tests/test_itch_scan.cpp
#include "doctest.h"
#include "ItchFixture.h"
#include "../include/ITCH/ItchScan.h"

#include <string>

using fix::vec;

namespace {

constexpr uint16_t kLoc  = 1532;
constexpr uint64_t kPre  = 4ull * 3600 * 1000000000ull;
constexpr uint64_t kT    = 34200000000000ull;

// One of every type, so each normalized bucket gets exactly one message
// except 1 and 4, which get two each from their pairs.
vec oneOfEach(){
    return fix::stream({
        fix::system_event(kPre, 'O'),
        fix::stock_directory(kLoc, kPre + 1, "INTC"),
        fix::add(kLoc, kT + 1, 1, 'B', 10, "INTC", 265000),
        fix::add_mpid(kLoc, kT + 2, 2, 'S', 10, "INTC", 265100),
        fix::cancel(kLoc, kT + 3, 1, 5),
        fix::del(kLoc, kT + 4, 2),
        fix::executed(kLoc, kT + 5, 1, 5, 900),
        fix::executed_price(kLoc, kT + 6, 1, 5, 901, 'Y', 265050),
        fix::hidden_trade(kLoc, kT + 7, 3, 'B', 10, "INTC", 265000, 902),
        fix::cross(kLoc, kT + 8, 1000, "INTC", 265000, 903, 'O'),
        fix::trading_action(kLoc, kT + 9, "INTC", 'T'),
        fix::replace(kLoc, kT + 10, 1, 4, 8, 265200),
        fix::broken_trade(kLoc, kT + 11, 900),
        fix::opaque('I', kLoc, kT + 12),
        fix::opaque('Y', kLoc, kT + 13)
    });
}

} // namespace


TEST_CASE("the scan decodes and bins every normalized type") {
    fix::TempItch f(oneOfEach());

    ScanStats s;
    std::string err;
    REQUIRE(itchScan(f.path(), s, err));
    CHECK(err.empty());

    CHECK(s.messages == 15);
    CHECK(s.bytesConsumed == f.size());

    CHECK(s.byNormType[1] == 2);   // A + F
    CHECK(s.byNormType[2] == 1);   // X
    CHECK(s.byNormType[3] == 1);   // D
    CHECK(s.byNormType[4] == 2);   // E + C
    CHECK(s.byNormType[5] == 1);   // P
    CHECK(s.byNormType[6] == 1);   // Q
    CHECK(s.byNormType[7] == 1);   // H
    CHECK(s.byNormType[8] == 1);   // U
    CHECK(s.byNormType[0] == 5);   // S, R, B, I, Y
}

TEST_CASE("normalized counts sum to the message count") {
    fix::TempItch f(oneOfEach());

    ScanStats s;
    std::string err;
    REQUIRE(itchScan(f.path(), s, err));

    uint64_t total = 0;
    for(int t = 0; t <= 8; ++t) total += s.byNormType[t];
    CHECK(total == s.messages);
}

TEST_CASE("normalized counts agree with the raw type histogram") {
    fix::TempItch f(oneOfEach());

    ScanStats s;
    std::string err;
    REQUIRE(itchScan(f.path(), s, err));

    CHECK(s.byNormType[1] == s.byType['A'] + s.byType['F']);
    CHECK(s.byNormType[2] == s.byType['X']);
    CHECK(s.byNormType[3] == s.byType['D']);
    CHECK(s.byNormType[4] == s.byType['E'] + s.byType['C']);
    CHECK(s.byNormType[5] == s.byType['P']);
    CHECK(s.byNormType[6] == s.byType['Q']);
    CHECK(s.byNormType[7] == s.byType['H']);
    CHECK(s.byNormType[8] == s.byType['U']);
}

TEST_CASE("the scan still reports the MP1 checks") {
    fix::TempItch f(oneOfEach());

    ScanStats s;
    std::string err;
    REQUIRE(itchScan(f.path(), s, err));

    CHECK(s.termination == ItchReader::Termination::CleanEOF);
    CHECK(s.tsRegressions == 0);
    CHECK(s.lengthMismatches == 0);
    CHECK(s.unknownTypes == 0);
    CHECK(s.systemEvents.size() == 1);   // only 'O' in this fixture
}
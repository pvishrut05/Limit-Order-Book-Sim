#include "doctest.h"
#include "../include/ITCH/ItchLocates.h"
#include "ItchFixture.h"

using fix::vec;

namespace{
    
    constexpr uint64_t kPre = 4ull * 3600 * 1000000000ull;   // 04:00:00
    constexpr uint64_t kT   = 34200000000000ull;             // 09:30:00

    const uint8_t* bytesOf(const char* s){
        return reinterpret_cast<const uint8_t*>(s);
    }

}

TEST_CASE("trimSymbol strips trailing padding only") {
    CHECK(trimSymbol(bytesOf("INTC    ")) == "INTC");
    CHECK(trimSymbol(bytesOf("A       ")) == "A");
    CHECK(trimSymbol(bytesOf("ABCDEFGH")) == "ABCDEFGH");   // nothing to strip
    CHECK(trimSymbol(bytesOf("        ")) == "");           // all padding
    CHECK(trimSymbol(bytesOf("BRK A   ")) == "BRK A");      // inner space kept
}

TEST_CASE("the directory is parsed into locate to symbol") {
    fix::TempItch f(fix::stream({
        fix::system_event(kPre, 'O'),
        fix::stock_directory(1,    kPre + 1, "A"),
        fix::stock_directory(2,    kPre + 2, "AAPL"),
        fix::stock_directory(1532, kPre + 3, "INTC"),
        fix::add(1532, kT, 1001, 'B', 100, "INTC", 265000)
    }));

    LocateMap  m;
    LocateScan scan;
    std::string err;

    REQUIRE(buildLocateMap(f.path(), m, err, &scan));
    CHECK(err.empty());

    CHECK(m.size() == 3);
    CHECK(scan.directoryEntries == 3);
    CHECK(m.at(1)    == "A");
    CHECK(m.at(2)    == "AAPL");
    CHECK(m.at(1532) == "INTC");
    CHECK(scan.duplicateLocates == 0);
}

TEST_CASE("findLocate resolves a symbol, and reports absence as nullopt") {
    fix::TempItch f(fix::stream({
        fix::stock_directory(1532, kPre, "INTC"),
        fix::stock_directory(99,   kPre + 1, "AAPL"),
        fix::add(1532, kT, 1001, 'B', 100, "INTC", 265000)
    }));

    LocateMap m;
    std::string err;
    REQUIRE(buildLocateMap(f.path(), m, err));

    const auto hit = findLocate(m, "INTC");
    REQUIRE(hit.has_value());
    CHECK(*hit == 1532);

    CHECK(findLocate(m, "AAPL").has_value());

    CHECK_FALSE(findLocate(m, "TSLA").has_value());
    CHECK_FALSE(findLocate(m, "intc").has_value());         // case sensitive
}


TEST_CASE("the early break stops at the first order-book message") {
    // An R placed after the first A should be invisible with the break on.
    const vec bytes = fix::stream({
        fix::stock_directory(1,    kPre,     "A"),
        fix::stock_directory(1532, kPre + 1, "INTC"),
        fix::add(1532, kT, 1001, 'B', 100, "INTC", 265000),
        fix::stock_directory(77,   kT + 1,   "LATE")
    });
    fix::TempItch f(bytes);

    SUBCASE("break on: the late entry is missed, and that is the point") {
        LocateMap m; LocateScan scan; std::string err;
        REQUIRE(buildLocateMap(f.path(), m, err, &scan, true));

        CHECK(scan.stoppedEarly == true);
        CHECK(m.size() == 2);
        CHECK_FALSE(findLocate(m, "LATE").has_value());
        CHECK(scan.bytesRead < f.size());          // it really did stop short
    }

    SUBCASE("break off: everything is found and the walk reaches EOF") {
        LocateMap m; LocateScan scan; std::string err;
        REQUIRE(buildLocateMap(f.path(), m, err, &scan, false));

        CHECK(scan.stoppedEarly == false);
        CHECK(m.size() == 3);
        CHECK(findLocate(m, "LATE").has_value());
        CHECK(scan.bytesRead == f.size());
    }
}

TEST_CASE("the break fires on order-book types other than A") {
    // P is non-displayable and does not touch the book, but it still cannot
    // appear before the directory is complete.
    fix::TempItch f(fix::stream({
        fix::stock_directory(1532, kPre, "INTC"),
        fix::hidden_trade(1532, kT, 999, 'B', 500, "INTC", 265150, 7001),
        fix::stock_directory(77, kT + 1, "LATE")
    }));

    LocateMap m; LocateScan scan; std::string err;
    REQUIRE(buildLocateMap(f.path(), m, err, &scan, true));

    CHECK(scan.stoppedEarly == true);
    CHECK(m.size() == 1);
}

TEST_CASE("administrative messages do not stop the directory pass") {
    // S, H and Y are not order-book messages; the walk must continue past them.
    fix::TempItch f(fix::stream({
        fix::system_event(kPre, 'O'),
        fix::stock_directory(1532, kPre + 1, "INTC"),
        fix::system_event(kPre + 2, 'S'),
        fix::trading_action(1532, kPre + 3, "INTC", 'T'),
        fix::opaque('Y', 1532, kPre + 4),
        fix::stock_directory(99, kPre + 5, "AAPL"),
        fix::add(1532, kT, 1001, 'B', 100, "INTC", 265000)
    }));

    LocateMap m; LocateScan scan; std::string err;
    REQUIRE(buildLocateMap(f.path(), m, err, &scan, true));

    CHECK(m.size() == 2);                   // both directory entries found
    CHECK(scan.stoppedEarly == true);
}

TEST_CASE("a locate announced twice keeps the later symbol") {
    fix::TempItch f(fix::stream({
        fix::stock_directory(1532, kPre,     "OLD"),
        fix::stock_directory(1532, kPre + 1, "NEW"),
        fix::add(1532, kT, 1001, 'B', 100, "NEW", 265000)
    }));

    LocateMap m; LocateScan scan; std::string err;
    REQUIRE(buildLocateMap(f.path(), m, err, &scan));

    CHECK(m.size() == 1);
    CHECK(m.at(1532) == "NEW");
    CHECK(scan.duplicateLocates == 1);
}

TEST_CASE("a file with no directory messages is reported, not silently empty") {
    fix::TempItch f(fix::stream({
        fix::system_event(kPre, 'O'),
        fix::add(1, kT, 1001, 'B', 100, "INTC", 265000)
    }));

    LocateMap m; std::string err;

    CHECK_FALSE(buildLocateMap(f.path(), m, err));
    CHECK_FALSE(err.empty());
    CHECK(m.empty());
}

TEST_CASE("an empty file is reported as having no directory") {
    fix::TempItch f(vec{});

    LocateMap m; std::string err;
    CHECK_FALSE(buildLocateMap(f.path(), m, err));
    CHECK_FALSE(err.empty());
}

TEST_CASE("a missing file is reported") {
    LocateMap m; std::string err;

    CHECK_FALSE(buildLocateMap("/nonexistent/path/no_such.itch", m, err));
    CHECK_FALSE(err.empty());
    CHECK(m.empty());
}

TEST_CASE("a truncated file fails on the reader's termination, not silently") {
    // Break-off so the walk must reach EOF and will meet the truncation.
    const vec bytes = fix::stream({
        fix::stock_directory(1532, kPre,     "INTC"),
        fix::stock_directory(99,   kPre + 1, "AAPL")
    });
    fix::TempItch f(fix::truncated(bytes, 10));

    LocateMap m; LocateScan scan; std::string err;

    CHECK_FALSE(buildLocateMap(f.path(), m, err, &scan, false));
    CHECK_FALSE(err.empty());
    CHECK(m.size() == 1);                   // the first entry still parsed
}

TEST_CASE("the map is additive, so a second call accumulates") {
    // Confirms buildLocateMap does not clear what the caller passed in.
    fix::TempItch f1(fix::stream({
        fix::stock_directory(1, kPre, "AAA"),
        fix::add(1, kT, 1, 'B', 1, "AAA", 1)
    }));
    fix::TempItch f2(fix::stream({
        fix::stock_directory(2, kPre, "BBB"),
        fix::add(2, kT, 2, 'B', 1, "BBB", 1)
    }));

    LocateMap m; std::string err;
    REQUIRE(buildLocateMap(f1.path(), m, err));
    REQUIRE(buildLocateMap(f2.path(), m, err));

    CHECK(m.size() == 2);
    CHECK(m.at(1) == "AAA");
    CHECK(m.at(2) == "BBB");
}


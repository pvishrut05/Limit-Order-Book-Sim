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

    // Not an error: the symbol simply does not trade on this venue.
    CHECK_FALSE(findLocate(m, "TSLA").has_value());
    CHECK_FALSE(findLocate(m, "intc").has_value());         // case sensitive
}


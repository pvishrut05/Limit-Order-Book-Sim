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


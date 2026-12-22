// tests/test_itch_reader.cpp
#include "doctest.h"
#include "ItchFixture.h"
#include "../include/ITCH/ItchReader.h"
#include "../include/ITCH/ItchLengths.h"
#include "../include/ITCH/be.h"

#include <filesystem>
#include <string>
#include <vector>

using fix::vec;
using Term = ItchReader::Termination;

namespace {

constexpr uint16_t kLoc = 1532;
constexpr uint64_t kOpen = 4ull  * 3600 * 1000000000ull;   // 04:00:00
constexpr uint64_t kT1   = 34200005742728ull;              // 09:30:00.005742728
constexpr uint64_t kT2   = 34200008000000ull;

// Three real messages plus one type the reader skips by length.
vec sampleStream(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kLoc, kOpen + 1, "INTC"),
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500),
        fix::executed(kLoc, kT2, 15835012, 34, 7781),
        fix::opaque('I', kLoc, kT2 + 1)
    });
}

size_t drain(ItchReader& r){
    ItchMessage m;
    size_t n = 0;
    while (r.next(m)) ++n;
    return n;
}

} // namespace


TEST_CASE("a well formed stream walks to exactly EOF") {
    const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    CHECK(drain(r) == 5);
    CHECK(r.termination() == Term::CleanEOF);
    CHECK(r.messagesSeen() == 5);
    CHECK(r.bytesConsumed() == f.size());      // the EOF-exact check
    CHECK(r.trailingBytes() == 0);
    CHECK(r.lengthMismatch() == 0);
    CHECK(r.cerror().empty());
}

TEST_CASE("an empty file is a clean EOF with no messages") {
    fix::TempItch f(vec{});

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    CHECK(drain(r) == 0);
    CHECK(r.termination() == Term::CleanEOF);
    CHECK(r.bytesConsumed() == 0);
}

TEST_CASE("the header is decoded on every message") {
    const vec bytes = fix::stream({
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500)
    });
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    ItchMessage m;

    REQUIRE(r.next(m));
    CHECK(m.type         == 'A');
    CHECK(m.locate       == kLoc);
    CHECK(m.timestamp    == kT1);
    CHECK(m.length       == 36);
    CHECK(m.offset       == 0);

    CHECK_FALSE(r.next(m));
    CHECK(r.termination() == Term::CleanEOF);
}

TEST_CASE("msg points at the type byte so spec offsets apply directly") {
    const vec bytes = fix::stream({
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500)
    });
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    ItchMessage m;
    REQUIRE(r.next(m));

    CHECK(m.msg[0]        == 'A');
    CHECK(be64(m.msg + 11) == 15835012ull);     // order reference
    CHECK(m.msg[19]       == 'S');              // side
    CHECK(be32(m.msg + 20) == 100u);            // shares
    CHECK(be32(m.msg + 32) == 272500u);         // price, 1/10000
}

TEST_CASE("file_offset is the byte position of each length prefix") {
    const vec a = fix::system_event(kOpen, 'O');            // 12 + 2 = 14
    const vec b = fix::add(kLoc, kT1, 1, 'B', 10, "INTC", 1); // 36 + 2 = 38
    const vec c = fix::del(kLoc, kT2, 1);                     // 19 + 2 = 21
    fix::TempItch f(fix::stream({a, b, c}));

    ItchReader r(f.path());
    ItchMessage m;

    REQUIRE(r.next(m)); CHECK(m.offset == 0);
    REQUIRE(r.next(m)); CHECK(m.offset == 14);
    REQUIRE(r.next(m)); CHECK(m.offset == 14 + 38);
    CHECK_FALSE(r.next(m));
    CHECK(r.bytesConsumed() == 14 + 38 + 21);
}

TEST_CASE("one stray byte at the end is TrailingBytes, not a clean EOF") {
    fix::TempItch f(fix::trailing(sampleStream(), {0x00}));

    ItchReader r(f.path());
    CHECK(drain(r) == 5);                       // all real messages still read
    CHECK(r.termination() == Term::TrailingBytes);
    CHECK(r.trailingBytes() == 1);
    CHECK(r.bytesConsumed() == f.size() - 1);
    CHECK_FALSE(r.cerror().empty());
}

TEST_CASE("a prefix whose body never arrives is TruncatedBody") {
    // Cut 10 bytes off the last message's 50-byte body.
    fix::TempItch f(fix::truncated(sampleStream(), 10));

    ItchReader r(f.path());
    CHECK(drain(r) == 4);                       // the last one is unreadable
    CHECK(r.termination() == Term::TruncatedBody);
    CHECK_FALSE(r.cerror().empty());
}

TEST_CASE("an implausible length prefix is BadFraming") {
    SUBCASE("zero") {
        fix::TempItch f(vec{0x00, 0x00, 0x53, 0x00});
        ItchReader r(f.path());
        CHECK(drain(r) == 0);
        CHECK(r.termination() == Term::BadFraming);
        CHECK(r.error_offset() == 0);
    }
    SUBCASE("above the maximum") {
        fix::TempItch f(vec{0xFF, 0xFF, 0x53, 0x00});
        ItchReader r(f.path());
        CHECK(drain(r) == 0);
        CHECK(r.termination() == Term::BadFraming);
    }
    SUBCASE("after a good message, so the offset points at the bad one") {
        vec bytes = fix::stream({ fix::system_event(kOpen, 'O') });
        bytes.push_back(0x00);
        bytes.push_back(0x02);                  // 2 is below kMinMsgLen
        bytes.push_back(0x41);
        bytes.push_back(0x00);

        fix::TempItch f(bytes);
        ItchReader r(f.path());
        CHECK(drain(r) == 1);
        CHECK(r.termination() == Term::BadFraming);
        CHECK(r.error_offset() == 14);          // right after the 14-byte S
    }
}

TEST_CASE("a length that disagrees with the table is counted, not fatal") {
    // Type 'A' with a 35-byte prefix. Framing accepts it (11..64) but the
    // table says 36, so it should count and keep going.
    vec bytes;
    bytes.push_back(0x00);
    bytes.push_back(0x23);                      // 35
    bytes.push_back(0x41);                      // 'A'
    bytes.resize(2 + 35, 0x00);

    fix::TempItch f(bytes);
    ItchReader r(f.path());

    CHECK(drain(r) == 1);
    CHECK(r.termination() == Term::CleanEOF);
    CHECK(r.lengthMismatch() == 1);
}

TEST_CASE("an unlisted type is skipped by its prefix without a mismatch") {
    vec bytes;
    bytes.push_back(0x00);
    bytes.push_back(0x14);                      // 20 bytes
    bytes.push_back('Z');                       // no table entry
    bytes.resize(2 + 20, 0x00);

    fix::TempItch f(bytes);
    ItchReader r(f.path());

    CHECK(drain(r) == 1);
    CHECK(r.termination() == Term::CleanEOF);
    CHECK(r.lengthMismatch() == 0);             // 0 entry means trust the prefix
}

TEST_CASE("results are identical across buffer sizes") {
    const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    uint64_t baselineBytes = 0;
    size_t   baselineCount = 0;
    {
        ItchReader r(f.path());
        baselineCount = drain(r);
        baselineBytes = r.bytesConsumed();
        REQUIRE(r.termination() == Term::CleanEOF);
    }

    // 1 is clamped to kWindow, which forces a refill on nearly every message.
    for (size_t sz : {size_t(1), size_t(67), size_t(100), size_t(4096)}) {
        CAPTURE(sz);
        ItchReader r(f.path(), sz);
        CHECK(drain(r) == baselineCount);
        CHECK(r.bytesConsumed() == baselineBytes);
        CHECK(r.termination() == Term::CleanEOF);
    }
}

TEST_CASE("fields survive a refill landing mid-stream") {
    const vec bytes = fix::stream({
        fix::add(kLoc, kT1, 1001, 'B', 100, "INTC", 265000),
        fix::add(kLoc, kT1 + 1, 1002, 'S', 200, "INTC", 265100),
        fix::add(kLoc, kT1 + 2, 1003, 'B', 300, "INTC", 264900)
    });
    fix::TempItch f(bytes);

    ItchReader r(f.path(), 1);                  // smallest legal window
    ItchMessage m;

    REQUIRE(r.next(m));
    CHECK(be64(m.msg + 11) == 1001ull);
    CHECK(be32(m.msg + 32) == 265000u);

    REQUIRE(r.next(m));
    CHECK(be64(m.msg + 11) == 1002ull);
    CHECK(be32(m.msg + 32) == 265100u);

    REQUIRE(r.next(m));
    CHECK(be64(m.msg + 11) == 1003ull);
    CHECK(be32(m.msg + 32) == 264900u);

    CHECK_FALSE(r.next(m));
    CHECK(r.termination() == Term::CleanEOF);
}

TEST_CASE("next keeps returning false once terminated") {
    fix::TempItch f(fix::stream({ fix::system_event(kOpen, 'O') }));

    ItchReader r(f.path());
    ItchMessage m;

    REQUIRE(r.next(m));
    REQUIRE_FALSE(r.next(m));
    CHECK(r.termination() == Term::CleanEOF);

    CHECK_FALSE(r.next(m));
    CHECK_FALSE(r.next(m));
    CHECK(r.messagesSeen() == 1);               // no double counting
}

TEST_CASE("a missing file is OpenFailed") {
    ItchReader r("/nonexistent/path/no_such.itch");

    CHECK_FALSE(r.is_open());
    CHECK(r.termination() == Term::OpenFailed);
    CHECK_FALSE(r.cerror().empty());

    ItchMessage m;
    CHECK_FALSE(r.next(m));
    CHECK(r.messagesSeen() == 0);
}
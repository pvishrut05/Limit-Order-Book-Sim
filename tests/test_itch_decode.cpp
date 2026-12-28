#include "doctest.h"
#include "ItchFixture.h"
#include "../include/ITCH/ItchDecode.h"
#include "../include/ITCH/ItchReader.h"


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
        fix::executed_price(kLoc, kT2+1, 15835012, 50, 7781, 'Y', 273000),
        fix::replace(kLoc, kT2+2, 15835012, 15835015, 16, 273000),
        fix::opaque('I', kLoc, kT2 + 3)
    });
}


vec sampleStream2(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kLoc, kOpen + 1, "INTC"),
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500),
        fix::broken_trade(kLoc, kT1 + 2, 15835012),
        fix::opaque('I', kLoc, kT2 + 1)
    });
}

vec sampleStream3(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kLoc, kOpen + 1, "INTC"),
        fix::add_mpid(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500, "OPT"),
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


TEST_CASE("decode S") {
    const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);

    CHECK_FALSE(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == 0);
    CHECK(nm.side == 0);
    CHECK(nm.size == 0);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 0);
}

TEST_CASE("decode R") {
    const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);

    CHECK_FALSE(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == 0);
    CHECK(nm.side == 0);
    CHECK(nm.size == 0);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 0);
}


TEST_CASE("decode B") {
    const vec bytes = sampleStream2();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);

    CHECK_FALSE(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == 0);
    CHECK(nm.side == 0);
    CHECK(nm.size == 0);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 0);
}


TEST_CASE("decode A"){
    //fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500)
    const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == 272500);
    CHECK(nm.side == -1);
    CHECK(nm.size == 100);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 1);
    CHECK(nm.order_id == 15835012);
}

TEST_CASE("decode F"){
    //fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500)
    const vec bytes = sampleStream3();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == 272500);
    CHECK(nm.side == -1);
    CHECK(nm.size == 100);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 1);
    CHECK(nm.order_id == 15835012);
}


vec sampleStreamX(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kLoc, kOpen + 1, "INTC"),
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500),
        fix::cancel(kLoc, kT1 + 1, 15835012, 50),
        fix::executed(kLoc, kT2, 15835012, 34, 7781),
        fix::opaque('I', kLoc, kT2 + 1)
    });
}
TEST_CASE("decode X"){
     const vec bytes = sampleStreamX();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == PRICE_ABSENT);
    CHECK(nm.side == SIDE_ABSENT);
    CHECK(nm.size == 50);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 2);
    CHECK(nm.order_id == 15835012);
}

vec sampleStreamD(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kLoc, kOpen + 1, "INTC"),
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500),
        fix::del(kLoc, kT1 + 1, 15835012),
        fix::opaque('I', kLoc, kT2 + 1)
    });
}

TEST_CASE("decode D"){
     const vec bytes = sampleStreamD();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == PRICE_ABSENT);
    CHECK(nm.side == SIDE_ABSENT);
    CHECK(nm.size == 0);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 3);
    CHECK(nm.order_id == 15835012);
}

TEST_CASE("decode E"){
     const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == PRICE_ABSENT);
    CHECK(nm.side == SIDE_ABSENT);
    CHECK(nm.size == 34);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 4);
    CHECK(nm.order_id == 15835012);
}


TEST_CASE("decode C"){
     const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m); 

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 273000);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.price == PRICE_ABSENT);
    CHECK(nm.side == SIDE_ABSENT);
    CHECK(nm.size == 50);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 4);
    CHECK(nm.order_id == 15835012);
}


vec sampleStreamP(){
    return fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::stock_directory(kLoc, kOpen + 1, "INTC"),
        fix::add(kLoc, kT1, 15835012, 'S', 100, "INTC", 272500),
        fix::hidden_trade(kLoc, kT2, 99999999, 'B', 500, "INTC", 275150, 7782),
        fix::opaque('I', kLoc, kT2 + 1)
    });
}

TEST_CASE("decode P maps to hidden execution, not to an add") {
    fix::TempItch f(sampleStreamP());
    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);
    
  
    CHECK(decodeItch(m, nm));

    CHECK(nm.type == 5);
    CHECK(nm.order_id == 99999999);
    CHECK(nm.side == 1);             
    CHECK(nm.size == 500);
    CHECK(nm.price == 275150);
    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 0);
    CHECK(nm.timestamp_ns == kT2);
}


TEST_CASE("decode Q carries eight-byte shares and no side") {
    fix::TempItch f(fix::stream({
        fix::system_event(kOpen, 'O'),
        fix::cross(kLoc, kT1, 1000000, "INTC", 272500, 9001, 'O')
    }));
    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};

    r.next(m);
    r.next(m);


    CHECK(decodeItch(m, nm));

    CHECK(nm.type == 6);
    CHECK(nm.size == 1000000);
    CHECK(nm.price == 272500);
    CHECK(nm.side == SIDE_ABSENT);        
    CHECK(nm.order_id == 0);              
    CHECK(nm.new_order_id == 0);
    CHECK(nm.exec_price == 0);
}

TEST_CASE("decode H encodes each trading state") {
    struct Case { char code; int64_t expected; const char* name; };
    const Case cases[] = {
        {'H', STATE_HALTED,  "halted"},
        {'P', STATE_PAUSED,  "paused"},
        {'Q', STATE_QUOTE,   "quotation only"},
        {'T', STATE_TRADING, "trading"},
    };

    for(const Case& c : cases){
        CAPTURE(c.name);

        fix::TempItch f(fix::stream({
            fix::trading_action(kLoc, kT1, "INTC", c.code, "LUDP")
        }));
        ItchReader r(f.path());

        ItchMessage m;
        NormalizedMessage nm{};
        r.next(m);
      
        CHECK(decodeItch(m, nm));

        CHECK(nm.type  == 7);
        CHECK(nm.price == c.expected);
        CHECK(nm.side  == -1);            
        CHECK(nm.order_id == 0);
        CHECK(nm.size == 0);
        CHECK(nm.new_order_id == 0);
        CHECK(nm.exec_price == 0);
        CHECK(nm.timestamp_ns == kT1);
    }
}



TEST_CASE("decode U"){
     const vec bytes = sampleStream();
    fix::TempItch f(bytes);

    ItchReader r(f.path());
    REQUIRE(r.is_open());

    ItchMessage m;
    NormalizedMessage nm{};
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m);
    r.next(m); 
    r.next(m);

    CHECK(decodeItch(m, nm));

    CHECK(nm.exec_price == 0);
    CHECK(nm.new_order_id == 15835015);
    CHECK(nm.price == 273000);
    CHECK(nm.side == SIDE_ABSENT);
    CHECK(nm.size == 16);
    CHECK(nm.timestamp_ns == m.timestamp);
    CHECK(nm.type == 8);
    CHECK(nm.order_id == 15835012);
}


// tests/test_order_book_conservation.cpp
#include "doctest.h"
#include "../include/OrderBook.h"

namespace {

// added - removed must equal both totals, at every point.
void checkConserved(const OrderBook& b){
    const uint64_t net = b.shares_added() - b.shares_removed();
    CHECK(net == b.level_shares());
    CHECK(net == b.order_shares());
}

} // namespace


TEST_CASE("shares are conserved across every mutator") {
    OrderBook b;                                  // strict, never seeded

    b.New(1, 500, 265000, 1);
    CHECK(b.shares_added() == 500);
    checkConserved(b);

    b.New(2, 300, 264900, 1);
    checkConserved(b);

    b.New(3, 400, 265100, -1);                    // ask side
    checkConserved(b);

    // Removals arrive with no price or side, as they do on the ITCH path.
    b.Cancel(1, 200, PRICE_ABSENT, SIDE_ABSENT);  // order 1: 500 -> 300
    CHECK(b.shares_removed() == 200);
    checkConserved(b);

    b.Execute(1, 100, PRICE_ABSENT, SIDE_ABSENT); // order 1: 300 -> 200
    CHECK(b.shares_removed() == 300);
    checkConserved(b);

    b.Replace(1, 4, 400, 265200);                 // 200 out, 400 in
    CHECK(b.shares_removed() == 500);
    CHECK(b.shares_added()   == 1600);
    checkConserved(b);

    b.Delete(2, 0, PRICE_ABSENT, SIDE_ABSENT);    // order 2: 300 out
    CHECK(b.shares_removed() == 800);
    checkConserved(b);

    // Net: 1600 added, 800 removed. Resting: order 3 (400) + order 4 (400).
    CHECK(b.shares_added() - b.shares_removed() == 800);
    CHECK(b.live_orders() == 2);
}

TEST_CASE("an execution that empties an order keeps conservation") {
    OrderBook b;
    b.New(1, 500, 265000, 1);
    b.Execute(1, 500, PRICE_ABSENT, SIDE_ABSENT);

    CHECK(b.live_orders() == 0);
    CHECK(b.level_shares() == 0);
    CHECK(b.order_shares() == 0);
    CHECK(b.shares_added() == b.shares_removed());
}

TEST_CASE("a replace at the same price conserves shares") {
    OrderBook b;
    b.New(1, 500, 265000, 1);
    b.Replace(1, 2, 300, 265000);                 // price unchanged

    CHECK(b.shares_added()   == 800);             // 500 + 300
    CHECK(b.shares_removed() == 500);
    CHECK(b.level_shares()   == 300);
    CHECK(b.order_shares()   == 300);
}

TEST_CASE("peak concurrent orders is a high-water mark, not a current count") {
    OrderBook b;
    b.New(1, 100, 265000, 1);
    b.New(2, 100, 264900, 1);
    b.New(3, 100, 264800, 1);
    CHECK(b.peak_live_orders() == 3);

    b.Delete(1, 0, PRICE_ABSENT, SIDE_ABSENT);
    b.Delete(2, 0, PRICE_ABSENT, SIDE_ABSENT);
    CHECK(b.live_orders() == 1);
    CHECK(b.peak_live_orders() == 3);             // unchanged by removals
}

TEST_CASE("seed resets the conservation counters") {
    OrderBook b;
    b.New(1, 500, 265000, 1);
    REQUIRE(b.shares_added() == 500);

    TopOfBook snap{};
    snap.bid[0] = {265000, 1000};
    snap.n_bid  = 1;
    b.seed(snap);

    CHECK(b.shares_added()   == 0);
    CHECK(b.shares_removed() == 0);
    CHECK(b.peak_live_orders() == 0);
    // Seeding injects anonymous depth with no backing orders, so conservation
    // deliberately does NOT hold afterwards. This is the LOBSTER path only.
    CHECK(b.level_shares() == 1000);
    CHECK(b.order_shares() == 0);
}
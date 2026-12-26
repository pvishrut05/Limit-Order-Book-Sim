// tests/test_order_book_remove.cpp
#include "doctest.h"
#include "OrderBook.h"

static OrderBook seeded_two_orders() {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 2650, 1);   // bid
    b.New(1002, 300, 2650, 1);   // same level
    b.New(2001, 400, 2651, -1);  // ask
    return b;
}

TEST_CASE("execute against a known id") {
    OrderBook b = seeded_two_orders();
    b.Execute(2001, 150, 2651, -1);

    TopOfBook t = b.top(5);
    CHECK(t.n_ask == 1);
    CHECK(t.ask[0].size == 250);
}

TEST_CASE("delete empties a level when it was the only order") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 2650, 1);
    b.New(1002, 300, 2649, 1);

    b.Delete(1001, 500, 2650, 1);

    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);
    CHECK(t.bid[0].price == 2649);   // level erased, not left at zero
    CHECK(t.bid[0].size  == 300);
}

TEST_CASE("delete leaves the level when other orders remain") {
    OrderBook b = seeded_two_orders();
    b.Delete(1001, 500, 2650, 1);

    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);
    CHECK(t.bid[0].price == 2650);
    CHECK(t.bid[0].size  == 300);
}

TEST_CASE("reduce subtracts the amount, not the remainder") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 2650, 1);
    b.Cancel(1001, 200, 2650, 1);    // remove 200, leaving 300

    TopOfBook t = b.top(5);
    CHECK(t.bid[0].size == 300);     // 100 would mean it was read as "new size"
}

TEST_CASE("reduce to zero erases the level") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 2650, 1);
    b.New(1002, 300, 2649, 1);
    b.Cancel(1001, 500, 2650, 1);

    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);
    CHECK(t.bid[0].price == 2649);
}



TEST_CASE("execute consuming the whole order erases the level") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(2001, 400, 2651, -1);
    b.Execute(2001, 400, 2651, -1);

    TopOfBook t = b.top(5);
    CHECK(t.n_ask == 0);
}

TEST_CASE("unknown id falls back to the message and counts") {
    OrderBook b;
    b.set_tolerate_unknown(true);

    TopOfBook snap{};
    snap.bid[0] = {2650, 1000};
    snap.n_bid  = 1;
    snap.ask[0] = {2651, 800};
    snap.n_ask  = 1;
    b.seed(snap);                     // anonymous depth, orders_ is empty

    CHECK(b.unknown_id_hits() == 0);

    b.Delete(999999, 400, 2650, 1);   // an id we never saw
    CHECK(b.unknown_id_hits() == 1);

    TopOfBook t = b.top(5);
    CHECK(t.bid[0].size == 600);

    b.Cancel(888888, 300, 2650, 1);
    b.Execute(777777, 200, 2651, -1);
    CHECK(b.unknown_id_hits() == 3);

    t = b.top(5);
    CHECK(t.bid[0].size == 300);
    CHECK(t.ask[0].size == 600);
}

TEST_CASE("unknown-id delete that empties seeded depth") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    TopOfBook snap{};
    snap.bid[0] = {2650, 500};
    snap.bid[1] = {2649, 300};
    snap.n_bid  = 2;
    b.seed(snap);

    b.Delete(999999, 500, 2650, 1);

    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);
    CHECK(t.bid[0].price == 2649);
}


//Replace test cases

TEST_CASE("replace moves the order to a new level") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 265000, 1);   // bid, best
    b.New(1002, 300, 264900, 1);   // bid, behind it

    b.Replace(1001, 1003, 700, 264700);

    TopOfBook t = b.top(5);
    // n_bid == 1 would mean the new order was never added.
    // n_bid == 3 would mean the old level was left behind.
    CHECK(t.n_bid == 2);
    CHECK(t.bid[0].price == 264900);  CHECK(t.bid[0].size == 300);
    CHECK(t.bid[1].price == 264700);  CHECK(t.bid[1].size == 700);
}

TEST_CASE("the old reference is dead after a replace") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 265000, 1);
    b.Replace(1001, 1003, 700, 264700);

    REQUIRE(b.unknown_id_hits() == 0);

    b.Delete(1001, 500, 265000, 1);   // a stale record would be found here

    CHECK(b.unknown_id_hits() == 1);  // 0 means 1001 is still in orders_
    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);              // and the replaced order is untouched
    CHECK(t.bid[0].price == 264700);  CHECK(t.bid[0].size == 700);
}

TEST_CASE("the new reference is live after a replace") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 265000, 1);
    b.Replace(1001, 1003, 700, 264700);

    b.Execute(1003, 200, 264700, 1);

    // The level size comes out at 500 either way, because the unknown-id
    // fallback would remove 200 from 264700 too. The hit counter is what
    // distinguishes "resolved by reference" from "guessed from the message".
    CHECK(b.unknown_id_hits() == 0);
    TopOfBook t = b.top(5);
    CHECK(t.bid[0].size == 500);
}

TEST_CASE("replace at the same price still re-queues") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 265000, 1);
    b.Replace(1001, 1003, 300, 265000);   // price unchanged, size reduced

    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);
    CHECK(t.bid[0].price == 265000);
    CHECK(t.bid[0].size == 300);

    // Level sizes are identical whether this was a remove-and-add or an
    // in-place size edit. Only the reference identity tells them apart.
    b.Delete(1001, 500, 265000, 1);
    CHECK(b.unknown_id_hits() == 1);
}

TEST_CASE("replace preserves the side the message does not carry") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(2001, 400, 265100, -1);   // ask
    b.New(1001, 500, 265000, 1);    // bid

    b.Replace(2001, 2003, 250, 265200);

    TopOfBook t = b.top(5);
    CHECK(t.n_ask == 1);
    CHECK(t.ask[0].price == 265200);  CHECK(t.ask[0].size == 250);
    CHECK(t.n_bid == 1);              // a lost or flipped side lands here
    CHECK(t.bid[0].price == 265000);  CHECK(t.bid[0].size == 500);
}

TEST_CASE("replace into a level that already has resting size") {
    OrderBook b;
    b.set_tolerate_unknown(true);
    b.New(1001, 500, 265000, 1);
    b.New(1002, 300, 264900, 1);

    b.Replace(1001, 1003, 200, 264900);   // joins 1002's level

    TopOfBook t = b.top(5);
    CHECK(t.n_bid == 1);
    CHECK(t.bid[0].price == 264900);
    CHECK(t.bid[0].size == 500);          // 300 + 200, not overwritten to 200
}



// TEST_CASE("orders_ and the price map stay consistent") {
//     OrderBook b = seeded_two_orders();
//     CHECK(b.order_count() == 3);

//     b.Cancel(1001, 200, 2650, 1);     // partial: order survives
//     CHECK(b.order_count() == 3);

//     b.Cancel(1001, 300, 2650, 1);     // remainder: order gone
//     CHECK(b.order_count() == 2);
// }
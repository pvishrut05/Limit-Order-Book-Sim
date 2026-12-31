#include "doctest.h"

#include "../include/Apply.h"
#include "../include/LobsterMessageReader.h"

#include <filesystem>
#include <fstream>

namespace {

struct TempCsv {
    std::filesystem::path path = std::filesystem::temp_directory_path() / "lobsim_lobster_messages.csv";

    explicit TempCsv(const char* text){ std::ofstream(path) << text; }

    ~TempCsv(){
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};

}

TEST_CASE("lobster rows land in the right fields") {
    TempCsv csv("34200.005742728,4,15835012,34,275200,-1\n"
                "34200.00624102,1,16114545,100,275300,1\n");

    std::vector<NormalizedMessage> msgs;
    REQUIRE(LobsterMessageReader(msgs, csv.path.string()) == 0);
    REQUIRE(msgs.size() == 2);

    CHECK(msgs[0].timestamp_ns == 34200005742728ull);
    CHECK(msgs[0].type == 4);
    CHECK(msgs[0].order_id == 15835012);
    CHECK(msgs[0].new_order_id == 0);
    CHECK(msgs[0].size == 34);
    CHECK(msgs[0].price == 275200);
    CHECK(msgs[0].side == -1);

    CHECK(msgs[1].timestamp_ns == 34200006241020ull);
    CHECK(msgs[1].side == 1);
}

TEST_CASE("a lobster add reaches the book") {
    TempCsv csv("34200.00624102,1,16114545,100,275300,1\n");

    std::vector<NormalizedMessage> msgs;
    REQUIRE(LobsterMessageReader(msgs, csv.path.string()) == 0);
    REQUIRE(msgs.size() == 1);

    OrderBook book;
    apply(book, msgs[0]);

    const TopOfBook top = book.top(1);
    REQUIRE(top.n_bid == 1);
    CHECK(top.bid[0].price == 275300);
    CHECK(top.bid[0].size == 100);
}

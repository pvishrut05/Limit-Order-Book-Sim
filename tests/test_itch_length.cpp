#include "doctest.h"


#include "../include/ITCH/be.h"
#include "../include/ITCH/ItchLengths.h"

#include <cstdint>

TEST_CASE("decoded types carry their documented length") {
    CHECK(kItchMsgLen['S'] == 12);
    CHECK(kItchMsgLen['R'] == 39);
    CHECK(kItchMsgLen['H'] == 25);
    CHECK(kItchMsgLen['A'] == 36);
    CHECK(kItchMsgLen['F'] == 40);
    CHECK(kItchMsgLen['E'] == 31);
    CHECK(kItchMsgLen['C'] == 36);
    CHECK(kItchMsgLen['X'] == 23);
    CHECK(kItchMsgLen['D'] == 19);
    CHECK(kItchMsgLen['U'] == 35);
    CHECK(kItchMsgLen['P'] == 44);
    CHECK(kItchMsgLen['Q'] == 40);
    CHECK(kItchMsgLen['B'] == 19);
}

TEST_CASE("skipped types carry their documented length too") {
    CHECK(kItchMsgLen['Y'] == 20);
    CHECK(kItchMsgLen['L'] == 26);
    CHECK(kItchMsgLen['V'] == 35);
    CHECK(kItchMsgLen['W'] == 12);
    CHECK(kItchMsgLen['K'] == 28);
    CHECK(kItchMsgLen['J'] == 35);
    CHECK(kItchMsgLen['I'] == 50);
    CHECK(kItchMsgLen['N'] == 20);
    CHECK(kItchMsgLen['O'] == 52);
}

TEST_CASE("lowercase h and uppercase H are different messages") {
    CHECK(kItchMsgLen['H'] == 25);   // Stock Trading Action
    CHECK(kItchMsgLen['h'] == 21);   // Operational Halt
}

TEST_CASE("D and B share a length but are different messages") {
    // Both 19 bytes: eleven of header plus one 8-byte field. D names an
    // order, B names a trade. A length check cannot tell them apart.
    CHECK(kItchMsgLen['D'] == kItchMsgLen['B']);
}

TEST_CASE("unlisted types fall through to trusting the prefix") {
    CHECK(kItchMsgLen['Z'] == 0);
    CHECK(kItchMsgLen[0]   == 0);
    CHECK(kItchMsgLen[255] == 0);

    CHECK(itchLengthOk('Z', 1));
    CHECK(itchLengthOk('Z', 4000));
    CHECK(itchLengthOk(0xFF, 7));
}

TEST_CASE("itch_length_ok accepts only the documented length") {
    CHECK(itchLengthOk('A', 36));
    CHECK_FALSE(itchLengthOk('A', 35));
    CHECK_FALSE(itchLengthOk('A', 37));
    CHECK_FALSE(itchLengthOk('A', 0));

    CHECK(itchLengthOk('D', 19));
    CHECK_FALSE(itchLengthOk('D', 23));   // an X's length on a D
}

TEST_CASE("the maximum covers every type, not only the decoded ones") {
    CHECK(maxItchMesLen >= 52);            // 'O' is the longest
    CHECK(maxItchMesLen >= 50);            // 'I' is the longest you'll meet in 2019
    for (int t = 0; t < 256; ++t) {
        CAPTURE(t);
        CHECK(maxItchMesLen >= kItchMsgLen[t]);
    }
}

TEST_CASE("no listed type is shorter than the header it must contain") {
    for (int t = 0; t < 256; ++t) {
        if (kItchMsgLen[t] == 0) continue;
        CAPTURE(t);
        CHECK(kItchMsgLen[t] >= 12);     // 11 header bytes plus at least one
    }
}
// tests/test_byte_order.cpp
#include "doctest.h"
#include "../include/ITCH/be.h"
#include <cstdint>

TEST_CASE("be16 reads two bytes big-endian") {
    const uint8_t len12[]  = {0x00, 0x0c};
    CHECK(be16(len12) == 12u);              // a System Event length prefix

    const uint8_t len39[]  = {0x00, 0x27};
    CHECK(be16(len39) == 39u);              // a Stock Directory length prefix

    const uint8_t locate[] = {0x05, 0xfc};
    CHECK(be16(locate) == 1532u);
}

TEST_CASE("be16 does not sign-extend a high byte") {
    const uint8_t hi[]  = {0x80, 0x00};
    CHECK(be16(hi) == 32768u);

    const uint8_t all[] = {0xff, 0xff};
    CHECK(be16(all) == 65535u);
}

TEST_CASE("be32 reads four bytes big-endian") {
    const uint8_t shares[] = {0x00, 0x00, 0x00, 0x64};
    CHECK(be32(shares) == 100u);

    const uint8_t p2725[]  = {0x00, 0x04, 0x28, 0x74};
    CHECK(be32(p2725) == 272500u);          // $27.25 in 1/10000

    const uint8_t p2752[]  = {0x00, 0x04, 0x33, 0x00};
    CHECK(be32(p2752) == 275200u);          // $27.52
}

TEST_CASE("be32 does not sign-extend a high byte") {
    const uint8_t hi[]  = {0x80, 0x00, 0x00, 0x00};
    CHECK(be32(hi) == 2147483648u);

    const uint8_t all[] = {0xff, 0xff, 0xff, 0xff};
    CHECK(be32(all) == 4294967295u);
}

TEST_CASE("be64 reads eight bytes big-endian") {
    const uint8_t ref4242[] = {0x00,0x00,0x00,0x00,0x00,0x00,0x10,0x92};
    CHECK(be64(ref4242) == 4242ull);

    const uint8_t ref15m[]  = {0x00,0x00,0x00,0x00,0x00,0xf1,0x9f,0x84};
    CHECK(be64(ref15m) == 15835012ull);
}

TEST_CASE("be64 does not sign-extend a high byte") {
    const uint8_t hi[]  = {0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    CHECK(be64(hi) == 9223372036854775808ull);

    const uint8_t all[] = {0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
    CHECK(be64(all) == 18446744073709551615ull);
}

TEST_CASE("be48 assembles the six-byte timestamp") {
    const uint8_t open[]  = {0x1f,0x1a,0xce,0xd9,0xf0,0x00};
    CHECK(be48(open) == 34200000000000ull);     // 09:30:00.000000000

    const uint8_t early[] = {0x0a,0x0a,0x60,0xaa,0xdb,0x93};
    CHECK(be48(early) == 11039687760787ull);    // 03:03:59.687760787
}

TEST_CASE("be48 does not sign-extend — the signed-char bug") {
    const uint8_t hi[] = {0x80,0x00,0x00,0x00,0x00,0x00};
    CHECK(be48(hi) == 140737488355328ull);
    CHECK(be48(hi) != 0xFFFF800000000000ull);   // what a signed char produces

    const uint8_t all[] = {0xff,0xff,0xff,0xff,0xff,0xff};
    CHECK(be48(all) == 281474976710655ull);     // 2^48 - 1
}

TEST_CASE("be48 never sets the top sixteen bits, whichever byte is high") {
    for (int i = 0; i < 6; ++i) {
        uint8_t b[6] = {0,0,0,0,0,0};
        b[i] = 0xff;
        CAPTURE(i);
        CHECK(be48(b) < (1ull << 48));
    }
}

TEST_CASE("the helpers read correctly at unaligned offsets") {
    // A complete framed Add Order, exactly as it sits in the file.
    const uint8_t frame[] = {
        0x00, 0x24,                                 // length prefix: 36
        0x41,                                       // 'A'
        0x05, 0xfc,                                 // locate 1532
        0x00, 0x00,                                 // tracking number
        0x1f, 0x1a, 0xce, 0xd9, 0xf0, 0x00,         // timestamp 09:30:00
        0x00,0x00,0x00,0x00,0x00,0x00,0x10,0x92,    // order ref 4242
        0x53,                                       // 'S', sell
        0x00,0x00,0x00,0x64,                        // 100 shares
        0x49,0x4e,0x54,0x43,0x20,0x20,0x20,0x20,    // "INTC    "
        0x00,0x04,0x28,0x74                         // $27.25
    };
    static_assert(sizeof frame == 38, "2-byte prefix plus a 36-byte message");

    CHECK(be16(frame) == 36u);

    const uint8_t* msg = frame + 2;                 // points at the type byte
    CHECK(msg[0] == 'A');
    CHECK(be16(msg + 1)  == 1532u);
    CHECK(be48(msg + 5)  == 34200000000000ull);     // sits at frame+7, odd
    CHECK(be64(msg + 11) == 4242ull);               // sits at frame+13, odd
    CHECK(msg[19] == 'S');
    CHECK(be32(msg + 20) == 100u);
    CHECK(be32(msg + 32) == 272500u);
}
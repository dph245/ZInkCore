// SPDX-License-Identifier: MIT
#include "test.h"
#define CONFIG_ZEPHCORE_PAIR_TRACE 1
#define CONFIG_ZEPHCORE_PAIR_TEST 1
#define CONFIG_ZEPHCORE_PAIR_GUARD 1
#define CONFIG_ZEPHCORE_GSV_START 1
#include "gps_pair.h"
#include <string>

namespace {
void receive(GpsPair &p, const std::string &text) {
    p.feed(reinterpret_cast<const uint8_t *>(text.data()), text.size());
}
std::string report(GpsPair &p, const char *cmd = "gps pair") {
    char out[160] = {};
    return p.command(cmd, out, sizeof(out)) ? out : "";
}
}

TEST(pair_roundtrip, "UNIT-PAIR-001", "GSV query, volatile enable, progress, final ACK and independent readback") {
    GpsPair p;
    p.wake();
    CHECK(std::string(p.step()) == "$PAIR063,-1*0F\r\n");
    receive(p, "$PAIR001,063,0*3E\r\n$PAIR063,0,1*3E\r\n$PAIR063,3,0*3C\r\n");
    CHECK(report(p,"gps pair rates").find("GGA:1 GLL:-1 GSA:-1 GSV:0") != std::string::npos);
    CHECK(std::string(p.step()) == "$PAIR063,3*20\r\n");
    receive(p, "$PAIR001,063,0*3E\n$PAIR063,");
    receive(p, "3,0*3C\r\n");
    CHECK(std::string(p.step()) == "$PAIR062,3,1*3C\r\n");
    receive(p, "$PAIR001,062,1*3E\n");
    CHECK(report(p).find("set:1") != std::string::npos);
    receive(p, "$PAIR001,062,0*3F\r\n");
    CHECK(std::string(p.step()) == "$PAIR063,3*20\r\n");
    receive(p, "$PAIR001,063,0*3E\r\n$PAIR063,3,1*3D\r\n");
    CHECK(!p.step());
    CHECK(report(p) == "> cycle:1 phase:done tx:4 pre:0 set:0 post:1 ack_all:0 ack_pre:0 ack_post:0");
}

TEST(pair_already, "UNIT-PAIR-002", "Skip SET when enabled and do not carry old results into next wake") {
    GpsPair p;
    p.wake();
    p.step();
    p.step();
    receive(p, "$PAIR063,3,01*0D\r\n");
    CHECK(std::string(p.step()) == "$PAIR063,3*20\r\n");
    CHECK(!p.step());
    CHECK(report(p).find("tx:3 pre:1 set:-1 post:-1") != std::string::npos);
    p.wake();
    CHECK(report(p).find("cycle:2 phase:idle tx:0 pre:-1") != std::string::npos);
    p.step();
    p.stop();
    CHECK(!p.step());
}

TEST(pair_errors, "UNIT-PAIR-003", "Bad checksums, unrelated types and late replies cannot confirm the write") {
    GpsPair p;
    p.wake();
    p.step();
    p.step();
    receive(p, "$PAIR063,3,1*00\n$PAIR063,3,21*0F\n$PAIR063,0,1*3E\n");
    CHECK(std::string(p.step()) == "$PAIR062,3,1*3C\r\n");
    receive(p, "$PAIR001,062,4*3B\n");
    p.step();
    receive(p, "$PAIR001,062,0*3F\n$PAIR063,3,0*3C\n");
    CHECK(report(p).find("pre:-1 set:4 post:0") != std::string::npos);
    CHECK(report(p,"gps pair rx").find("invalid:2 other:2") != std::string::npos);
}

TEST(pair_rx, "UNIT-PAIR-004", "Control counters cover the same input as GSV even without PAIR replies") {
    GpsPair p;
    receive(p, "$GNGGA,1*55\r\n$GPRMC,1*56\n$GPG");
    receive(p, "SV,1*48\n");
    CHECK(report(p, "gps pair rx").find("lines:3 gga:1 rmc:1 gsv:1 pair:0") != std::string::npos);
    CHECK(report(p, "gps pair set").empty());
    p.wake();
    for (int i = 0; i < 4; ++i) CHECK(p.step());
    CHECK(!p.step());
    CHECK(report(p).find("tx:4 pre:-1 set:-1 post:-1") != std::string::npos);
}

TEST(pair_raw, "UNIT-PAIR-005", "Capture before parser, unchanged checksum, no position fields") {
    GpsPair p;
    receive(p, "$GPGGA,private\n$PAIR001,06");
    receive(p, "2,0*00\r\n$PAIR999,1,,2*FF\n$GNRMC,private\n");
    CHECK(report(p,"gps pair raw") == "> stored:2 total:2 dropped:0 unknown:0 excess:0");
    CHECK(report(p,"gps pair raw 1") == "> rx:1 p:0/1 len:17 $PAIR001,062,0*00");
    CHECK(report(p,"gps pair ids") == "> p:0/1 001:1 999:1");
    CHECK(report(p,"gps pair rx").find("invalid:2") != std::string::npos);
    CHECK(report(p,"gps pair raw 2") == "> empty");
    for (auto cmd : {"gps pair raw 16", "gps pair raw -1", "gps pair raw 1x", "gps pair ids 100",
                     "gps pair trace 0 extra", "gps pair raw 0 "}) CHECK(report(p,cmd).empty());
}

TEST(pair_long, "UNIT-PAIR-006", "Reassemble all 255 bytes and refuse truncated lines") {
    GpsPair p;
    std::string line = "$PAIR020," + std::string(243, 'A') + "*33";
    CHECK(line.size() == 255);
    receive(p, line + "\n" + line + "X\n$PAIR001,bad$GPGGA,private\n");
    CHECK(report(p,"gps pair raw") == "> stored:1 total:1 dropped:2 unknown:0 excess:0");
    std::string joined;
    for (int i = 0; i < 3; ++i) {
        auto cmd = "gps pair raw 0 " + std::to_string(i);
        auto part = report(p,cmd.c_str());
        auto prefix = "> rx:1 p:" + std::to_string(i) + "/3 len:255 ";
        CHECK(part.find(prefix) == 0);
        joined += part.substr(prefix.size());
    }
    CHECK(joined == line);
    CHECK(report(p,"gps pair raw 0 3") == "Error, invalid page");
}

TEST(pair_trace, "UNIT-PAIR-007", "Time order and correlation survive sleep and wake") {
    GpsPair p;
    p.wake();
    std::string tx = p.step();
    p.transmit(reinterpret_cast<const uint8_t *>(tx.data()), tx.size(), 1200);
    std::string ack = "$PAIR001,063,0*3E\r\n";
    p.feed(reinterpret_cast<const uint8_t *>(ack.data()), ack.size(), 1234);
    p.stop();
    p.wake();
    CHECK(report(p,"gps pair trace") == "> p:0/1 1234:R1/001 1200:T063,-1");
    CHECK(report(p,"gps pair raw 0").find(ack.substr(0,17)) != std::string::npos);
}

TEST(pair_history, "UNIT-PAIR-008", "Wrap both rings, count all known IDs, bound identifier table") {
    GpsPair p;
    for (int i = 0; i < 50; ++i) receive(p,"$PAIR100," + std::to_string(i) + "\n");
    CHECK(report(p,"gps pair raw 15").find("rx:35 ") != std::string::npos);
    CHECK(report(p,"gps pair trace 11") == "> p:11/12 0:R6/100 0:R5/100 0:R4/100 0:R3/100");
    for (int i = 101; i <= 132; ++i) receive(p,"$PAIR" + std::to_string(i) + ",1\n");
    CHECK(report(p,"gps pair ids").find("100:50") != std::string::npos);
    CHECK(report(p,"gps pair ids 4") == "> p:4/5 128:1 129:1 130:1 131:1");
    CHECK(report(p,"gps pair raw") == "> stored:16 total:82 dropped:0 unknown:0 excess:1");
}

TEST(pair_control, "UNIT-PAIR-009", "Pre/post probes, corrupt ACK, early lock and release success") {
    GpsPair p;
    unsigned gap;
    auto rx = [&](const char *s, unsigned ms) {
        p.feed(reinterpret_cast<const uint8_t *>(s), strlen(s), ms);
    };
    p.wake();
    rx("$PAIR021,AG3335M_V2*63\r\n", 50);
    CHECK(std::string(p.testStep(100,gap)) == "$PAIR021*39\r\n" && gap == 900);
    rx("$PAIR001,021,0*38\r\n", 110);
    rx("$PAIR021,AG3335M_V2*63\r\n", 120);
    CHECK(std::string(p.testStep(1000,gap)) == "$PAIR382,1*2E\r\n" && gap == 40);
    rx("$PAIR001,382,0*00\r\n", 1010);
    CHECK(std::string(p.testStep(1040,gap)) == "$PAIR382,1*2E\r\n");
    rx("$PAIR001,382,0*32\r\n", 1050);
    CHECK(std::string(p.testStep(1080,gap)) == "$PAIR021*39\r\n" && gap == 900);
    rx("$PAIR021,AG3335M_V2*63\r\n", 1090);
    CHECK(report(p,"gps pair test").find("pre:0@10 v:1@20 lock:2/0 post:-1@-1 v:1@10") != std::string::npos);
    CHECK(p.testStep(1980,gap) && gap == 250);
    CHECK(p.testStep(2230,gap));
    rx("$PAIR063,3,0*3C\r\n", 2250);
    CHECK(std::string(p.testStep(2480,gap)) == "$PAIR062,3,1*3C\r\n");
    CHECK(p.testStep(2730,gap));
    rx("$PAIR063,3,1*3D\r\n", 2750);
    CHECK(std::string(p.testStep(2980,gap)) == "$PAIR382,0*2F\r\n");
    CHECK(report(p,"gps pair guard").find("result:enabled") != std::string::npos);
    rx("$PAIR001,382,0*32\r\n", 2990);
    CHECK(!p.testStep(3020,gap));
    CHECK(report(p,"gps pair test").find("unlock:1/0") != std::string::npos);
}

TEST(pair_limits, "UNIT-PAIR-010", "No replies, bounded retries and cancellation across wakes") {
    GpsPair p;
    unsigned gap;
    p.wake();
    CHECK(p.testStep(0,gap));
    for (unsigned i=1; i<=100; ++i) {
        CHECK(std::string(p.testStep(100*i,gap)) == "$PAIR382,1*2E\r\n");
        CHECK(gap == (i%25 ? 40u : 700u));
    }
    for (unsigned i=0; i<4; ++i) CHECK(std::string(p.testStep(11000+i*40,gap)) == "$PAIR382,0*2F\r\n");
    CHECK(report(p,"gps pair guard").find("result:no-lock lock:100/-1 reads:0 writes:0") != std::string::npos);
    CHECK(!p.testStep(11200,gap));
    CHECK(report(p,"gps pair test").find("lock:100/-1") != std::string::npos);
    CHECK(report(p,"gps pair test").find("unlock:4/-1") != std::string::npos);
    CHECK(!p.releaseStep());
    p.wake();
    CHECK(p.testStep(0,gap));
    CHECK(!p.releaseStep());
    p.wake();
    CHECK(p.testStep(0,gap));
    CHECK(p.testStep(900,gap));
    for (unsigned i=0; i<4; ++i) CHECK(std::string(p.releaseStep()) == "$PAIR382,0*2F\r\n");
    CHECK(!p.releaseStep());
    CHECK(!p.testStep(1200,gap));
}

TEST(pair_guard, "UNIT-PAIR-011", "Guard read and write limits, delayed lock and missing readback") {
    for (int mode=0; mode<4; ++mode) {
        GpsPair p;
        p.wake();
        unsigned gap = 0, now = 0;
        auto next = [&]() {
            now += gap;
            auto cmd = p.testStep(now,gap);
            return std::string(cmd ? cmd : "");
        };
        CHECK(next() == "$PAIR021*39\r\n");
        for (int i=0; i<26; ++i) CHECK(next() == "$PAIR382,1*2E\r\n");
        receive(p,"$PAIR001,382,0*32\r\n");
        CHECK(next() == "$PAIR021*39\r\n");
        CHECK(next() == "$PAIR063,-1*0F\r\n");
        CHECK(next() == "$PAIR063,3*20\r\n");
        if (mode == 0) {
            receive(p,"$PAIR063,3,0*FF\r\n");
            CHECK(next() == "$PAIR063,3*20\r\n");
            CHECK(next() == "$PAIR063,3*20\r\n");
        } else if (mode == 1) {
            receive(p,"$PAIR063,3,1*3D\r\n");
            CHECK(next() == "$PAIR063,3*20\r\n");
            receive(p,"$PAIR063,3,1*3D\r\n");
        } else {
            receive(p,"$PAIR063,3,0*3C\r\n");
            CHECK(next() == "$PAIR062,3,1*3C\r\n");
            receive(p,"$PAIR001,062,0*3F\r\n");
            CHECK(next() == "$PAIR063,3*20\r\n");
            if (mode == 2) {
                CHECK(next() == "$PAIR063,3*20\r\n");
                CHECK(next() == "$PAIR063,3*20\r\n");
            } else {
                receive(p,"$PAIR063,3,0*3C\r\n");
                CHECK(next() == "$PAIR062,3,1*3C\r\n");
                CHECK(next() == "$PAIR063,3*20\r\n");
                receive(p,"$PAIR063,3,0*3C\r\n");
            }
        }
        CHECK(next() == "$PAIR382,0*2F\r\n");
        const char *results[] = {"no-read","enabled","no-verify","disabled"};
        CHECK(report(p,"gps pair guard").find(results[mode]) != std::string::npos);
    }
}

TEST(pair_first_burst, "UNIT-PAIR-012", "Accept last initial lock ACK and retain warm limit") {
    GpsPair p;
    unsigned gap = 0, now = 0;
    auto next = [&]() {
        now += gap;
        auto cmd = p.testStep(now,gap);
        return std::string(cmd ? cmd : "");
    };
    p.wake();
    CHECK(next() == "$PAIR021*39\r\n");
    for (unsigned i=1; i<=100; ++i) CHECK(next() == "$PAIR382,1*2E\r\n");
    receive(p,"$PAIR001,382,0*32\r\n");
    CHECK(next() == "$PAIR021*39\r\n");
    CHECK(next() == "$PAIR063,-1*0F\r\n");
    CHECK(std::string(p.releaseStep()) == "$PAIR382,0*2F\r\n");
    receive(p,"$PAIR001,382,0*32\r\n");
    CHECK(!p.releaseStep());
    p.wake();
    CHECK(next() == "$PAIR021*39\r\n");
    for (unsigned i=1; i<=75; ++i) CHECK(next() == "$PAIR382,1*2E\r\n");
    CHECK(next() == "$PAIR382,0*2F\r\n");
    CHECK(report(p,"gps pair guard").find("result:no-lock lock:75/-1 reads:0 writes:0") != std::string::npos);
}

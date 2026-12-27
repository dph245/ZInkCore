// SPDX-License-Identifier: MIT
#include "test.h"
#define CONFIG_ZEPHCORE_PAIR_GUARD 1
#include "gsv_probe.h"
#include <string>

namespace {
void feed(GsvProbe &p, const std::string &text) {
    p.feed(reinterpret_cast<const uint8_t *>(text.data()), text.size());
}
std::string query(GsvProbe &p, const char *cmd, int64_t now = 0) {
    char reply[160] = {};
    return p.command(cmd, now, reply, sizeof(reply)) ? reply : "";
}
}

TEST(gsv_stream, "UNIT-GSV-001", "Fragmented GSV, checksum, talkers and exclusion of position sentences") {
    GsvProbe p;
    feed(p, "$GNGGA,private\r\n$GP");
    feed(p, "GSV,1,1,01,12,54,327,46*4E\r");
    feed(p, "\n$GNRMC,private\n$BDGSV,1,1,00*ZZ\n$GNGSV,1,1,00\n");
    CHECK(query(p, "gps gsv ids") == "> samples:3 ids:GP,BD,GN");
    CHECK(query(p, "gps gsv 2") == "> $GPGSV,1,1,01,12,54,327,46*4E");
    CHECK(query(p, "gps gsv 3") == "> empty");
    CHECK(query(p, "gps gsv errors") == "> hdr:0 seq:0 sv:0 full:0 zero:0 bad:1 none:1 long:0");
}

TEST(gsv_ring, "UNIT-GSV-002", "Bounded samples, framing recovery and strict CLI") {
    GsvProbe p;
    feed(p, "$GPGSV," + std::string(120, '1') + "\n$GPGSV,broken$GPGGA,ignore\r\n");
    for (unsigned i = 0; i < 7; ++i) feed(p, "$GAGSV," + std::to_string(i) + "\n");
    CHECK(query(p, "gps gsv ids") == "> samples:6 ids:GA");
    CHECK(query(p, "gps gsv 0") == "> $GAGSV,6");
    CHECK(query(p, "gps gsv 5") == "> $GAGSV,1");
    CHECK(query(p, "gps gsv errors").find("long:1") != std::string::npos);
    for (auto cmd : {"gps gsv 6", "gps gsv -1", "gps gsv 00", "gps gsv ", "gps sky"})
        CHECK(query(p, cmd).empty());
}

TEST(gsv_path, "UNIT-GSV-003", "Separate publication, callback, sky ingest and broken groups") {
    GsvProbe p;
    for (char code : std::string("MWMPCAMHMWMSMFMBMZMLMW")) p.event(code, 1);
    CHECK(query(p, "gps gsv", 3000) == "> rx:0 match:10 pub:1 cb:1 sky:1 partial:2 open:1");
    CHECK(query(p, "gps gsv", 3001) == "> rx:0 match:10 pub:1 cb:1 sky:1 partial:3 open:0");
    CHECK(query(p, "gps gsv errors", 3100) == "> hdr:1 seq:1 sv:1 full:1 zero:1 bad:0 none:0 long:0");
    CHECK(query(p, "gps gsv", 9999).find("partial:3 open:0") != std::string::npos);
}

TEST(gsv_faults, "UNIT-GSV-004", "Separate raw anomalies and matcher events, bound history across cycles") {
    GsvProbe p;
    p.wake();
    feed(p,"$GPGGA,private\r\n$GPGSV,2,1,01,12,54,327,46*4D\r\n");
    CHECK(query(p,"gps gsv log 0") == "> empty");
    feed(p,"$GPGSV,1,1,01,12,54,327,46*4E\r\n");
    CHECK(query(p,"gps gsv log 0").find("Q expected:GP2/2 got:GP1/1") != std::string::npos);
    feed(p,"$GAGSV,1,1,00*ZZ\r\n");
    p.event('S',42);
    CHECK(query(p,"gps gsv log 0") == "> c:1 42 S matcher");
    CHECK(query(p,"gps gsv log 1").find("X $GAGSV,1,1,00*ZZ") != std::string::npos);
    p.wake();
    for (int i=0;i<10;++i) p.event('F',100+i);
    CHECK(query(p,"gps gsv log 7") == "> c:2 102 F matcher");
    CHECK(query(p,"gps gsv log 8").empty());
}

// SPDX-License-Identifier: MIT
#include "test.h"
#include "gps_sky.h"
#include <string>

namespace {
std::string readSky(GpsSky &sky, const char *request, int64_t now) {
    char reply[160] = {};
    if (!sky.command(request, "acquiring", now, reply, sizeof(reply))) return "";
    return reply;
}
}

TEST(sky_groups, "UNIT-SKY-001", "GSV groups replace independently and ages freeze across new bursts") {
    GpsSky sky;
    sky.begin('G', 0);
    sky.add({42, 'G', 2, 0, 0});
    sky.add({340, 'S', 120, 10, 255});
    sky.begin('E', 100);
    sky.add({90, 'E', 3, 90, 43});
    CHECK(readSky(sky, "gps sky", 200) == "> sky:1 id:1 n:3 pages:1 state:acquiring clipped:0");
    sky.begin('G', 300);
    sky.add({10, 'G', 8, 21, 28});
    CHECK(readSky(sky, "gps sky 1 0", 400) == "> id:1 p:0/1 G2,42,0,0,200 S120,340,10,255,200 E3,90,90,43,100");
    readSky(sky, "gps sky", 400);
    CHECK(readSky(sky, "gps sky 2 0", 400) == "> id:2 p:0/1 E3,90,90,43,300 G8,10,21,28,100");
    CHECK(readSky(sky, "gps sky 1 0", 400) == "Error, stale sky");
}

TEST(sky_bounds, "UNIT-SKY-002", "Bounded snapshot, exact pages, explicit truncation and expiry") {
    GpsSky sky;
    sky.begin('R', 0);
    for (unsigned i = 0; i < 65; ++i) sky.add({359, 'R', uint8_t(100+i), 90, 255});
    CHECK(readSky(sky, "gps sky", 29999) == "> sky:1 id:1 n:64 pages:16 state:acquiring clipped:1");
    auto last = readSky(sky, "gps sky 1 15", 30000);
    CHECK(last.size() < 130);
    CHECK(last.find("R163,359,90,255,29999") != std::string::npos);
    CHECK(readSky(sky, "gps sky 1 16", 30000) == "Error, invalid page");
    CHECK(readSky(sky, "gps sky 1 0", 59999) == "Error, stale sky");
    CHECK(readSky(sky, "gps sky", 60000) == "> sky:1 id:2 n:0 pages:0 state:acquiring clipped:0");
}

TEST(sky_parse, "UNIT-SKY-003", "Read-only grammar rejects malformed pages and preserves other GPS queries") {
    GpsSky sky;
    for (const char *cmd : {"gps sky -1 1", "gps sky 0", "gps sky 1 2x", "gps sky 4294967296 0",
                            "gps sky 1 4294967296", "gps sky  1", "gps sky 1 "}) {
        CHECK(readSky(sky, cmd, 0) == "Error, gps sky <id> <page>");
    }
    CHECK(readSky(sky, "gps sky 0 0", 0) == "Error, stale sky");
    CHECK(readSky(sky, "gps diag", 0).empty());
    CHECK(readSky(sky, "gps on", 0).empty());
}

TEST(sky_quality, "UNIT-SKY-004", "Quality is a raw receiver sample, no old HDOP on loss or wake") {
    GpsSky sky;
    sky.quality(1, 1, 7, 890, -3250);
    CHECK(readSky(sky, "gps quality", 11) == "> state:acquiring age:10 q:1 used:7 hdop_milli:890 alt_mm:-3250");
    sky.quality(15, 0, 7, 890, -3250);
    CHECK(readSky(sky, "gps quality", 20) == "> state:acquiring age:5 q:0");
    sky.begin('R', 20);
    sky.add({15, 'R', 1, 45, 37});
    sky.wake();
    CHECK(readSky(sky, "gps quality", 25) == "> state:acquiring q:-");
    CHECK(readSky(sky, "gps sky", 25).find("n:0 pages:0") != std::string::npos);
}

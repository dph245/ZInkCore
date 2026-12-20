/* SPDX-License-Identifier: MIT */
#include "test.h"
#include <app/Ax25Digi.h>
#include <mesh/Ax25Address.h>
#include <zephyr/sys/util.h>
#include <cstdio>
#include <cstring>

namespace {
constexpr size_t CLI_REPLY_SIZE = 256;
constexpr size_t remoteCap = 161 - 3;
Ax25TxPool ax25_tx_pool;
Ax25Links ax25_links(ax25_tx_pool, nullptr, nullptr);
Ax25Digis ax25_digi(ax25_tx_pool, nullptr, nullptr, nullptr);
bool ax25_digi_intelligent;
struct {
	void setAx25DigiRx(void (*)()) {}
} ax25_mesh;
void receive_ax25_digi() {}
void update_ax25_timer() {}
bool configure_ax25_link(const ax25_address &) { return false; }
bool ax25_link_idle() { return true; }
uint32_t k_uptime_get_32() { return 0; }
#define CONFIG_ZEPHCORE_WA8DED 1
bool ax25_uart_wa8ded;
bool ax25_uart_cli(const char *line, char *reply)
{
	if (!strcmp(line, "get ax25.uart")) {
		strcpy(reply, "kiss");
		return true;
	}
	CHECK(strncmp(line, "set ax25.uart ", 14) != 0);
	return false;
}
#include "ax25_cli.inc"

TEST(ax25_remote_control, "UNIT-AX25-CLI-001", "Remote admin can tune relay settings but cannot drive the host or send frames") {
	char reply[remoteCap];
	for (const char *line : {"set ax25.uart kiss", "start ax25", "set ax25.local off", "ax25 read",
				 "ax25 connect TEST", "ax25 disconnect", "ax25 sendhex 41", "ax25 send A B hi"}) {
		CHECK(!ax25_link_cli(line, reply, sizeof(reply), true));
	}
	for (const char *line : {"set ax25.digi.mode intelligent", "set ax25.digi.idle 30",
				 "set ax25.digi.maxframe 4", "set ax25.digi.adaptive t1", "set ax25.adaptive both"}) {
		CHECK(ax25_link_cli(line, reply, sizeof(reply), true));
		CHECK(!strcmp(reply, "OK"));
	}
	CHECK(ax25_digi_intelligent && ax25_digi.getT3Interval() == 30000 && ax25_digi.maxFrame() == 4);
	CHECK(ax25_link_cli("set ax25.digi.maxframe 8", reply, sizeof(reply), true));
	CHECK(!strncmp(reply, "Usage:", 6) && ax25_digi.maxFrame() == 4);
}

TEST(ax25_remote_stats, "UNIT-AX25-CLI-002", "Prefixed remote replies retain both segments and local stats keep their labels") {
	char reply[remoteCap];
	for (const char *line : {"get ax25.uart", "get ax25.txpool", "get ax25.link 4", "get ax25.digi.links",
				 "get ax25.digi.link 4", "get ax25.digi.mode", "get ax25.adaptive",
				 "get ax25.digi.adaptive", "get ax25.digi.idle", "get ax25.digi.maxframe"}) {
		CHECK(ax25_link_cli(line, reply, sizeof(reply), true));
		CHECK(strlen(reply) < sizeof(reply) - 1);
	}
	CHECK(ax25_link_cli("get ax25.digi.stats 4", reply, sizeof(reply), true));
	CHECK(strstr(reply, "down rtt=") && strstr(strstr(reply, "down rtt="), "rep=0"));
	CHECK(ax25_link_cli("get ax25.data 4", reply, sizeof(reply), true));
	CHECK(strstr(reply, "mf="));
	char local[CLI_REPLY_SIZE];
	CHECK(ax25_link_cli("get ax25.digi.stats", local, sizeof(local), false));
	CHECK(strstr(local, "down_repeated=0"));
}
}

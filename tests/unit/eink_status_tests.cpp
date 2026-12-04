/* SPDX-License-Identifier: MIT */

#include "test.h"

#include <app/AdvertPath.h>
#include <app/NearbyRepeaters.h>
#include <helpers/ui-button/eink_nearby.h>
#include <helpers/ui-button/eink_status.h>
#include <helpers/ui-button/page_layout.h>
#include <helpers/ui-button/ui_pages.h>
#include <helpers/ui/eink_font.h>
#include <display.h>

#include <algorithm>
#include <cstring>
#include <cstdio>

namespace {

constexpr int panel_size = 200;
int font_width = 10;
bool proportional_font = false;
constexpr int font_height = 16;

struct Text {
	int x;
	int y;
	std::string value;
};

std::vector<Text> drawn;

bool contains(const char *value)
{
	return std::any_of(drawn.begin(), drawn.end(), [value](const Text &text) {
		return text.value == value;
	});
}

} // namespace

extern "C" uint16_t mc_display_width(void)
{
	return panel_size;
}

extern "C" uint8_t mc_display_font_width(void)
{
	return font_width;
}

extern "C" int mc_display_text_width(const char *text)
{
	if (proportional_font || std::strncmp(text, "Nearby ", 7) == 0) {
		int width = 0;
		for (const char *p = text; *p;) {
			width += ui_dm_read_glyph(&p).advance;
		}
		return width;
	}
	return std::strlen(text) * font_width;
}

extern "C" size_t mc_display_text_fit(const char *text, int width)
{
	return proportional_font ? ui_eink_text_fit(text, width) :
		std::min(std::strlen(text), static_cast<size_t>(std::max(0, width) / font_width));
}

extern "C" size_t mc_display_emoji_text_fit(const char *text, int width, size_t capacity)
{
	return proportional_font ? ui_eink_emoji_text_fit(text, width, capacity) :
		std::min(mc_display_text_fit(text, width), capacity);
}

extern "C" void mc_display_text(int x, int y, const char *text, bool)
{
	int right = x + mc_display_text_width(text);

	CHECK(x >= 0 && right <= panel_size);
	CHECK(y >= 0 && y + font_height <= panel_size);
	for (const Text &previous : drawn) {
		int previous_right = previous.x + mc_display_text_width(previous.value.c_str());

		if (y < previous.y + font_height && previous.y < y + font_height) {
			CHECK(right <= previous.x || previous_right <= x);
		}
	}
	drawn.push_back({x, y, text});
}

extern "C" void mc_display_emoji_text(int x, int y, const char *text)
{
	mc_display_text(x, y, text, false);
}

extern "C" void mc_display_hline(int x, int y, int w)
{
	CHECK(x >= 0 && x + w <= panel_size);
	CHECK(y >= 0 && y < panel_size);
}

TEST(eink_gps_fix_refresh, "UNIT-EINK-GPS-001", "A confirmed GPS fix requests one refresh with the current GPS state")
{
	ui_gps_page gps{};

	CHECK(!ui_gps_page_update_activity(&gps, 2, UINT32_MAX, 0));
	gps.fix_pending = true;
	CHECK(ui_gps_page_update_activity(&gps, 1, 0, 300));
	CHECK(gps.activity == 1);
	CHECK(gps.last_fix_age_s == 0);
	CHECK(gps.next_search_s == 300);
	CHECK(!ui_gps_page_update_activity(&gps, 1, 1, 299));
	gps.fix_pending = true;
	CHECK(ui_gps_page_update_activity(&gps, 2, 0, 0));
}

TEST(eink_gps_fix_details, "UNIT-EINK-GPS-002", "GPS fix details fit the M1 and preserve coordinate signs")
{
	font_width = 8;
	ui_gps_page gps{};
	gps.fix_satellites = 9;
	gps.latitude_udeg = -12500;
	gps.longitude_udeg = -179987654;
	gps.altitude_mm = -12500;

	drawn.clear();
	ui_gps_page_draw_fix(&gps, 98, 18);

	CHECK(drawn.size() == 4);
	CHECK(contains("Fix sats: 9"));
	CHECK(contains("Lat: -0.012500"));
	CHECK(contains("Lon: -179.987654"));
	CHECK(contains("Alt: -12 m"));
	for (const Text &text : drawn) {
		CHECK(text.x == (panel_size - mc_display_text_width(text.value.c_str())) / 2);
	}
}

TEST(eink_status_values, "UNIT-EINK-STATUS-001", "200x200 status home fits status values and build information")
{
	font_width = 8;
	ui_state state{};
	state.battery_pct = 100;
	state.msg_count = UINT16_MAX;
	state.lora_rx_duty_cycle = true;

	drawn.clear();
	ui_eink_status_draw(&state);
	CHECK(contains("ZInkCore Status"));
	CHECK(contains("--"));
	CHECK(contains("Unavailable"));
	CHECK(contains("65535"));
	CHECK(contains("v9.8.7-zinkcore+lbtlog"));
	CHECK(contains("Built 2026 Jan 02"));
	CHECK(contains("Press O to refresh"));
	CHECK(contains("Press V for next page"));

	state.battery_mv = 4100;
	state.lora_radio_ready = true;

	drawn.clear();
	ui_eink_status_draw(&state);
	CHECK(contains("100%"));
	CHECK(contains("RX duty"));

	state.battery_pct = 0;
	state.lora_rx_duty_cycle = false;
	state.msg_count = 0;

	drawn.clear();
	ui_eink_status_draw(&state);
	CHECK(contains("0%"));
	CHECK(contains("Ready"));
	CHECK(contains("0"));
	font_width = 10;
}

TEST(eink_status_stable, "UNIT-EINK-STATUS-002", "Clock and transient radio activity leave the e-paper status frame unchanged")
{
	font_width = 8;
	ui_state state{};
	state.lora_radio_ready = true;
	drawn.clear();
	ui_eink_status_draw(&state);
	const auto previous = drawn;

	state.lora_in_rx = true;
	state.lora_tx_active = true;
	state.lora_noise_floor = -100;
	state.rtc_epoch = 1790000000;
	drawn.clear();
	ui_eink_status_draw(&state);

	CHECK(drawn.size() == previous.size());
	CHECK(std::equal(drawn.begin(), drawn.end(), previous.begin(), [](const Text &a, const Text &b) {
		return a.x == b.x && a.y == b.y && a.value == b.value;
	}));
	font_width = 10;
}

TEST(eink_nearby_empty, "UNIT-EINK-NEARBY-001", "Empty Nearby viewport shows a count and an explanation")
{
	ui_nearby_view view{};
	view.page = 42;
	ui_eink_nearby_build(&view, nullptr, 0, true);
	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(contains("Nearby (0) TIME"));
	CHECK(contains("No direct"));
	CHECK(contains("repeaters heard"));
	CHECK(!contains(">"));
	CHECK(view.page == 0);
	CHECK(drawn[0].x == 10 && drawn[1].x == 10 && drawn[2].x == 10);
	CHECK(drawn[2].y == 57 && drawn[3].y == 77);
}

TEST(eink_nearby_single, "UNIT-EINK-NEARBY-002", "Single repeater shows its name and active sort value without paging")
{
	ui_nearby_reception receptions[] = {{"Hilltop", -130, -4, "", 2000, -1}};
	ui_nearby_view view{};
	ui_eink_nearby_build(&view, receptions, 1, true);
	drawn.clear();
	ui_eink_nearby_draw(&view, 6700);
	CHECK(contains("Nearby (1) TIME"));
	CHECK(contains("Hilltop"));
	CHECK(drawn[2].x == 10 && drawn[2].y == 24 && drawn[3].y == 24);
	CHECK(!contains(">"));
	CHECK(contains("Press O to sort"));
	CHECK(!contains("O: sort, hold: next"));
	CHECK(view.page == 0);
	CHECK(contains("4s"));
	CHECK(!contains("-130"));
	CHECK(!contains("-4"));
}

TEST(eink_page_centering, "UNIT-EINK-LAYOUT-001", "Sparse e-paper rows center between the header and footer")
{
	CHECK(ui_centered_rows_y(28, 200, 1, 18, 17) == 105);
	CHECK(ui_centered_rows_y(28, 200, 2, 18, 17) == 96);
	CHECK(ui_centered_rows_y(28, 200, 4, 18, 17) == 78);
	CHECK(ui_centered_rows_y(24, 184, 9, 18, 17) == 24);
}

TEST(eink_nearby_scroll, "UNIT-EINK-NEARBY-003", "Nearby advances by one page per hold, wraps and handles removals")
{
	CHECK(!ui_eink_nearby_advance_on_release(2000, 2999));
	CHECK(ui_eink_nearby_advance_on_release(2000, 3000));
	CHECK(!ui_eink_nearby_advance_on_release(UINT32_MAX - 499, 499));
	CHECK(ui_eink_nearby_advance_on_release(UINT32_MAX - 499, 500));

	ui_nearby_reception receptions[] = {{"A", -100, 0, "", 0, -1}, {"B", -100, 0, "", 0, -1},
		{"C", -100, 0, "", 0, -1}, {"D", -100, 0, "", 0, -1}, {"E", -100, 0, "", 0, -1},
		{"F", -100, 0, "", 0, -1}, {"G", -100, 0, "", 0, -1}, {"H", -100, 0, "", 0, -1},
		{"I", -100, 0, "", 0, -1}, {"J", -100, 0, "", 0, -1}, {"K", -100, 0, "", 0, -1}};
	ui_nearby_view view{};
	ui_eink_nearby_build(&view, receptions, 11, false);

	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(contains("Nearby 11 TIME 1/2"));
	CHECK(contains("A"));
	CHECK(contains("I"));
	CHECK(!contains("J"));
	CHECK(!contains(">"));
	CHECK(contains("O: sort, hold: next"));

	ui_eink_nearby_build(&view, receptions, 11, true);
	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(contains("Nearby 11 TIME 2/2"));
	CHECK(!contains("I"));
	CHECK(contains("J"));
	CHECK(contains("K"));
	CHECK(!contains(">"));
	CHECK(view.page == 1);

	ui_eink_nearby_build(&view, receptions, 11, true);
	CHECK(view.page == 0);
	ui_eink_nearby_build(&view, receptions, 11, true);
	ui_eink_nearby_build(&view, receptions, 10, false);
	CHECK(view.page == 1);
	CHECK(std::strcmp(view.rows[0].name, "J") == 0);
	ui_eink_nearby_build(&view, receptions, 9, false);
	CHECK(view.page == 0);
	CHECK(std::strcmp(view.rows[0].name, "A") == 0);
	ui_eink_nearby_build(&view, receptions, 11, true);
	CHECK(view.page == 1);
}

TEST(eink_nearby_stable, "UNIT-EINK-NEARBY-004", "Long names fit and changes outside the viewport do not request a redraw")
{
	ui_nearby_reception receptions[] = {{"Very long repeater name ABCDEFG", INT16_MIN, INT8_MIN, "", 0, -1},
		{"B", -100, 0, "", 0, -1}, {"C", -100, 0, "", 0, -1}, {"D", -100, 0, "", 0, -1},
		{"E", -100, 0, "", 0, -1}, {"F", -100, 0, "", 0, -1}, {"G", -100, 0, "", 0, -1},
		{"H", -100, 0, "", 0, -1}, {"I", -100, 0, "", 0, -1}, {"J", -100, 0, "", 0, -1}};
	ui_nearby_view current{}, next{};
	ui_eink_nearby_build(&next, receptions, 10, false);
	CHECK(ui_eink_nearby_set_view(&current, &next));

	drawn.clear();
	ui_eink_nearby_draw(&current, 0);
	CHECK(contains("Very long repea~"));
	CHECK(contains("0s"));
	const auto previous = drawn;

	receptions[0].name = "Very long repeater other suffix";
	receptions[9] = {"Outside viewport", -30, 16, "", 0};
	ui_eink_nearby_build(&next, receptions, 10, false);
	CHECK(!ui_eink_nearby_set_view(&current, &next));
	drawn.clear();
	ui_eink_nearby_draw(&next, 0);
	CHECK(drawn.size() == previous.size());
	CHECK(std::equal(drawn.begin(), drawn.end(), previous.begin(), [](const Text &a, const Text &b) {
		return a.x == b.x && a.y == b.y && a.value == b.value;
	}));

	receptions[0].rssi = -110;
	ui_eink_nearby_build(&next, receptions, 10, false);
	CHECK(!ui_eink_nearby_set_view(&current, &next));
	receptions[0].heard_ms = 1000;
	ui_eink_nearby_build(&next, receptions, 10, false);
	CHECK(ui_eink_nearby_set_view(&current, &next));

	ui_eink_nearby_build(&next, receptions, 10, true);
	CHECK(ui_eink_nearby_set_view(&current, &next));
}

TEST(eink_nearby_sort, "UNIT-EINK-NEARBY-006", "Nearby sorts latest samples by reception order, SNR or RSSI")
{
	const ui_nearby_reception latest[] = {{"Newest", -105, 2, "", 0, -1},
		{"Strong", -68, -4, "", 0, -1}, {"Clean", -90, 2, "", 0, -1}};
	const char *expected[][3] = {
		{"Newest", "Strong", "Clean"},
		{"Newest", "Clean", "Strong"},
		{"Strong", "Clean", "Newest"},
	};
	ui_nearby_reception receptions[3];
	ui_nearby_view view{};

	for (auto sort : {UI_NEARBY_RECENT, UI_NEARBY_SNR, UI_NEARBY_RSSI}) {
		std::copy(std::begin(latest), std::end(latest), receptions);
		view.sort = sort;
		ui_eink_nearby_build(&view, receptions, 3, false);
		for (unsigned int i = 0; i < 3; ++i) {
			CHECK(std::strcmp(view.rows[i].name, expected[sort][i]) == 0);
		}
	}
	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(contains("Nearby (3) RSSI (dB)"));
}

TEST(eink_nearby_value_column, "UNIT-EINK-NEARBY-011", "Nearby uses one value column and maximizes name width for each sort")
{
	ui_nearby_reception reception{"LongRepeater12345", INT16_MIN, INT8_MIN, "", 500, -1};
	const char *names[] = {"LongRepeater123~", "LongRepeater12~", "LongRepeater~"};
	const char *values[] = {"29s", "-128", "-32768"};
	ui_nearby_view view{};
	for (auto sort : {UI_NEARBY_RECENT, UI_NEARBY_SNR, UI_NEARBY_RSSI}) {
		view.sort = sort;
		ui_eink_nearby_build(&view, &reception, 1, false);
		drawn.clear();
		ui_eink_nearby_draw(&view, 29999);
		CHECK(contains(names[sort]));
		CHECK(contains(values[sort]));
		for (auto other : {UI_NEARBY_RECENT, UI_NEARBY_SNR, UI_NEARBY_RSSI}) {
			if (other != sort) {
				CHECK(!contains(values[other]));
			}
		}
	}
	reception.qualifier = " (9B?)";
	ui_eink_nearby_build(&view, &reception, 1, false);
	drawn.clear();
	ui_eink_nearby_draw(&view, 29999);
	CHECK(contains("LongRe~ (9B?)"));
}

TEST(eink_nearby_compact_font, "UNIT-EINK-NEARBY-012", "Nearby fits more of each name at 8 pixels per character")
{
	ui_nearby_reception reception{"LangerRepeatername123456789", INT16_MIN, INT8_MIN, "", 500, -1};
	const char *names[] = {"LangerRepeatername1~", "LangerRepeatername~", "LangerRepeaterna~"};
	const char *values[] = {"29s", "-128", "-32768"};
	ui_nearby_view view{};
	font_width = 8;
	for (auto sort : {UI_NEARBY_RECENT, UI_NEARBY_SNR, UI_NEARBY_RSSI}) {
		view.sort = sort;
		ui_eink_nearby_build(&view, &reception, 1, false);
		drawn.clear();
		ui_eink_nearby_draw(&view, 29999);
		CHECK(contains(names[sort]));
		CHECK(contains(values[sort]));
		CHECK(drawn.back().x + static_cast<int>(std::strlen(values[sort])) * font_width == panel_size);
	}

	reception.qualifier = " (9B?)";
	ui_eink_nearby_build(&view, &reception, 1, false);
	drawn.clear();
	ui_eink_nearby_draw(&view, 29999);
	CHECK(contains("LangerRepe~ (9B?)"));
	font_width = 10;
}

TEST(eink_nearby_history, "UNIT-EINK-NEARBY-007", "Nearby retains one latest measurement per full key and evicts the oldest")
{
	NearbyRepeaters history;
	ContactInfo repeater{};
	auto &key = repeater.id.pub_key;
	strcpy(repeater.name, "Repeater");
	for (unsigned int i = 0; i < NearbyRepeaters::capacity; ++i) {
		key[PUB_KEY_SIZE - 1] = i;
		history.heardAdvert(repeater, -120, -4, 0);
	}
	CHECK(history.count() == NearbyRepeaters::capacity);
	CHECK(history.entries()[0].pubkey[PUB_KEY_SIZE - 1] == NearbyRepeaters::capacity - 1);

	const char renamed[32] = "New name";
	key[PUB_KEY_SIZE - 1] = 0;
	strcpy(repeater.name, renamed);
	history.heardAdvert(repeater, -85, 0, 0);
	CHECK(history.count() == NearbyRepeaters::capacity);
	CHECK(history.entries()[0].pubkey[PUB_KEY_SIZE - 1] == 0);
	CHECK(std::strcmp(history.entries()[0].name, renamed) == 0);
	CHECK(history.entries()[0].rssi == -85);
	CHECK(history.entries()[0].snr == 0);

	key[PUB_KEY_SIZE - 1] = NearbyRepeaters::capacity;
	strcpy(repeater.name, "Repeater");
	history.heardAdvert(repeater, -95, 8, 0);
	CHECK(history.count() == NearbyRepeaters::capacity);
	CHECK(history.entries()[0].pubkey[PUB_KEY_SIZE - 1] == NearbyRepeaters::capacity);
	CHECK(history.entries()[1].pubkey[PUB_KEY_SIZE - 1] == 0);
	CHECK(history.entries()[NearbyRepeaters::capacity - 1].pubkey[PUB_KEY_SIZE - 1] == 2);
}

TEST(eink_nearby_last_hop, "UNIT-EINK-NEARBY-008", "Nearby takes the last one- to three-byte flood hop")
{
	mesh::Packet packet{};
	packet.header = ROUTE_TYPE_FLOOD;
	for (uint8_t size : {1, 2, 3}) {
		packet.setPathHashSizeAndCount(size, 2);
		packet.path[size] = 0x9B;
		const uint8_t *last = NearbyHop::lastFloodHop(packet);
		CHECK(last == packet.path + size);
		CHECK(*last == 0x9B);
	}
	packet.header = ROUTE_TYPE_TRANSPORT_FLOOD;
	CHECK(NearbyHop::lastFloodHop(packet) == packet.path + 3);
	packet.header = ROUTE_TYPE_DIRECT;
	CHECK(NearbyHop::lastFloodHop(packet) == nullptr);
	packet.header = ROUTE_TYPE_FLOOD | (PAYLOAD_TYPE_TRACE << PH_TYPE_SHIFT);
	CHECK(NearbyHop::lastFloodHop(packet) == nullptr);
	packet.header = ROUTE_TYPE_FLOOD;
	packet.path_len = 0x80;
	CHECK(NearbyHop::lastFloodHop(packet) == nullptr);
	packet.path_len = 0xC1;
	CHECK(NearbyHop::lastFloodHop(packet) == nullptr);
}

TEST(eink_nearby_attribution, "UNIT-EINK-NEARBY-009", "Nearby formats and groups known, unknown and ambiguous hop prefixes")
{
	ContactInfo repeater{};
	repeater.type = ADV_TYPE_REPEATER;
	repeater.id.pub_key[0] = 0x9B;
	repeater.id.pub_key[1] = 0x22;
	strcpy(repeater.name, "Beta");
	ContactInfo client = repeater;
	client.type = ADV_TYPE_CHAT;
	client.id.pub_key[2] = 0xFF;
	NearbyRepeaters history;
	for (uint8_t size : {2, 3}) {
		NearbyHop known{repeater.id.pub_key, size};
		known.consider(repeater);
		history.heardHop(known, -80, -3, 0);
		CHECK(std::strcmp(history.entries()[0].name, "Beta") == 0);
		CHECK(history.entries()[0].key_size == PUB_KEY_SIZE);
	}
	CHECK(history.count() == 1);
	history.heardAdvert(repeater, -90, -5, 0);
	CHECK(history.count() == 1);

	NearbyHop short_hop{repeater.id.pub_key, 1};
	short_hop.consider(repeater);
	history.heardHop(short_hop, -70, 1, 0);
	CHECK(history.count() == 2);
	const auto &entry = history.entries()[0];
	CHECK(entry.key_size == 1);
	CHECK(std::strcmp(entry.name, "Beta") == 0);
	CHECK(std::strcmp(entry.qualifier, " (9B?)") == 0);
	ui_nearby_reception receptions[] = {{entry.name, entry.rssi, entry.snr, entry.qualifier, entry.heard_ms, -1}};
	ui_nearby_view view{};
	ui_eink_nearby_build(&view, receptions, 1, false);
	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(contains("Beta (9B?)"));
	CHECK(contains("0s"));

	short_hop.consider(client);
	history.heardHop(short_hop, -75, -2, 0);
	CHECK(history.count() == 2);
	CHECK(std::strcmp(entry.name, "9B") == 0);
	CHECK(std::strcmp(entry.qualifier, " (2?)") == 0);
	NearbyHop non_repeater{client.id.pub_key, 3};
	non_repeater.consider(client);
	history.heardHop(non_repeater, -100, -6, 0);
	CHECK(std::strcmp(entry.name, "9B22FF") == 0);
	CHECK(!entry.qualifier[0]);
	const uint8_t unknown[] = {0xDD, 0x22, 0xAB};
	for (uint8_t size : {1, 2, 3}) {
		history.heardHop(NearbyHop{unknown, size}, -110, -8, 0);
		CHECK(entry.key_size == size);
		CHECK(std::strcmp(entry.name, size == 1 ? "DD" : size == 2 ? "DD22" : "DD22AB") == 0);
		CHECK(std::strcmp(entry.qualifier, size == 1 ? "?" : "") == 0);
	}
}

TEST(eink_nearby_distance_sources, "UNIT-EINK-NEARBY-013", "Nearby distances use valid positions and certain repeater matches")
{
	ContactInfo repeater{};
	repeater.type = ADV_TYPE_REPEATER;
	repeater.id.pub_key[0] = 0x9B;
	repeater.gps_lon = 1000000;
	NearbyRepeaters history;
	const auto &entry = history.entries()[0];

	history.heardAdvert(repeater, -85, 0, 0);
	CHECK(entry.distanceMetres(0, 2) == 111195);
	CHECK(entry.distanceMetres(0, 1) == 0);
	CHECK(entry.distanceMetres(0, 0) == -1);
	CHECK(entry.distanceMetres(91, 1) == -1);
	CHECK(entry.distanceMetres(NAN, 1) == -1);
	CHECK(entry.distanceMetres(0, -179) >= 20015000);

	for (uint8_t size : {2, 3}) {
		NearbyHop known{repeater.id.pub_key, size};
		known.consider(repeater);
		history.heardHop(known, -80, 0, 0);
		CHECK(entry.distanceMetres(0, 2) == 111195);

		ContactInfo collision = repeater;
		collision.id.pub_key[3] = 1;
		collision.type = ADV_TYPE_CHAT;
		known.consider(collision);
		history.heardHop(known, -80, 0, 0);
		CHECK(entry.distanceMetres(0, 2) == -1);
	}

	NearbyHop short_hop{repeater.id.pub_key, 1};
	short_hop.consider(repeater);
	history.heardHop(short_hop, -80, 0, 0);
	CHECK(entry.distanceMetres(0, 2) == -1);
	repeater.gps_lon = 181000000;
	history.heardAdvert(repeater, -80, 0, 0);
	CHECK(entry.distanceMetres(0, 2) == -1);
	repeater.gps_lon = 0;
	history.heardAdvert(repeater, -80, 0, 0);
	CHECK(entry.distanceMetres(0, 2) == -1);
}

TEST(eink_nearby_distance_view, "UNIT-EINK-NEARBY-014", "Nearby sorts known distances first and fits the kilometre values")
{
	ui_nearby_reception receptions[] = {
		{"Unknown", -80, 0, "?", 0, -1},
		{"Very long repeater at the antipode", -80, 0, "", 0, 20015087},
		{"Near", -80, 0, "", 0, 12450},
		{"Same", -80, 0, "", 0, 12450},
		{"Here", -80, 0, "", 0, 0},
		{"Unknown2", -80, 0, "", 0, -1},
	};
	ui_nearby_view view{};
	view.sort = UI_NEARBY_DISTANCE;
	for (int width : {8, 10}) {
		font_width = width;
		ui_eink_nearby_build(&view, receptions, 6, false);
		CHECK(std::strcmp(view.rows[0].name, "Here") == 0);
		CHECK(std::strcmp(view.rows[1].name, "Near") == 0);
		CHECK(std::strcmp(view.rows[2].name, "Same") == 0);
		CHECK(std::strcmp(view.rows[4].name, "Unknown?") == 0);
		CHECK(std::strcmp(view.rows[5].name, "Unknown2") == 0);
		drawn.clear();
		ui_eink_nearby_draw(&view, 0);
		CHECK(contains("Nearby (6) KM"));
		CHECK(contains("0.0"));
		CHECK(contains("12.5"));
		CHECK(contains("20015.1"));
		CHECK(contains("-"));
	}
}

TEST(eink_nearby_expiry, "UNIT-EINK-NEARBY-010", "Nearby expires each entry 30 seconds after its latest reception")
{
	NearbyRepeaters history;
	const uint8_t a[] = {0xAB};
	const uint8_t b[] = {0xCD};
	const uint8_t c[] = {0xEF};
	constexpr int64_t start = (1LL << 32) - 1000;

	CHECK(history.nextExpiry() == 0);
	history.heardHop(NearbyHop{a, 1}, -80, 1, start);
	history.heardHop(NearbyHop{b, 1}, -70, 0, start + 500);
	history.heardHop(NearbyHop{c, 1}, -120, -5, start + 500);
	CHECK(history.nextExpiry() == start + 30000);
	history.heardHop(NearbyHop{a, 1}, -60, 3, start + 1000);
	CHECK(history.count() == 3);
	CHECK(history.nextExpiry() == start + 30500);
	CHECK(!history.expire(start + 30499));
	CHECK(history.count() == 3);
	CHECK(history.expire(start + 30500));
	CHECK(history.count() == 1);
	CHECK(history.entries()[0].pubkey[0] == a[0]);
	CHECK(history.entries()[0].rssi == -60);
	CHECK(history.nextExpiry() == start + 31000);
	CHECK(history.expire(start + (1LL << 32) + 31000));
	CHECK(history.count() == 0);
	CHECK(history.nextExpiry() == 0);
	CHECK(!history.expire(start + (1LL << 32) + 31000));
}

TEST(eink_nearby_evidence, "UNIT-EINK-NEARBY-005", "Only eligible zero-hop repeater adverts count regardless of raw SNR")
{
	mesh::Packet packet{};
	packet.header = ROUTE_TYPE_DIRECT;
	packet.path_len = 0;

	// No SNR availability field exists. Zero and raw extremes are never used as evidence.
	for (int8_t sample : {int8_t{0}, int8_t{INT8_MIN}, int8_t{INT8_MAX}}) {
		packet._snr = sample;
		CHECK(isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));
	}
	CHECK(!isDirectRepeaterAdvert(packet, ADV_TYPE_CHAT, false));
	CHECK(!isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, true));

	packet.header = ROUTE_TYPE_FLOOD;
	packet.path_len = 0x80;
	CHECK(isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));
	packet.path_len = 0x81;
	CHECK(!isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));
	packet.path_len = 0xC0;
	CHECK(!isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));

	packet.header = ROUTE_TYPE_TRANSPORT_DIRECT;
	packet.path_len = 0;
	CHECK(!isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));
	packet.header = ROUTE_TYPE_TRANSPORT_FLOOD;
	packet.transport_codes[0] = packet.transport_codes[1] = 0;
	CHECK(!isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));
	packet.transport_codes[0] = 0x1234;
	CHECK(isDirectRepeaterAdvert(packet, ADV_TYPE_REPEATER, false));
}

TEST(eink_nearby_proportional_font, "UNIT-EINK-NEARBY-019", "Nearby clips proportional names and keeps the hop qualifier")
{
	proportional_font = true;
	ui_nearby_reception receptions[] = {
		{"WWWWWWWWWWWWWWWWWWWW", INT16_MIN, 0, " (9B?)", 0, -1},
		{"iiiiiiiiiiiiiiiiiiii", -5, 0, " (9B?)", 0, -1},
	};
	ui_nearby_view view{};
	view.sort = UI_NEARBY_RSSI;
	ui_eink_nearby_build(&view, receptions, 2, false);
	CHECK(std::strcmp(view.rows[0].name, "iiiiiiiiiiiiiiiiiiii (9B?)") != 0);
	CHECK(std::strstr(view.rows[0].name, " (9B?)") != nullptr);
	CHECK(std::strstr(view.rows[1].name, "~ (9B?)") != nullptr);
	CHECK(std::strlen(view.rows[0].name) > std::strlen(view.rows[1].name));
	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(drawn.back().x + mc_display_text_width("-32768") == panel_size);
	proportional_font = false;
}

TEST(eink_nearby_name_emoji, "UNIT-EINK-NEARBY-020", "Nearby renders whole emoji glyphs and retains the hop qualifier")
{
	proportional_font = true;
	ui_nearby_reception receptions[] = {
		{"  Berg☕🇩🇪ü", -96, 7, " (9B?)", 0, -1},
		{"iiiiiiiiiiiiiiii☕X", -98, 3, " (9B?)", 0, -1},
	};
	ui_nearby_view view{};
	view.sort = UI_NEARBY_SNR;
	ui_eink_nearby_build(&view, receptions, 2, false);

	const char *emoji = view.rows[0].name + 4;
	CHECK(std::strncmp(view.rows[0].name, "Berg", 4) == 0);
	CHECK((uint8_t)*emoji == DM_EMOJI_ESCAPE);
	const char *end = emoji;
	CHECK(ui_dm_read_glyph(&end).height == DM_EMOJI_HEIGHT);
	CHECK(std::strcmp(end, "\xfc (9B?)") == 0);
	CHECK(ui_eink_emoji_text_fit(emoji, 18, 2) == 0);
	CHECK(ui_eink_emoji_text_fit(emoji, 17, 3) == 0);
	CHECK(ui_eink_emoji_text_fit(emoji, 18, 3) == 3);
	CHECK(std::strchr(view.rows[1].name, DM_EMOJI_ESCAPE) == nullptr);
	CHECK(std::strstr(view.rows[1].name, "~ (9B?)") != nullptr);

	drawn.clear();
	ui_eink_nearby_draw(&view, 0);
	CHECK(contains("Nearby (2) SNR (dB)"));
	CHECK(drawn[2].x == 10 && drawn[2].y == 24 && drawn[2].value == view.rows[0].name);
	CHECK(drawn[4].y == 42 && drawn[4].value == view.rows[1].name);
	proportional_font = false;
}

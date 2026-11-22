/* SPDX-License-Identifier: MIT */

#include "test.h"

#include <app/AdvertPath.h>
#include <helpers/ui-button/eink_nearby.h>
#include <helpers/ui-button/eink_status.h>
#include <helpers/ui-button/ui_pages.h>
#include <display.h>

#include <algorithm>
#include <cstring>
#include <cstdio>

namespace {

constexpr int panel_size = 200;
constexpr int font_width = 10;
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

extern "C" void mc_display_text(int x, int y, const char *text, bool)
{
	int right = x + static_cast<int>(std::strlen(text)) * font_width;

	CHECK(x >= 0 && right <= panel_size);
	CHECK(y >= 0 && y + font_height <= panel_size);
	for (const Text &previous : drawn) {
		int previous_right = previous.x + static_cast<int>(previous.value.size()) * font_width;

		if (y < previous.y + font_height && previous.y < y + font_height) {
			CHECK(right <= previous.x || previous_right <= x);
		}
	}
	drawn.push_back({x, y, text});
}

extern "C" void mc_display_hline(int x, int y, int w)
{
	CHECK(x >= 0 && x + w <= panel_size);
	CHECK(y >= 0 && y < panel_size);
}

TEST(eink_status_values, "UNIT-EINK-STATUS-001", "200x200 status home fits and shows queue, battery and radio state")
{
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
}

TEST(eink_status_stable, "UNIT-EINK-STATUS-002", "Clock and transient radio activity leave the e-paper status frame unchanged")
{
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
}

extern "C" void utf8_to_latin1(char *dst, const char *src, size_t size)
{
	// Display-font boundary for these ASCII fixtures.
	std::snprintf(dst, size, "%s", src);
}

TEST(eink_nearby_empty, "UNIT-EINK-NEARBY-001", "Empty Nearby viewport shows a count and an explanation")
{
	ui_nearby_view view{};
	view.selected = 42;
	ui_eink_nearby_build(&view, nullptr, 0, true);
	drawn.clear();
	ui_eink_nearby_draw(&view);
	CHECK(contains("Nearby (0)"));
	CHECK(contains("No direct"));
	CHECK(contains("repeaters heard"));
	CHECK(!contains(">"));
	CHECK(view.selected == 0);
}

TEST(eink_nearby_single, "UNIT-EINK-NEARBY-002", "Single repeater with no position or SNR shows its name and selection")
{
	const char *names[] = {"Hilltop"};
	ui_nearby_view view{};
	ui_eink_nearby_build(&view, names, 1, true);
	drawn.clear();
	ui_eink_nearby_draw(&view);
	CHECK(drawn.size() == 3);
	CHECK(contains("Nearby (1)"));
	CHECK(contains("Hilltop"));
	CHECK(contains(">"));
}

TEST(eink_nearby_scroll, "UNIT-EINK-NEARBY-003", "Nearby scrolls through all entries, wraps and handles removals")
{
	CHECK(!ui_eink_nearby_advance_on_release(2000, 2999));
	CHECK(ui_eink_nearby_advance_on_release(2000, 3000));
	CHECK(!ui_eink_nearby_advance_on_release(UINT32_MAX - 499, 499));
	CHECK(ui_eink_nearby_advance_on_release(UINT32_MAX - 499, 500));

	const char *names[] = {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K"};
	ui_nearby_view view{};
	ui_eink_nearby_build(&view, names, 11, false);

	drawn.clear();
	ui_eink_nearby_draw(&view);
	CHECK(contains("Nearby (11)"));
	CHECK(contains("I"));
	CHECK(!contains("J"));
	CHECK(contains("Hold: next"));

	for (int i = 0; i < UI_NEARBY_ROWS; i++) {
		ui_eink_nearby_build(&view, names, 11, true);
	}
	drawn.clear();
	ui_eink_nearby_draw(&view);
	CHECK(!contains("I"));
	CHECK(contains("J"));
	CHECK(contains("K"));
	CHECK(contains(">"));
	CHECK(view.selected == 9);

	ui_eink_nearby_build(&view, names, 11, true);
	CHECK(view.selected == 10);
	ui_eink_nearby_build(&view, names, 11, true);
	CHECK(view.selected == 0);
	view.selected = 10;
	ui_eink_nearby_build(&view, names, 2, false);
	CHECK(view.selected == 0);
}

TEST(eink_nearby_stable, "UNIT-EINK-NEARBY-004", "Long names fit and changes outside the viewport do not request a redraw")
{
	const char *names[] = {"Very long repeater name ABCDEFG", "B", "C", "D", "E", "F",
			      "G", "H", "I", "J"};
	ui_nearby_view current{}, next{};
	ui_eink_nearby_build(&next, names, 10, false);
	CHECK(ui_eink_nearby_set_view(&current, &next));

	drawn.clear();
	ui_eink_nearby_draw(&current);
	CHECK(contains("Very long rep..."));
	const auto previous = drawn;

	names[0] = "Very long repeater other suffix";
	names[9] = "Outside viewport";
	ui_eink_nearby_build(&next, names, 10, false);
	CHECK(!ui_eink_nearby_set_view(&current, &next));
	drawn.clear();
	ui_eink_nearby_draw(&next);
	CHECK(drawn.size() == previous.size());
	CHECK(std::equal(drawn.begin(), drawn.end(), previous.begin(), [](const Text &a, const Text &b) {
		return a.x == b.x && a.y == b.y && a.value == b.value;
	}));

	ui_eink_nearby_build(&next, names, 10, true);
	CHECK(ui_eink_nearby_set_view(&current, &next));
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

/* SPDX-License-Identifier: MIT */

#include "test.h"

#include <helpers/ui-button/eink_status.h>
#include <helpers/ui-button/ui_pages.h>
#include <display.h>

#include <algorithm>
#include <cstring>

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

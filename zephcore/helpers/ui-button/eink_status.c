/* SPDX-License-Identifier: MIT */

#include "eink_status.h"
#include "ui_pages.h"
#include "display.h"

#include <stdio.h>
#include <string.h>

static void draw_row(int y, const char *label, const char *value)
{
	const int margin = 10;
	int right = mc_display_width() - margin;

	mc_display_text(margin, y, label, false);
	mc_display_text(right - mc_display_font_width() * (int)strlen(value), y, value, false);
}

void ui_eink_status_draw(const struct ui_state *state)
{
	char battery[sizeof("255%")];
	char queued[sizeof("65535")];
	const char *radio = "Unavailable";

	if (state->lora_radio_ready) {
		radio = state->lora_rx_duty_cycle ? "RX duty" : "Ready";
	}

	if (state->battery_mv) {
		snprintf(battery, sizeof(battery), "%u%%", (unsigned)state->battery_pct);
	} else {
		strcpy(battery, "--");
	}
	snprintf(queued, sizeof(queued), "%u", (unsigned)state->msg_count);

	mc_display_text(10, 12, "ZInkCore Status", false);
	mc_display_hline(10, 36, mc_display_width() - 20);

	draw_row(48, "Battery", battery);
	draw_row(74, "Radio", radio);
	draw_row(100, "Queued msgs", queued);

	mc_display_hline(10, 126, mc_display_width() - 20);
	mc_display_text(10, 130, "v" FIRMWARE_VERSION, false);
	mc_display_text(10, 146, "Built " FIRMWARE_BUILD_DATE, false);
	mc_display_text(10, 165, "Press O to refresh", false);
	mc_display_text(10, 182, "Press V for next page", false);
}

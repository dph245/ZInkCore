/* SPDX-License-Identifier: MIT */
#include "gps_page.h"
#include "display.h"

#include <stdio.h>

static void draw_coordinate(const char *label, int32_t microdegrees, int y)
{
	uint32_t magnitude = microdegrees < 0 ? -(int64_t)microdegrees : microdegrees;
	char line[24];

	snprintf(line, sizeof(line), "%s %s%lu.%06lu", label, microdegrees < 0 ? "-" : "",
		 (unsigned long)(magnitude / 1000000), (unsigned long)(magnitude % 1000000));
	mc_display_text(0, y, line, false);
}

void ui_gps_page_draw_fix(const struct ui_gps_page *gps, int y, int line_height)
{
	char line[24];

	snprintf(line, sizeof(line), "Fix sats: %u", (unsigned)gps->fix_satellites);
	mc_display_text(0, y, line, false);
	draw_coordinate("Lat:", gps->latitude_udeg, y + line_height);
	draw_coordinate("Lon:", gps->longitude_udeg, y + 2 * line_height);
	snprintf(line, sizeof(line), "Alt: %ld m", (long)(gps->altitude_mm / 1000));
	mc_display_text(0, y + 3 * line_height, line, false);
}

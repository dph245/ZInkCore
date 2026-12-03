/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>

struct ui_gps_page {
	int32_t latitude_udeg;
	int32_t longitude_udeg;
	int32_t altitude_mm;
	uint32_t last_fix_age_s;
	uint32_t next_search_s;
	uint8_t satellites;
	uint8_t fix_satellites;
	uint8_t activity;
	bool available;
	bool enabled;
	bool fix_pending;
};

static inline bool ui_gps_page_update_activity(struct ui_gps_page *gps, uint8_t activity,
						uint32_t last_fix_age_s, uint32_t next_search_s)
{
	gps->activity = activity;
	gps->last_fix_age_s = last_fix_age_s;
	gps->next_search_s = next_search_s;
	bool refresh = gps->fix_pending;
	gps->fix_pending = false;
	return refresh;
}

#ifdef __cplusplus
extern "C" {
#endif

void ui_gps_page_snapshot(struct ui_gps_page *gps);
void ui_gps_page_draw_fix(const struct ui_gps_page *gps, int y, int line_height);

#ifdef __cplusplus
}
#endif

/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_NEARBY_ROWS 9

enum ui_nearby_sort {
	UI_NEARBY_RECENT,
	UI_NEARBY_SNR,
	UI_NEARBY_RSSI,
	UI_NEARBY_DISTANCE,
};

struct ui_nearby_reception {
	const char *name;
	int16_t rssi;
	int8_t snr;
	const char *qualifier;
	int64_t heard_ms;
	int32_t distance_m; /* -1 when unavailable. */
};

struct ui_nearby_row {
	int64_t value; /* Reception uptime, signal reading or distance in tenths of a km. */
	char name[24];
};

struct ui_nearby_view {
	unsigned int total;
	unsigned int page;
	enum ui_nearby_sort sort;
	struct ui_nearby_row rows[UI_NEARBY_ROWS];
};

static inline bool ui_eink_nearby_advance_on_release(uint32_t started, uint32_t released)
{
	return released - started >= 1000;
}

void ui_eink_nearby_build(struct ui_nearby_view *view, struct ui_nearby_reception receptions[],
			  unsigned int total, bool advance);
bool ui_eink_nearby_set_view(struct ui_nearby_view *current, const struct ui_nearby_view *next);
void ui_eink_nearby_draw(const struct ui_nearby_view *view, int64_t now_ms);

void ui_nearby_publish(const struct ui_nearby_view *view, bool interactive);
void ui_nearby_draw(void);

#ifdef __cplusplus
}
#endif

/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_NEARBY_ROWS 9
#define UI_NEARBY_NAME_WIDTH 16

struct ui_nearby_view {
	unsigned int total;
	unsigned int selected;
	char names[UI_NEARBY_ROWS][UI_NEARBY_NAME_WIDTH + 1];
};

static inline bool ui_eink_nearby_advance_on_release(uint32_t started, uint32_t released)
{
	return released - started >= 1000;
}

void ui_eink_nearby_build(struct ui_nearby_view *view, const char *const names[],
			  unsigned int total, bool advance);
bool ui_eink_nearby_set_view(struct ui_nearby_view *current, const struct ui_nearby_view *next);
void ui_eink_nearby_draw(const struct ui_nearby_view *view);

void ui_nearby_publish(const struct ui_nearby_view *view, bool interactive);
void ui_nearby_draw(void);

#ifdef __cplusplus
}
#endif

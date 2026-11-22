/* SPDX-License-Identifier: MIT */

#include "eink_nearby.h"
#include "display.h"

#include <stdio.h>
#include <string.h>

void ui_eink_nearby_build(struct ui_nearby_view *view, const char *const names[],
			  unsigned int total, bool advance)
{
	if (view->selected >= total || (advance && ++view->selected == total)) {
		view->selected = 0;
	}
	view->total = total;
	memset(view->names, 0, sizeof(view->names));

	unsigned int first = view->selected / UI_NEARBY_ROWS * UI_NEARBY_ROWS;
	for (unsigned int i = 0; i < UI_NEARBY_ROWS && first + i < total; ++i) {
		char name[32];

		utf8_to_latin1(name, names[first + i], sizeof(name));
		const char *text = name[0] ? name : "Unnamed";
		size_t length = strlen(text);
		if (length > UI_NEARBY_NAME_WIDTH) {
			memcpy(view->names[i], text, UI_NEARBY_NAME_WIDTH - 3);
			memcpy(view->names[i] + UI_NEARBY_NAME_WIDTH - 3, "...", 3);
		} else {
			memcpy(view->names[i], text, length);
		}
	}
}

bool ui_eink_nearby_set_view(struct ui_nearby_view *current, const struct ui_nearby_view *next)
{
	if (current->total == next->total && current->selected == next->selected &&
	    memcmp(current->names, next->names, sizeof(current->names)) == 0) {
		return false;
	}
	*current = *next;
	return true;
}

void ui_eink_nearby_draw(const struct ui_nearby_view *view)
{
	char heading[sizeof("Nearby (4294967295)")];
	snprintf(heading, sizeof(heading), "Nearby (%u)", view->total);

	mc_display_text(10, 2, heading, false);
	mc_display_hline(10, 20, mc_display_width() - 20);

	if (!view->total) {
		mc_display_text(10, 57, "No direct", false);
		mc_display_text(10, 77, "repeaters heard", false);
		return;
	}

	unsigned int first = view->selected / UI_NEARBY_ROWS * UI_NEARBY_ROWS;
	for (unsigned int i = 0; i < UI_NEARBY_ROWS && first + i < view->total; ++i) {
		int y = 24 + i * 18;
		if (first + i == view->selected) {
			mc_display_text(10, y, ">", false);
		}
		mc_display_text(30, y, view->names[i], false);
	}
	if (view->total > 1) {
		mc_display_text(10, 184, "Hold: next", false);
	}
}

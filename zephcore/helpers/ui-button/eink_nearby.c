/* SPDX-License-Identifier: MIT */

#include "eink_nearby.h"
#include "display.h"

#include <stdio.h>
#include <string.h>

enum { LEFT_MARGIN = 10 };

static int signal(const struct ui_nearby_reception *reception, enum ui_nearby_sort sort)
{
	return sort == UI_NEARBY_SNR ? reception->snr : reception->rssi;
}

static unsigned int page_count(unsigned int total)
{
	return (total + UI_NEARBY_ROWS - 1) / UI_NEARBY_ROWS;
}

static void format_label(char *label, size_t width, const char *name, const char *qualifier)
{
	size_t name_len = strlen(name);
	size_t qualifier_len = strlen(qualifier);
	if (qualifier_len >= width) {
		qualifier = "?";
		qualifier_len = 1;
	}
	size_t available = width - qualifier_len;
	if (name_len > available) {
		memcpy(label, name, available - 1);
		label[available - 1] = '~';
		name_len = available;
	} else {
		memcpy(label, name, name_len);
	}
	strcpy(label + name_len, qualifier);
}

void ui_eink_nearby_build(struct ui_nearby_view *view, struct ui_nearby_reception receptions[],
			  unsigned int total, bool advance)
{
	static const int value_columns[] = {
		[UI_NEARBY_RECENT] = sizeof("99s") - 1,
		[UI_NEARBY_SNR] = sizeof("-128") - 1,
		[UI_NEARBY_RSSI] = sizeof("-32768") - 1,
	};
	/* A stable sort preserves reception order when signal values match. */
	if (view->sort != UI_NEARBY_RECENT) {
		for (unsigned int i = 1; i < total; ++i) {
			struct ui_nearby_reception entry = receptions[i];
			unsigned int j = i;
			while (j > 0 && signal(&entry, view->sort) > signal(&receptions[j - 1], view->sort)) {
				receptions[j] = receptions[j - 1];
				--j;
			}
			receptions[j] = entry;
		}
	}

	if (advance) {
		++view->page;
	}
	if (view->page >= page_count(total)) {
		view->page = 0;
	}
	view->total = total;
	memset(view->rows, 0, sizeof(view->rows));

	int font_width = mc_display_font_width();
	if (!font_width) {
		return;
	}
	int name_width = (mc_display_width() - LEFT_MARGIN) / font_width - value_columns[view->sort];
	if (name_width < 2) {
		return;
	}
	if (name_width >= (int)sizeof(view->rows[0].name)) {
		name_width = sizeof(view->rows[0].name) - 1;
	}

	unsigned int first = view->page * UI_NEARBY_ROWS;
	for (unsigned int i = 0; i < UI_NEARBY_ROWS && first + i < total; ++i) {
		const struct ui_nearby_reception *reception = &receptions[first + i];
		struct ui_nearby_row *row = &view->rows[i];
		char name[32];

		row->value = view->sort == UI_NEARBY_RECENT ? reception->heard_ms : signal(reception, view->sort);
		utf8_to_latin1(name, reception->name, sizeof(name));
		const char *text = name[0] ? name : "Unnamed";
		format_label(row->name, name_width, text, reception->qualifier);
	}
}

bool ui_eink_nearby_set_view(struct ui_nearby_view *current, const struct ui_nearby_view *next)
{
	if (current->total == next->total && current->page == next->page &&
	    current->sort == next->sort &&
	    memcmp(current->rows, next->rows, sizeof(current->rows)) == 0) {
		return false;
	}
	*current = *next;
	return true;
}

void ui_eink_nearby_draw(const struct ui_nearby_view *view, int64_t now_ms)
{
	static const char *const sort_labels[] = {"NEW", "SNR", "RSSI"};
	char heading[sizeof("Nearby 4294967295 RSSI 4294967295/4294967295")];
	unsigned int pages = page_count(view->total);
	if (pages > 1) {
		snprintf(heading, sizeof(heading), "Nearby %u %s %u/%u",
			 view->total, sort_labels[view->sort], view->page + 1, pages);
	} else {
		snprintf(heading, sizeof(heading), "Nearby (%u) %s", view->total, sort_labels[view->sort]);
	}

	mc_display_text(LEFT_MARGIN, 2, heading, false);
	mc_display_hline(LEFT_MARGIN, 20, mc_display_width() - 2 * LEFT_MARGIN);
	mc_display_text(LEFT_MARGIN, 184, pages > 1 ? "Tap sort Hold next" : "Tap sort", false);

	if (!view->total) {
		mc_display_text(LEFT_MARGIN, 57, "No direct", false);
		mc_display_text(LEFT_MARGIN, 77, "repeaters heard", false);
		return;
	}

	unsigned int first = view->page * UI_NEARBY_ROWS;
	for (unsigned int i = 0; i < UI_NEARBY_ROWS && first + i < view->total; ++i) {
		const struct ui_nearby_row *row = &view->rows[i];
		char value[sizeof("-32768")];
		int y = 24 + i * 18;
		mc_display_text(LEFT_MARGIN, y, row->name, false);
		int length;
		if (view->sort == UI_NEARBY_RECENT) {
			int64_t age_ms = now_ms - row->value;
			unsigned int seconds = age_ms <= 0 ? 0 : age_ms >= 99000 ? 99 : (unsigned int)age_ms / 1000;
			length = snprintf(value, sizeof(value), "%us", seconds);
		} else {
			length = snprintf(value, sizeof(value), "%d", (int)row->value);
		}
		mc_display_text(mc_display_width() - length * mc_display_font_width(), y, value, false);
	}
}

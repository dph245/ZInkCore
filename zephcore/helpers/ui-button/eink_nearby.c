/* SPDX-License-Identifier: MIT */

#include "eink_nearby.h"
#include "display.h"

#include <stdio.h>
#include <string.h>

enum { LEFT_MARGIN = 10, BODY_TOP = 24, FOOTER_Y = 184, ROW_PITCH = 18 };

static int64_t reception_value(const struct ui_nearby_reception *reception, enum ui_nearby_sort sort)
{
	switch (sort) {
	case UI_NEARBY_SNR: return reception->snr;
	case UI_NEARBY_RSSI: return reception->rssi;
	case UI_NEARBY_DISTANCE: return reception->distance_m;
	default: return reception->heard_ms;
	}
}

static bool sorts_before(int64_t value, int64_t other, enum ui_nearby_sort sort)
{
	if (sort == UI_NEARBY_DISTANCE) {
		return value >= 0 && (other < 0 || value < other);
	}
	return value > other;
}

static unsigned int page_count(unsigned int total)
{
	return (total + UI_NEARBY_ROWS - 1) / UI_NEARBY_ROWS;
}

static void format_label(char *label, size_t size, int width, const char *name, const char *qualifier)
{
	int qualifier_width = mc_display_text_width(qualifier);
	if (qualifier_width >= width || strlen(qualifier) >= size - 1) {
		qualifier = "?";
		qualifier_width = mc_display_text_width(qualifier);
	}
	size_t capacity = size - 1 - strlen(qualifier);
	size_t name_len = mc_display_emoji_text_fit(name, width - qualifier_width, capacity);
	bool truncated = name[name_len] && width - qualifier_width >= mc_display_text_width("~");
	if (truncated) {
		name_len = mc_display_emoji_text_fit(name, width - qualifier_width - mc_display_text_width("~"),
						    capacity - 1);
	}
	memcpy(label, name, name_len);
	if (truncated) {
		label[name_len++] = '~';
	}
	strcpy(label + name_len, qualifier);
}

void ui_eink_nearby_build(struct ui_nearby_view *view, struct ui_nearby_reception receptions[],
			  unsigned int total, bool advance)
{
	static const char *const widest_values[] = {
		[UI_NEARBY_RECENT] = "88s",
		[UI_NEARBY_SNR] = "-888",
		[UI_NEARBY_RSSI] = "-88888",
		[UI_NEARBY_DISTANCE] = "88888.8",
	};
	/* A stable sort preserves reception order when values match. */
	if (view->sort != UI_NEARBY_RECENT) {
		for (unsigned int i = 1; i < total; ++i) {
			struct ui_nearby_reception entry = receptions[i];
			int64_t value = reception_value(&entry, view->sort);
			unsigned int j = i;
			while (j > 0 && sorts_before(value, reception_value(&receptions[j - 1], view->sort), view->sort)) {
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

	int name_width = mc_display_width() - LEFT_MARGIN - mc_display_text_width(widest_values[view->sort]);
	if (name_width < mc_display_text_width("~?")) {
		return;
	}

	unsigned int first = view->page * UI_NEARBY_ROWS;
	for (unsigned int i = 0; i < UI_NEARBY_ROWS && first + i < total; ++i) {
		const struct ui_nearby_reception *reception = &receptions[first + i];
		struct ui_nearby_row *row = &view->rows[i];
		char name[32];

		row->value = reception_value(reception, view->sort);
		if (view->sort == UI_NEARBY_DISTANCE && row->value >= 0) {
			row->value = (row->value + 50) / 100;
		}
		utf8_to_eink_name(name, reception->name, sizeof(name));
		const char *text = name[0] ? name : "Unnamed";
		format_label(row->name, sizeof(row->name), name_width, text, reception->qualifier);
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
	static const char *const sort_labels[] = {"TIME", "SNR (dB)", "RSSI (dB)", "KM"};
	char heading[sizeof("Nearby 4294967295 RSSI (dB) 4294967295/4294967295")];
	unsigned int pages = page_count(view->total);
	if (pages > 1) {
		snprintf(heading, sizeof(heading), "Nearby %u %s %u/%u",
			 view->total, sort_labels[view->sort], view->page + 1, pages);
	} else {
		snprintf(heading, sizeof(heading), "Nearby (%u) %s", view->total, sort_labels[view->sort]);
	}

	mc_display_text(LEFT_MARGIN, 2, heading, false);
	mc_display_hline(LEFT_MARGIN, 20, mc_display_width() - 2 * LEFT_MARGIN);
	mc_display_text(LEFT_MARGIN, FOOTER_Y, pages > 1 ? "O: sort, hold: next" : "Press O to sort", false);

	if (!view->total) {
		mc_display_text(LEFT_MARGIN, 57, "No direct", false);
		mc_display_text(LEFT_MARGIN, 77, "repeaters heard", false);
		return;
	}

	unsigned int first = view->page * UI_NEARBY_ROWS;
	for (unsigned int i = 0; i < UI_NEARBY_ROWS && first + i < view->total; ++i) {
		const struct ui_nearby_row *row = &view->rows[i];
		char value[sizeof("20015.1")];
		int y = BODY_TOP + i * ROW_PITCH;
		mc_display_emoji_text(LEFT_MARGIN, y, row->name);
		if (view->sort == UI_NEARBY_RECENT) {
			int64_t age_ms = now_ms - row->value;
			unsigned int seconds = age_ms <= 0 ? 0 : age_ms >= 99000 ? 99 : (unsigned int)age_ms / 1000;
			snprintf(value, sizeof(value), "%us", seconds);
		} else if (view->sort == UI_NEARBY_DISTANCE) {
			if (row->value < 0) {
				strcpy(value, "-");
			} else {
				unsigned int tenths_km = (unsigned int)row->value;
				snprintf(value, sizeof(value), "%u.%u", tenths_km / 10, tenths_km % 10);
			}
		} else {
			snprintf(value, sizeof(value), "%d", (int)row->value);
		}
		mc_display_text(mc_display_width() - mc_display_text_width(value), y, value, false);
	}
}

/* SPDX-License-Identifier: MIT */
#include "dm_history.h"
#include "eink_font.h"

#include <stdio.h>
#include <time.h>

void ui_dm_format_received(char *text, size_t size, uint32_t received_at, int16_t tz_minutes)
{
	/* Match the button UI clock's validity threshold. */
	if (received_at <= 1735689600) {
		snprintf(text, size, "Time unavailable");
		return;
	}

	time_t local = (int64_t)received_at + (int32_t)tz_minutes * 60;
	struct tm date;
	if (!gmtime_r(&local, &date)) {
		snprintf(text, size, "Time unavailable");
		return;
	}
	snprintf(text, size, "%02d.%02d.%04d %02d:%02d",
		 date.tm_mday, date.tm_mon + 1, date.tm_year + 1900, date.tm_hour, date.tm_min);
}

const char *ui_dm_next_line(const char *text, size_t width, size_t *length)
{
	const char *end = text;
	const char *space = text;
	size_t pixels = 0;

	while (*end && *end != '\n') {
		const char *next = end;
		size_t advance = ui_dm_read_glyph(&next).advance;
		if (end != text && pixels + advance > width) {
			break;
		}
		if (*end == ' ') {
			space = end;
		}
		pixels += advance;
		end = next;
	}
	*length = end - text;
	if (*end == '\n' || *end == ' ') {
		return end + 1;
	}
	if (*end && space != text) {
		*length = space - text;
		return space + 1;
	}
	return end;
}

void ui_dm_add(struct ui_dm_history *history, const struct ui_dm_message *message)
{
	if (history->selected == history->head + 1) {
		history->selected = 0;
		history->offset = 0;
	}
	history->messages[history->head] = *message;
	history->head = (history->head + 1) % UI_DM_HISTORY_SIZE;
	if (history->count < UI_DM_HISTORY_SIZE) {
		history->count++;
	}
}

void ui_dm_open_latest(struct ui_dm_history *history)
{
	history->selected = history->count ?
		(history->head + UI_DM_HISTORY_SIZE - 1) % UI_DM_HISTORY_SIZE + 1 : 0;
	history->offset = 0;
}

void ui_dm_advance(struct ui_dm_history *history, size_t width, size_t rows)
{
	if (!history->selected) {
		ui_dm_open_latest(history);
		return;
	}
	struct ui_dm_message *message = &history->messages[history->selected - 1];
	const char *next = message->text + history->offset;
	size_t length;

	for (size_t row = 0; row < rows && *next; row++) {
		next = ui_dm_next_line(next, width, &length);
	}
	if (*next) {
		history->offset = next - message->text;
		return;
	}

	message->unread = false;
	uint8_t oldest = (history->head + UI_DM_HISTORY_SIZE - history->count) %
		UI_DM_HISTORY_SIZE + 1;
	history->selected = history->selected == oldest ? 0 :
		(history->selected + UI_DM_HISTORY_SIZE - 2) % UI_DM_HISTORY_SIZE + 1;
	history->offset = 0;
}

bool ui_dm_unread(const struct ui_dm_history *history)
{
	for (size_t i = 0; i < UI_DM_HISTORY_SIZE; i++) {
		if (history->messages[i].unread) {
			return true;
		}
	}
	return false;
}

void ui_dm_mark_all_read(struct ui_dm_history *history)
{
	for (size_t i = 0; i < UI_DM_HISTORY_SIZE; i++) {
		history->messages[i].unread = false;
	}
}

/* SPDX-License-Identifier: MIT */
#include "dm_history.h"

const char *ui_dm_next_line(const char *text, size_t columns, size_t *length)
{
	size_t end = 0;
	size_t space = 0;

	while (end < columns && text[end] && text[end] != '\n') {
		if (text[end] == ' ') {
			space = end;
		}
		end++;
	}
	*length = end;
	if (text[end] == '\n' || (end == columns && text[end] == ' ')) {
		return text + end + 1;
	}
	if (text[end] && space > 0) {
		*length = space;
		return text + space + 1;
	}
	return text + end;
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

void ui_dm_advance(struct ui_dm_history *history, size_t columns, size_t rows)
{
	if (!history->selected) {
		ui_dm_open_latest(history);
		return;
	}
	struct ui_dm_message *message = &history->messages[history->selected - 1];
	const char *next = message->text + history->offset;
	size_t length;

	for (size_t row = 0; row < rows && *next; row++) {
		next = ui_dm_next_line(next, columns, &length);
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

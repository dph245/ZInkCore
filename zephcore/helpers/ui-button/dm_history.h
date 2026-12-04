/* SPDX-License-Identifier: MIT */
#ifndef ZINKCORE_DM_HISTORY_H
#define ZINKCORE_DM_HISTORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_DM_HISTORY_SIZE 8
#define UI_DM_TEXT_SIZE 185 /* 184-byte radio payload plus terminator */

struct ui_dm_message {
	char sender[32];
	char text[UI_DM_TEXT_SIZE];
	bool unread;
	uint32_t received_at; /* UTC epoch from this receiver */
};

struct ui_dm_history {
	struct ui_dm_message messages[UI_DM_HISTORY_SIZE];
	uint8_t head;
	uint8_t count;
	uint8_t selected; /* 0 is the overview, otherwise slot + 1 */
	uint16_t offset;
};

void ui_dm_add(struct ui_dm_history *history, const struct ui_dm_message *message);
void ui_dm_open_latest(struct ui_dm_history *history);
void ui_dm_advance(struct ui_dm_history *history, size_t columns, size_t rows);
bool ui_dm_unread(const struct ui_dm_history *history);
void ui_dm_mark_all_read(struct ui_dm_history *history);
const char *ui_dm_next_line(const char *text, size_t columns, size_t *length);
void ui_dm_format_received(char *text, size_t size, uint32_t received_at, int16_t tz_minutes);

#ifdef __cplusplus
}
#endif

#endif

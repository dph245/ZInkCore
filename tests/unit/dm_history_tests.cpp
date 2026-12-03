/* SPDX-License-Identifier: MIT */
#include "test.h"
#include <helpers/ui-button/dm_history.h>
#include <helpers/ui/message_alert_policy.h>
#include <mesh/MeshCore.h>

#include <cstdio>
#include <cstring>
#include <string>

TEST(dm_history_pages, "UNIT-DM-001", "Every screen precedes local acknowledgement and older DMs")
{
	struct ui_dm_history history = {};
	ui_dm_message older = { "Alice", "older", true };
	ui_dm_message newer = { "Bob", "abcde\n\n1234567\nfinal", true };
	ui_dm_add(&history, &older);
	ui_dm_add(&history, &newer);

	ui_dm_advance(&history, 5, 2);
	CHECK(history.selected == 2 && history.offset == 0);
	ui_dm_advance(&history, 5, 2);
	CHECK(history.selected == 2 && history.offset == 7);
	ui_dm_advance(&history, 5, 2);
	CHECK(history.selected == 2 && history.offset == 15);
	CHECK(history.messages[1].unread);
	ui_dm_advance(&history, 5, 2);
	CHECK(history.selected == 1 && history.offset == 0);
	CHECK(!history.messages[1].unread && ui_dm_unread(&history));
	ui_dm_advance(&history, 5, 2);
	CHECK(history.selected == 0 && !ui_dm_unread(&history));
}

TEST(dm_history_wrap, "UNIT-DM-002", "Wrapping fits words and preserves the end of maximum-length text")
{
	size_t length = 0;
	const char *text = "one two three";
	const char *next = ui_dm_next_line(text, 8, &length);
	CHECK(std::string(text, length) == "one two");
	CHECK(std::strcmp(next, "three") == 0);

	ui_dm_message message = { "Alice", "", true };
	CHECK(sizeof(message.text) > MAX_PACKET_PAYLOAD);
	std::memset(message.text, 'a', MAX_PACKET_PAYLOAD);
	message.text[MAX_PACKET_PAYLOAD - 1] = 'z';
	text = message.text;
	std::string rendered;
	while (*text) {
		next = ui_dm_next_line(text, 25, &length);
		CHECK(length > 0 && length <= 25);
		rendered.append(text, length);
		text = next;
	}
	CHECK(rendered == message.text);
}

TEST(dm_history_rollover, "UNIT-DM-003", "New arrivals retain the open message until its slot is overwritten")
{
	struct ui_dm_history history = {};
	ui_dm_message message = { "Alice", "first", true };
	ui_dm_add(&history, &message);
	ui_dm_advance(&history, 25, 6);
	CHECK(history.selected == 1);
	message.unread = false;
	for (unsigned i = 1; i < UI_DM_HISTORY_SIZE; i++) {
		std::snprintf(message.text, sizeof(message.text), "Message %u", i);
		ui_dm_add(&history, &message);
		CHECK(history.selected == 1);
	}
	CHECK(history.count == UI_DM_HISTORY_SIZE && ui_dm_unread(&history));
	ui_dm_mark_all_read(&history);
	CHECK(!ui_dm_unread(&history));
	CHECK(std::strcmp(history.messages[0].text, "first") == 0);
	ui_dm_add(&history, &message);
	CHECK(history.selected == 0 && history.count == UI_DM_HISTORY_SIZE);
	ui_dm_advance(&history, 25, 6);
	CHECK(history.selected == 1);
}

TEST(dm_alert_scope, "UNIT-DM-004", "Tone and LED use the same offline alert scope")
{
	for (bool dm_only : {false, true}) {
		unsigned allowed = ui_message_alert_mask(dm_only);
		CHECK((ui_offline_message_alert(false, true) & allowed) == 0);
		CHECK((ui_offline_message_alert(true, true) & allowed) == 0);
		CHECK((ui_offline_message_alert(false, false) & allowed) == DM_ALERT);
		CHECK((ui_offline_message_alert(true, false) & allowed) == (dm_only ? 0u : (unsigned)GROUP_ALERT));
	}
}

TEST(dm_open_latest, "UNIT-DM-005", "Opening a new DM starts at the first line and preserves older unread DMs")
{
	struct ui_dm_history history = {};
	ui_dm_message older = { "Alice", "first\nsecond", true };
	ui_dm_message newer = { "Bob", "new", false };
	for (unsigned i = 0; i < UI_DM_HISTORY_SIZE; i++) {
		ui_dm_add(&history, &older);
	}
	ui_dm_advance(&history, 25, 1);
	ui_dm_advance(&history, 25, 1);
	CHECK(history.selected == UI_DM_HISTORY_SIZE && history.offset == 6);

	ui_dm_add(&history, &newer);
	ui_dm_open_latest(&history);
	CHECK(history.selected == 1 && history.offset == 0);
	CHECK(std::strcmp(history.messages[history.selected - 1].text, "new") == 0);
	CHECK(history.messages[UI_DM_HISTORY_SIZE - 1].unread);

	ui_dm_advance(&history, 25, 1);
	CHECK(history.selected == UI_DM_HISTORY_SIZE && history.offset == 0);
}

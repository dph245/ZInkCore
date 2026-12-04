/* SPDX-License-Identifier: MIT */
#include "test.h"
#include <helpers/ui/eink_font.h>
#include <helpers/ui-button/dm_history.h>
#include <helpers/ui/display_charset.h>
#include <helpers/ui/message_alert_policy.h>
#include <mesh/MeshCore.h>

#include <cstdio>
#include <cstring>
#include <string>

TEST(dm_history_pages, "UNIT-DM-001", "Every screen precedes local acknowledgement and older DMs")
{
	struct ui_dm_history history = {};
	ui_dm_message older = { "Alice", "older", true, 1796398133 };
	ui_dm_message newer = { "Bob", "abcde\n\n1234567\nfinal", true, 1796428733 };
	ui_dm_add(&history, &older);
	ui_dm_add(&history, &newer);

	ui_dm_advance(&history, 40, 2);
	CHECK(history.selected == 2 && history.offset == 0);
	CHECK(history.messages[history.selected - 1].received_at == newer.received_at);
	ui_dm_advance(&history, 40, 2);
	CHECK(history.selected == 2 && history.offset == 7);
	ui_dm_advance(&history, 40, 2);
	CHECK(history.selected == 2 && history.offset == 15);
	CHECK(history.messages[1].unread);
	ui_dm_advance(&history, 40, 2);
	CHECK(history.selected == 1 && history.offset == 0);
	CHECK(history.messages[history.selected - 1].received_at == older.received_at);
	CHECK(!history.messages[1].unread && ui_dm_unread(&history));
	ui_dm_advance(&history, 40, 2);
	CHECK(history.selected == 0 && !ui_dm_unread(&history));
}

TEST(dm_history_wrap, "UNIT-DM-002", "Wrapping fits words and preserves the end of maximum-length text")
{
	size_t length = 0;
	const char *text = "one two three";
	const char *next = ui_dm_next_line(text, 52, &length);
	CHECK(std::string(text, length) == "one two");
	CHECK(std::strcmp(next, "three") == 0);

	ui_dm_message message = { "Alice", "", true, 0 };
	CHECK(sizeof(message.text) > MAX_PACKET_PAYLOAD);
	std::memset(message.text, 'a', MAX_PACKET_PAYLOAD);
	message.text[MAX_PACKET_PAYLOAD - 1] = 'z';
	text = message.text;
	std::string rendered;
	while (*text) {
		next = ui_dm_next_line(text, 150, &length);
		CHECK(length > 0 && length <= 25);
		rendered.append(text, length);
		text = next;
	}
	CHECK(rendered == message.text);
}

TEST(dm_history_rollover, "UNIT-DM-003", "New arrivals retain the open message until its slot is overwritten")
{
	struct ui_dm_history history = {};
	ui_dm_message message = { "Alice", "first", true, 0 };
	ui_dm_add(&history, &message);
	ui_dm_advance(&history, 150, 6);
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
	ui_dm_advance(&history, 150, 6);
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
	ui_dm_message older = { "Alice", "first\nsecond", true, 0 };
	ui_dm_message newer = { "Bob", "new", false, 0 };
	for (unsigned i = 0; i < UI_DM_HISTORY_SIZE; i++) {
		ui_dm_add(&history, &older);
	}
	ui_dm_advance(&history, 150, 1);
	ui_dm_advance(&history, 150, 1);
	CHECK(history.selected == UI_DM_HISTORY_SIZE && history.offset == 6);

	ui_dm_add(&history, &newer);
	ui_dm_open_latest(&history);
	CHECK(history.selected == 1 && history.offset == 0);
	CHECK(std::strcmp(history.messages[history.selected - 1].text, "new") == 0);
	CHECK(history.messages[UI_DM_HISTORY_SIZE - 1].unread);

	ui_dm_advance(&history, 150, 1);
	CHECK(history.selected == UI_DM_HISTORY_SIZE && history.offset == 0);
}

TEST(dm_reception_date, "UNIT-DM-006", "Reception date uses the configured timezone and handles an unset clock")
{
	char text[24];
	ui_dm_format_received(text, sizeof(text), 1796428733, 0);
	CHECK(std::strcmp(text, "04.12.2026 23:58") == 0);
	ui_dm_format_received(text, sizeof(text), 1796428733, 60);
	CHECK(std::strcmp(text, "05.12.2026 00:58") == 0);
	ui_dm_format_received(text, sizeof(text), 1796428733, -210);
	CHECK(std::strcmp(text, "04.12.2026 20:28") == 0);
	ui_dm_format_received(text, sizeof(text), 3600, 60);
	CHECK(std::strcmp(text, "Time unavailable") == 0);
}

TEST(dm_emoji_wrap, "UNIT-DM-007", "Emoji keep distinct bitmaps and a fixed advance in proportional text")
{
	ui_dm_message message = {};
	utf8_to_dm_display(message.text, "Grüße\r\nA🙂👍🏽❤️🫎🇩🇪!", sizeof(message.text));
	CHECK(std::memcmp(message.text, "Gr\xfc\xdf" "e\nA", 7) == 0);
	CHECK(std::strlen(message.text) == 20);
	const char *cursor = message.text + 7;
	const auto smile = ui_dm_read_glyph(&cursor);
	const auto thumb = ui_dm_read_glyph(&cursor);
	const auto heart = ui_dm_read_glyph(&cursor);
	const auto moose = ui_dm_read_glyph(&cursor);
	CHECK(smile.height == DM_EMOJI_HEIGHT && thumb.height == DM_EMOJI_HEIGHT);
	CHECK(heart.height == DM_EMOJI_HEIGHT && moose.height == DM_EMOJI_HEIGHT);
	CHECK(std::memcmp(smile.bitmap, thumb.bitmap, DM_EMOJI_BITMAP_SIZE) != 0);
	CHECK(std::memcmp(thumb.bitmap, heart.bitmap, DM_EMOJI_BITMAP_SIZE) != 0);
	CHECK(std::memcmp(heart.bitmap, moose.bitmap, DM_EMOJI_BITMAP_SIZE) != 0);
	CHECK(*cursor == '!');
	size_t length = 0;
	CHECK(ui_dm_next_line(message.text + 6, 45, &length) == message.text + 13);
	CHECK(length == 7);
	CHECK(ui_dm_next_line(message.text + 16, 18, &length) == message.text + 19);
	CHECK(length == 3);

	utf8_to_dm_display(message.text, "\x10" "家\t🙂", 4);
	CHECK(message.text[0] == '?' && message.text[1] == '?' && message.text[2] == ' ');
	CHECK(message.text[3] == '\0');
}

TEST(dm_proportional_font, "UNIT-DM-008", "Glyph metrics drive pixel wrapping and page offsets")
{
	const auto narrow = ui_eink_get_glyph('i');
	const auto wide = ui_eink_get_glyph('W');
	CHECK(narrow.advance == 4 && wide.advance == 13);
	CHECK(ui_eink_get_glyph(0xfc).width > 0); // ü
	CHECK(ui_eink_get_glyph(0x80).width > 0); // Ő
	CHECK(ui_eink_text_width("iiWW") == 34);
	CHECK(ui_eink_text_fit("iiWW", 21) == 3);
	CHECK(ui_eink_text_fit("iiWW", 20) == 2);
	for (unsigned slot = 0x20; slot <= 0xff; slot++) {
		const auto glyph = ui_eink_get_glyph(slot);
		CHECK(glyph.advance > 0 && glyph.left + glyph.width <= glyph.advance);
		CHECK(glyph.top + glyph.height <= UI_DM_FONT_HEIGHT);
	}

	struct ui_dm_history history = {};
	const ui_dm_message message = { "Alice", "ii Wi WW", true, 0 };
	ui_dm_add(&history, &message);
	ui_dm_open_latest(&history);
	const size_t width = 20;
	size_t length = 0;
	const char *text = history.messages[0].text;
	const char *next = ui_dm_next_line(text, width, &length);
	CHECK(length == 2 && next == text + 3);
	ui_dm_advance(&history, width, 1);
	CHECK(history.offset == next - text);
	next = ui_dm_next_line(next, width, &length);
	CHECK(length == 2 && next == text + 6);
	ui_dm_advance(&history, width, 1);
	CHECK(history.offset == next - text);
	CHECK(ui_dm_next_line(next, 1, &length) == next + 1 && length == 1);
}

TEST(dm_extended_emoji, "UNIT-DM-009", "Common Unifont emoji render and escaped icons wrap as whole glyphs")
{
	const char *icons[] = {
		"🫎", "🙂", "😀", "😂", "😉", "😍", "😎", "😔", "😭", "😠",
		"❤️", "👍", "👎", "🙏", "🔥", "✅", "🎉", "☕", "🤔", "😮",
		"😴", "🙃", "😬", "😇", "😘", "🤩", "👋", "👏", "💪", "🙌",
		"🤝", "👌", "✌️", "💯", "⭐", "⚠️", "❌", "🎂", "🍺", "☀️",
	};
	const uint8_t *seen[40] = {};
	for (size_t i = 0; i < 40; i++) {
		char encoded[4];
		utf8_to_dm_display(encoded, icons[i], sizeof(encoded));
		const char *next = encoded;
		const auto glyph = ui_dm_read_glyph(&next);
		CHECK(*next == '\0' && glyph.height == DM_EMOJI_HEIGHT);
		CHECK(glyph.width == DM_EMOJI_WIDTH && glyph.advance == 18);
		for (size_t previous = 0; previous < i; previous++) {
			CHECK(std::memcmp(seen[previous], glyph.bitmap, DM_EMOJI_BITMAP_SIZE) != 0);
		}
		seen[i] = glyph.bitmap;
	}

	ui_dm_message message = { "Alice", "", true, 0 };
	utf8_to_dm_display(message.text, "WW☕️👋🏽ü i", sizeof(message.text));
	const char *text = message.text;
	CHECK(std::strlen(text) == 11);
	CHECK((uint8_t)text[2] == DM_EMOJI_ESCAPE && (uint8_t)text[5] == DM_EMOJI_ESCAPE);
	CHECK((uint8_t)text[8] == 0xfc);
	size_t length = 0;
	CHECK(ui_dm_next_line(text, 36, &length) == text + 2 && length == 2);
	CHECK(ui_dm_next_line(text + 2, 18, &length) == text + 5 && length == 3);

	struct ui_dm_history history = {};
	ui_dm_add(&history, &message);
	ui_dm_open_latest(&history);
	ui_dm_advance(&history, 36, 1);
	CHECK(history.offset == 2);
	ui_dm_advance(&history, 36, 1);
	CHECK(history.offset == 8);

	char short_buffer[4];
	utf8_to_dm_display(short_buffer, "i☕", sizeof(short_buffer));
	CHECK(std::strcmp(short_buffer, "i") == 0);
	utf8_to_dm_display(short_buffer, "☕i", sizeof(short_buffer));
	CHECK(std::strlen(short_buffer) == 3);
}

TEST(dm_unsupported_emoji, "UNIT-DM-010", "Unsupported emoji sequences disappear without losing neighboring text")
{
	char text[80];
	utf8_to_dm_display(text, "A🇩🇪B👩‍🚀C1️⃣D#⃣E\U0001FAFFF", sizeof(text));
	CHECK(std::strcmp(text, "ABCDEF") == 0);
	utf8_to_dm_display(text, "© 123 #*家🚀🦄!", sizeof(text));
	CHECK(std::memcmp(text, "\xa9" " 123 #*?", 9) == 0);
	const char *next = text + 9;
	const auto rocket = ui_dm_read_glyph(&next);
	const auto unicorn = ui_dm_read_glyph(&next);
	CHECK(rocket.height == DM_EMOJI_HEIGHT && unicorn.height == DM_EMOJI_HEIGHT);
	CHECK(rocket.bitmap != unicorn.bitmap && *next == '!');
	utf8_to_dm_display(text, "©©️", sizeof(text));
	CHECK((uint8_t)text[0] == 0xA9 && (uint8_t)text[1] == DM_EMOJI_ESCAPE);
	next = text + 1;
	CHECK(ui_dm_read_glyph(&next).height == DM_EMOJI_HEIGHT && *next == '\0');
}

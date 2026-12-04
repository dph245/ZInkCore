/* SPDX-License-Identifier: MIT */
#include "eink_font.h"
#include "display_charset.h"

struct glyph_metrics {
	uint16_t offset;
	uint8_t advance;
	uint8_t width;
	uint8_t height;
	uint8_t left;
	uint8_t top;
};

#include "eink_font_data.inc"

struct ui_eink_glyph ui_eink_get_glyph(uint8_t slot)
{
	if (slot < ' ') {
		slot = '?';
	}
	const struct glyph_metrics *glyph = &glyphs[slot - ' '];
	return (struct ui_eink_glyph) {
		.bitmap = bitmaps + glyph->offset,
		.advance = glyph->advance,
		.width = glyph->width,
		.height = glyph->height,
		.left = glyph->left,
		.top = glyph->top,
	};
}

int ui_eink_text_width(const char *text)
{
	int width = 0;
	for (; *text; text++) {
		width += ui_eink_get_glyph((uint8_t)*text).advance;
	}
	return width;
}

size_t ui_eink_text_fit(const char *text, int width)
{
	const char *end = text;
	while (*end) {
		width -= ui_eink_get_glyph((uint8_t)*end).advance;
		if (width < 0) {
			break;
		}
		end++;
	}
	return end - text;
}

size_t ui_eink_emoji_text_fit(const char *text, int width, size_t capacity)
{
	const char *end = text;
	while (*end) {
		const char *next = end;
		width -= ui_dm_read_glyph(&next).advance;
		if (width < 0 || (size_t)(next - text) > capacity) {
			break;
		}
		end = next;
	}
	return end - text;
}

struct ui_eink_glyph ui_dm_read_glyph(const char **text)
{
	uint8_t slot = (uint8_t)*(*text)++;
	const uint8_t *token = (const uint8_t *)*text;
	if (slot == DM_EMOJI_ESCAPE && (token[0] & 0xC0) == 0x40 &&
	    (token[1] & 0xC0) == 0x40) {
		uint16_t index = ((token[0] & 0x3f) << 6) | (token[1] & 0x3f);
		*text += 2;
		const uint8_t *emoji = dm_emoji_bitmap(index);
		if (emoji) {
			return (struct ui_eink_glyph) {
				.bitmap = emoji,
				.advance = DM_EMOJI_WIDTH + 2,
				.width = DM_EMOJI_WIDTH,
				.height = DM_EMOJI_HEIGHT,
				.left = 1,
				.top = (UI_DM_FONT_HEIGHT - DM_EMOJI_HEIGHT) / 2,
			};
		}
	}
	return ui_eink_get_glyph(slot);
}

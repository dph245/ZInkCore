/* SPDX-License-Identifier: MIT */
#ifndef ZINKCORE_EINK_FONT_H
#define ZINKCORE_EINK_FONT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_DM_FONT_HEIGHT 17

struct ui_eink_glyph {
	const uint8_t *bitmap;
	uint8_t advance;
	uint8_t width;
	uint8_t height;
	uint8_t left;
	uint8_t top;
};

struct ui_eink_glyph ui_eink_get_glyph(uint8_t slot);
int ui_eink_text_width(const char *text);
size_t ui_eink_text_fit(const char *text, int width);
size_t ui_eink_emoji_text_fit(const char *text, int width, size_t capacity);
struct ui_eink_glyph ui_dm_read_glyph(const char **text);

#ifdef __cplusplus
}
#endif

#endif

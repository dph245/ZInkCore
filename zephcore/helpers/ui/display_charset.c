/*
 * Copyright (c) 2025 ZephCore
 * SPDX-License-Identifier: MIT
 */
#include "display_charset.h"

#include <stdbool.h>
#include <string.h>

/* ========== UTF-8 to display-charset sanitizer ==========
 *
 * The 6x8 font covers Latin-1 at its native code points (0xA0-0xFF) and
 * hosts 32 Latin Extended-A letters (Hungarian, Czech, Slovak, Polish, ...)
 * in the otherwise-unused C1 range 128-159 (see cfb_font_0608.c). */

/* Latin Extended-A code points with a real glyph -> font slot 128-159 */
static const struct {
	uint16_t cp;
	uint8_t slot;
} latin2_slots[] = {
	{ 0x0104, 132 }, { 0x0105, 133 },	/* A/a ogonek */
	{ 0x0106, 134 }, { 0x0107, 135 },	/* C/c acute */
	{ 0x010C, 136 }, { 0x010D, 137 },	/* C/c caron */
	{ 0x0118, 140 }, { 0x0119, 141 },	/* E/e ogonek */
	{ 0x011A, 138 }, { 0x011B, 139 },	/* E/e caron */
	{ 0x0141, 142 }, { 0x0142, 143 },	/* L/l stroke */
	{ 0x0143, 144 }, { 0x0144, 145 },	/* N/n acute */
	{ 0x0150, 128 }, { 0x0151, 129 },	/* O/o double acute */
	{ 0x0158, 146 }, { 0x0159, 147 },	/* R/r caron */
	{ 0x015A, 148 }, { 0x015B, 149 },	/* S/s acute */
	{ 0x0160, 150 }, { 0x0161, 151 },	/* S/s caron */
	{ 0x016E, 152 }, { 0x016F, 153 },	/* U/u ring */
	{ 0x0170, 130 }, { 0x0171, 131 },	/* U/u double acute */
	{ 0x0179, 154 }, { 0x017A, 155 },	/* Z/z acute */
	{ 0x017B, 156 }, { 0x017C, 157 },	/* Z/z dot above */
	{ 0x017D, 158 }, { 0x017E, 159 },	/* Z/z caron */
};

/* Base-letter fold for all of Latin Extended-A (U+0100..U+017F), indexed by
 * cp - 0x100. Used for code points without a glyph slot above. */
static const char latin_ext_a_fold[] =
	"AaAaAa" "CcCcCcCc" "DdDd" "EeEeEeEeEe" "GgGgGgGg" "HhHh"
	"IiIiIiIiIi" "Ii" "Jj" "Kkk" "LlLlLlLlLl" "NnNnNnnNn"
	"OoOoOoOo" "RrRrRr" "SsSsSsSs" "TtTtTt" "UuUuUuUuUuUu"
	"Ww" "YyY" "ZzZzZz" "s";

static uint8_t display_charset_map(uint32_t cp)
{
	if (cp >= 0xA0 && cp <= 0xFF) {
		return (uint8_t)cp;	/* native Latin-1 glyph */
	}
	if (cp >= 0x100 && cp <= 0x17F) {
		for (size_t i = 0; i < sizeof(latin2_slots) / sizeof(latin2_slots[0]); i++) {
			if (latin2_slots[i].cp == cp) {
				return latin2_slots[i].slot;
			}
		}
		return (uint8_t)latin_ext_a_fold[cp - 0x100];
	}
	switch (cp) {	/* Romanian uses comma-below variants */
	case 0x218: return 'S';
	case 0x219: return 's';
	case 0x21A: return 'T';
	case 0x21B: return 't';
	default:    return 0;	/* drop: emoji, other scripts, ... */
	}
}


#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
struct emoji_range {
	uint32_t first;
	uint32_t last;
};

#include "dm_emoji_data.inc"
#include "dm_emoji_unicode.inc"

const uint8_t *dm_emoji_bitmap(uint16_t index)
{
	return index < sizeof(emoji_bitmaps) / sizeof(emoji_bitmaps[0]) ?
		emoji_bitmaps[index] : NULL;
}

static int emoji_index(uint32_t cp)
{
	size_t first = 0;
	size_t end = sizeof(emoji_codes) / sizeof(emoji_codes[0]);
	while (first < end) {
		size_t mid = first + (end - first) / 2;
		if (cp == emoji_codes[mid]) {
			return (int)mid;
		}
		if (cp < emoji_codes[mid]) {
			end = mid;
		} else {
			first = mid + 1;
		}
	}
	return -1;
}

static bool is_emoji(uint32_t cp)
{
	size_t first = 0;
	size_t end = sizeof(emoji_ranges) / sizeof(emoji_ranges[0]);
	while (first < end) {
		size_t mid = first + (end - first) / 2;
		if (cp < emoji_ranges[mid].first) {
			end = mid;
		} else if (cp > emoji_ranges[mid].last) {
			first = mid + 1;
		} else {
			return true;
		}
	}
	return false;
}
#endif

/* A negative result distinguishes a stray leading byte from a broken sequence. */
static int decode_utf8(const char *src, uint32_t *cp)
{
	uint8_t lead = (uint8_t)src[0];
	int len;
	if (lead < 0x80) {
		*cp = lead;
		return lead ? 1 : 0;
	} else if ((lead & 0xE0) == 0xC0) {
		*cp = lead & 0x1F;
		len = 2;
	} else if ((lead & 0xF0) == 0xE0) {
		*cp = lead & 0x0F;
		len = 3;
	} else if ((lead & 0xF8) == 0xF0) {
		*cp = lead & 0x07;
		len = 4;
	} else {
		return -1;
	}
	for (int k = 1; k < len; k++) {
		uint8_t byte = (uint8_t)src[k];
		if ((byte & 0xC0) != 0x80) {
			return 0;
		}
		*cp = (*cp << 6) | (byte & 0x3F);
	}
	return len;
}

#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
static bool emoji_modifier(uint32_t cp)
{
	return cp == 0xFE0E || cp == 0xFE0F || (cp >= 0x1F3FB && cp <= 0x1F3FF);
}

static size_t skip_emoji_suffix(const char *text, bool *composed)
{
	const char *end = text;
	uint32_t cp;
	int len;
	while ((len = decode_utf8(end, &cp)) > 0) {
		if (emoji_modifier(cp)) {
			end += len;
		} else if (cp >= 0xE0020 && cp <= 0xE007F) {
			*composed = true;
			end += len;
		} else if (cp == 0x200D) {
			int next = decode_utf8(end + len, &cp);
			if (next <= 0 || !is_emoji(cp)) {
				break;
			}
			*composed = true;
			end += len + next;
		} else {
			break;
		}
	}
	return end - text;
}

static size_t keycap_suffix(const char *text)
{
	const char *end = text;
	if (strncmp(end, "\xef\xb8\x8f", 3) == 0) {
		end += 3;
	}
	return strncmp(end, "\xe2\x83\xa3", 3) == 0 ? end - text + 3 : 0;
}
#endif

static void utf8_convert(char *dst, const char *src, size_t dst_size, bool emoji, char fallback)
{
#ifndef CONFIG_ZEPHCORE_UI_EINK_STATUS
	emoji = false;
#endif
	size_t di = 0;
	size_t si = 0;

	if (dst_size == 0) {
		return;
	}
	while (src[si] && di < dst_size - 1) {
		uint8_t c = (uint8_t)src[si];
		if (c < 0x80) {
#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
			if (emoji && (c == '#' || c == '*' || (c >= '0' && c <= '9'))) {
				size_t suffix = keycap_suffix(src + si + 1);
				if (suffix) {
					si += 1 + suffix;
					continue;
				}
			}
#endif
			if (emoji && c == '\r') {
				if (src[si + 1] == '\n') {
					si++;
					continue;
				}
				c = fallback ? '\n' : ' ';
			} else if (emoji && (c == '\t' || (!fallback && c == '\n'))) {
				c = ' ';
			} else if (emoji && ((c < ' ' && c != '\n') || c == 0x7f)) {
				c = fallback;
			}
			if (c) {
				dst[di++] = (char)c;
			}
			si++;
			continue;
		}

		uint32_t cp;
		int len = decode_utf8(src + si, &cp);
		if (len < 0) {
			if (!emoji || fallback) {
				dst[di++] = fallback ? fallback : (char)c;
			}
			si++;
			continue;
		}
		if (!len || (emoji && ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) ||
				    (len == 4 && cp < 0x10000) || (cp >= 0xD800 && cp <= 0xDFFF) ||
				    cp > 0x10FFFF))) {
			if (!emoji || fallback) {
				dst[di++] = fallback ? fallback : (char)c;
			}
			si++;
			continue;
		}
		si += len;

#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
		if (emoji && (emoji_modifier(cp) || cp == 0x200D || cp == 0x20E3 ||
			   (cp >= 0xE0020 && cp <= 0xE007F))) {
			continue;
		}
		if (emoji && (cp > 0xFF || strncmp(src + si, "\xef\xb8\x8f", 3) == 0) &&
		    is_emoji(cp)) {
			bool composed = false;
			si += skip_emoji_suffix(src + si, &composed);
			int index = composed ? -1 : emoji_index(cp);
			if (index >= 0) {
				if (dst_size - di < 4) {
					break;
				}
				dst[di++] = DM_EMOJI_ESCAPE;
				dst[di++] = 0x40 | (index >> 6);
				dst[di++] = 0x40 | (index & 0x3f);
			}
			continue;
		}
#endif
		uint8_t out = display_charset_map(cp);
		if (out || fallback) {
			dst[di++] = out ? (char)out : fallback;
		}
	}
	dst[di] = '\0';
}

void utf8_to_display(char *dst, const char *src, size_t dst_size)
{
	utf8_convert(dst, src, dst_size, false, 0);
}

#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
void utf8_to_dm_display(char *dst, const char *src, size_t dst_size)
{
	utf8_convert(dst, src, dst_size, true, '?');
}
#endif

/* Names can be space-padded to game sort order. */
static void trim_name(char *dst)
{
	size_t start = 0;
	while (dst[start] == ' ') {
		start++;
	}
	if (start > 0) {
		memmove(dst, dst + start, strlen(dst + start) + 1);
	}
}

void utf8_to_latin1(char *dst, const char *src, size_t dst_size)
{
	if (dst_size) {
		utf8_to_display(dst, src, dst_size);
		trim_name(dst);
	}
}

#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
void utf8_to_eink_name(char *dst, const char *src, size_t dst_size)
{
	if (dst_size) {
		utf8_convert(dst, src, dst_size, true, 0);
		trim_name(dst);
	}
}
#endif

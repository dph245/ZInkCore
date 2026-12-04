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


enum dm_emoji_slot {
	MOOSE = 0x0F,
	SMILE,
	GRIN,
	LAUGH,
	WINK,
	LOVE,
	COOL,
	SAD,
	CRY,
	ANGRY,
	HEART,
	THUMBS_UP,
	THUMBS_DOWN,
	PRAY,
	FIRE,
	CHECK,
	PARTY,
};

#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
/* Original monochrome glyphs, one MSB-first row per byte. */
static const uint8_t emoji_bitmaps[][DM_EMOJI_HEIGHT] = {
	[MOOSE - MOOSE] = { 0xb4, 0xfc, 0x48, 0x78, 0x48, 0x78, 0x78, 0x30 },
	[SMILE - MOOSE] = { 0x78, 0x84, 0xb4, 0x84, 0xcc, 0xb4, 0x84, 0x78 },
	[GRIN - MOOSE] = { 0x78, 0x84, 0xb4, 0x84, 0xfc, 0xcc, 0xb4, 0x78 },
	[LAUGH - MOOSE] = { 0x78, 0x84, 0xcc, 0xb4, 0xfc, 0xcc, 0xb4, 0x78 },
	[WINK - MOOSE] = { 0x78, 0x84, 0xbc, 0x84, 0xcc, 0xb4, 0x84, 0x78 },
	[LOVE - MOOSE] = { 0x78, 0x84, 0xfc, 0xfc, 0x84, 0xcc, 0xb4, 0x78 },
	[COOL - MOOSE] = { 0x78, 0x84, 0xfc, 0xfc, 0x84, 0x9c, 0x84, 0x78 },
	[SAD - MOOSE] = { 0x78, 0x84, 0xb4, 0x84, 0xb4, 0xcc, 0x84, 0x78 },
	[CRY - MOOSE] = { 0x78, 0x84, 0xb4, 0xcc, 0xcc, 0xb4, 0xb4, 0x78 },
	[ANGRY - MOOSE] = { 0x78, 0xcc, 0xb4, 0x84, 0xb4, 0xcc, 0x84, 0x78 },
	[HEART - MOOSE] = { 0x00, 0x48, 0xfc, 0xfc, 0xfc, 0x78, 0x30, 0x00 },
	[THUMBS_UP - MOOSE] = { 0x20, 0x30, 0x30, 0x7c, 0xfc, 0xf8, 0xf8, 0x70 },
	[THUMBS_DOWN - MOOSE] = { 0x70, 0xf8, 0xf8, 0xfc, 0x7c, 0x30, 0x30, 0x20 },
	[PRAY - MOOSE] = { 0x30, 0x78, 0x78, 0x78, 0xfc, 0xfc, 0xcc, 0xcc },
	[FIRE - MOOSE] = { 0x20, 0x34, 0x74, 0xfc, 0xec, 0xcc, 0xdc, 0x78 },
	[CHECK - MOOSE] = { 0x00, 0x04, 0x0c, 0x98, 0xf0, 0x60, 0x00, 0x00 },
	[PARTY - MOOSE] = { 0x48, 0x10, 0xa4, 0x00, 0x28, 0x78, 0xf0, 0xc0 },
};

const uint8_t *dm_emoji_bitmap(uint8_t slot)
{
	if (slot < MOOSE || slot > PARTY) {
		return NULL;
	}
	return emoji_bitmaps[slot - MOOSE];
}
#endif

static uint8_t dm_emoji_slot(uint32_t cp)
{
	switch (cp) {
	case 0x263A:
	case 0x1F60A:
	case 0x1F642:
		return SMILE;
	case 0x1F600:
	case 0x1F601:
	case 0x1F603:
	case 0x1F604:
	case 0x1F606:
	case 0x1F605:
		return GRIN;
	case 0x1F602:
	case 0x1F923:
		return LAUGH;
	case 0x1F609:
		return WINK;
	case 0x1F60D:
		return LOVE;
	case 0x1F60E:
		return COOL;
	case 0x1F641:
	case 0x1F614:
		return SAD;
	case 0x1F622:
	case 0x1F62D:
		return CRY;
	case 0x1F620:
	case 0x1F621:
		return ANGRY;
	case 0x2764:
		return HEART;
	case 0x1F44D:
		return THUMBS_UP;
	case 0x1F44E:
		return THUMBS_DOWN;
	case 0x1F64F:
		return PRAY;
	case 0x1F525:
		return FIRE;
	case 0x2705:
	case 0x2714:
		return CHECK;
	case 0x1F389:
		return PARTY;
	case 0x1FACE:
		return MOOSE;
	default:
		return 0;
	}
}

static void utf8_convert(char *dst, const char *src, size_t dst_size, bool dm)
{
#ifndef CONFIG_ZEPHCORE_UI_EINK_STATUS
	dm = false;
#endif
	const char fallback = dm ? '?' : 0;
	size_t di = 0;
	size_t si = 0;

	if (dst_size == 0) {
		return;
	}
	while (src[si] && di < dst_size - 1) {
		uint8_t c = (uint8_t)src[si];
		uint32_t cp;
		int len;

		if (c < 0x80) {
			if (fallback && c == '\r') {
				if (src[si + 1] == '\n') {
					si++;
					continue;
				}
				c = '\n';
			} else if (fallback && c == '\t') {
				c = ' ';
			} else if (fallback && ((c < ' ' && c != '\n') || c == 0x7f)) {
				c = fallback;
			}
			dst[di++] = (char)c;
			si++;
			continue;
		} else if ((c & 0xE0) == 0xC0) {
			cp = c & 0x1F;
			len = 2;
		} else if ((c & 0xF0) == 0xE0) {
			cp = c & 0x0F;
			len = 3;
		} else if ((c & 0xF8) == 0xF0) {
			cp = c & 0x07;
			len = 4;
		} else {
			/* Not a UTF-8 lead byte: already display-encoded text
			 * (or junk) — pass through so a second sanitizing pass
			 * is harmless. */
			dst[di++] = fallback ? fallback : (char)c;
			si++;
			continue;
		}

		bool valid = true;
		for (int k = 1; k < len; k++) {
			if (((uint8_t)src[si + k] & 0xC0) != 0x80) {
				valid = false;
				break;
			}
			cp = (cp << 6) | ((uint8_t)src[si + k] & 0x3F);
		}
		if (dm && ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) ||
			   (len == 4 && cp < 0x10000) || (cp >= 0xD800 && cp <= 0xDFFF) ||
			   cp > 0x10FFFF)) {
			valid = false;
		}
		if (!valid) {
			dst[di++] = fallback ? fallback : (char)c;
			si++;
			continue;
		}
		si += len;

		if (dm && (cp == 0xFE0E || cp == 0xFE0F)) {
			continue;
		}
		if (dm && cp >= 0x1F3FB && cp <= 0x1F3FF && di > 0) {
			uint8_t prev = (uint8_t)dst[di - 1];
			if (prev == THUMBS_UP || prev == THUMBS_DOWN || prev == PRAY) {
				continue;
			}
		}

		uint8_t out = dm ? dm_emoji_slot(cp) : 0;
		if (!out) {
			out = display_charset_map(cp);
		}
		if (out || fallback) {
			dst[di++] = out ? (char)out : fallback;
		}
	}
	dst[di] = '\0';
}

void utf8_to_display(char *dst, const char *src, size_t dst_size)
{
	utf8_convert(dst, src, dst_size, false);
}

#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
void utf8_to_dm_display(char *dst, const char *src, size_t dst_size)
{
	utf8_convert(dst, src, dst_size, true);
}
#endif

/* Legacy entry point: transcode + trim leading spaces (names are sometimes
 * space-padded to game sort order). */
void utf8_to_latin1(char *dst, const char *src, size_t dst_size)
{
	utf8_to_display(dst, src, dst_size);

	size_t start = 0;
	while (dst[start] == ' ') {
		start++;
	}
	if (start > 0) {
		memmove(dst, dst + start, strlen(dst + start) + 1);
	}
}

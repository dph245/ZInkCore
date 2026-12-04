/* SPDX-License-Identifier: MIT */
#ifndef ZEPHCORE_DISPLAY_CHARSET_H
#define ZEPHCORE_DISPLAY_CHARSET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Convert UTF-8 text to the display charset for rendering.
 * Passes ASCII unchanged, converts Latin-1 (U+00A0-U+00FF) to its native
 * code points, maps 32 Latin-2 letters (Hungarian/Czech/Slovak/Polish/...)
 * into font slots 128-159, folds the rest of Latin Extended-A to base ASCII
 * letters, and strips everything else (emojis, CJK). Bytes that are not
 * valid UTF-8 pass through unchanged, so already-converted text survives a
 * second pass.
 */
void utf8_to_display(char *dst, const char *src, size_t dst_size);

/**
 * utf8_to_display() + leading-space trim (names are sometimes space-padded
 * to game sort order).
 */
void utf8_to_latin1(char *dst, const char *src, size_t dst_size);

/* E-paper emoji text uses the display charset plus three-byte emoji tokens. */
void utf8_to_dm_display(char *dst, const char *src, size_t dst_size);
void utf8_to_eink_name(char *dst, const char *src, size_t dst_size);
#define DM_EMOJI_ESCAPE 0x0E
#define DM_EMOJI_WIDTH 16
#define DM_EMOJI_HEIGHT 16
#define DM_EMOJI_BITMAP_SIZE (((DM_EMOJI_WIDTH + 7) / 8) * DM_EMOJI_HEIGHT)
const uint8_t *dm_emoji_bitmap(uint16_t index);

#ifdef __cplusplus
}
#endif

#endif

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

/* DM text uses one byte per cell, including the reserved emoji slots. */
void utf8_to_dm_display(char *dst, const char *src, size_t dst_size);
#define DM_EMOJI_WIDTH 6
#define DM_EMOJI_HEIGHT 8
const uint8_t *dm_emoji_bitmap(uint8_t slot);

#ifdef __cplusplus
}
#endif

#endif

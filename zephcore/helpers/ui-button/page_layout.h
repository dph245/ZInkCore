/* SPDX-License-Identifier: MIT */
#pragma once

#include "display.h"

static inline int ui_centered_rows_y(int top, int bottom, int rows, int pitch, int height)
{
	int space = bottom - top - ((rows - 1) * pitch + height);
	return top + (space > 0 ? space / 2 : 0);
}

static inline void ui_draw_centered(int y, const char *text)
{
	int x = ((int)mc_display_width() - mc_display_text_width(text)) / 2;
	mc_display_text(x > 0 ? x : 0, y, text, false);
}

static inline void ui_draw_content_line(int y, const char *text)
{
#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
	ui_draw_centered(y, text);
#else
	mc_display_text(0, y, text, false);
#endif
}

/* SPDX-License-Identifier: MIT */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

struct ui_state;

/* Draw the status home into the current framebuffer. */
void ui_eink_status_draw(const struct ui_state *state);

#ifdef __cplusplus
}
#endif

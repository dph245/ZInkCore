/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "led_gate.h"

enum charge_state { CHARGE_OFF, CHARGE_FULL, CHARGE_ACTIVE, CHARGE_UNKNOWN };

static inline enum charge_state charge_state_from_inputs(bool power, bool done, bool charging)
{
	if (!power) {
		return CHARGE_OFF;
	}
	if (done) {
		return CHARGE_FULL;
	}
	return charging ? CHARGE_ACTIVE : CHARGE_UNKNOWN;
}

static inline uint8_t charge_level(enum charge_state state, uint32_t elapsed_ms)
{
	switch (state) {
	case CHARGE_FULL:
		return 255;
	case CHARGE_ACTIVE: {
		uint32_t phase = elapsed_ms % 2000;
		return 4 + (phase < 1000 ? phase : 2000 - phase) * 251 / 1000;
	}
	case CHARGE_UNKNOWN:
		return elapsed_ms % 400 < 200 ? 255 : 0;
	default:
		return 0;
	}
}

static inline bool charge_dm_visible(enum charge_state state, bool pending, uint8_t hb)
{
	return pending && state != CHARGE_UNKNOWN && (hb == LEDS_HB_ALL || hb == LEDS_HB_UNREAD);
}

struct charge_frame {
	uint8_t level;
	uint16_t next_ms;
};

static inline struct charge_frame charge_frame_at(enum charge_state state, uint32_t elapsed, bool dm)
{
	struct charge_frame frame = { charge_level(state, elapsed), 0 };

	if (state == CHARGE_UNKNOWN) {
		frame.next_ms = 200 - elapsed % 200;
		return frame;
	}
	if (state == CHARGE_ACTIVE) {
		frame.next_ms = 20 - elapsed % 20;
	}
	if (dm) {
		/* Half a heartbeat after green, at the minimum of the two-second fade. */
		uint32_t phase = (elapsed % 4000 + 2000) % 4000;

		if (phase < 50 || (phase >= 200 && phase < 250)) {
			frame.level = state == CHARGE_FULL ? 0 : 255;
			frame.next_ms = (phase < 50 ? 50 : 250) - phase;
		} else if (state != CHARGE_ACTIVE) {
			frame.next_ms = (phase < 200 ? 200 : 4000) - phase;
		}
	}
	return frame;
}

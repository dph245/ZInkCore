/* SPDX-License-Identifier: MIT */
#ifndef ZEPHCORE_SCREEN_OFF_DURATION_H
#define ZEPHCORE_SCREEN_OFF_DURATION_H

#include <stdint.h>

static inline uint16_t ui_screen_off_next(uint16_t current)
{
	static const uint16_t choices[] = {5, 10, 20, 30, 60, 120, 300};

	for (unsigned int i = 0; i < sizeof(choices) / sizeof(choices[0]); i++) {
		if (choices[i] > current) {
			return choices[i];
		}
	}
	return choices[0];
}

#endif

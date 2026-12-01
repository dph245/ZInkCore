/* SPDX-License-Identifier: MIT */

#pragma once

#include <math.h>

/* Great-circle distance. Take coordinate differences in double before using
 * the single-precision trigonometry supported by the nRF52840 FPU. */
static inline double gpsDistanceMetres(double lat1, double lon1, double lat2, double lon2)
{
	const double radius = 6371000.0;
	const float deg_to_rad = 0.017453292f;
	float dlat = (float)(lat2 - lat1) * deg_to_rad;
	float dlon = (float)(lon2 - lon1) * deg_to_rad;
	float s1 = sinf(dlat / 2), s2 = sinf(dlon / 2);
	float a = s1 * s1 + cosf((float)lat1 * deg_to_rad) * cosf((float)lat2 * deg_to_rad) * s2 * s2;

	if (a > 1.0f) {
		a = 1.0f;
	} else if (a < 0.0f) {
		a = 0.0f;
	}
	return 2.0 * radius * (double)atan2f(sqrtf(a), sqrtf(1.0f - a));
}

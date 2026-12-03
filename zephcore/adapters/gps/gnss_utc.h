// SPDX-License-Identifier: MIT
#pragma once

#include <time.h>

static inline bool gnss_utc_is_valid(const struct tm &utc)
{
	if (utc.tm_year < 120 || utc.tm_year > 199 ||
	    utc.tm_mon < 0 || utc.tm_mon > 11 || utc.tm_mday < 1 ||
	    utc.tm_hour < 0 || utc.tm_hour > 23 ||
	    utc.tm_min < 0 || utc.tm_min > 59 ||
	    utc.tm_sec < 0 || utc.tm_sec > 60) {
		return false;
	}

	static constexpr int days_per_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	// Within 2020–2099, every fourth year is a leap year.
	const int leap_day = utc.tm_mon == 1 && utc.tm_year % 4 == 0;
	return utc.tm_mday <= days_per_month[utc.tm_mon] + leap_day;
}

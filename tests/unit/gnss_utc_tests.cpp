// SPDX-License-Identifier: MIT
#include "test.h"
#include "adapters/gps/gnss_utc.h"

static bool valid_utc(int year, int month, int day, int hour = 0, int minute = 0, int second = 0)
{
	struct tm utc = {};
	utc.tm_year = year - 1900;
	utc.tm_mon = month - 1;
	utc.tm_mday = day;
	utc.tm_hour = hour;
	utc.tm_min = minute;
	utc.tm_sec = second;
	return gnss_utc_is_valid(utc);
}

TEST(gnss_utc_calendar_limits, "UNIT-GNSS-UTC-001", "GNSS UTC accepts calendar dates from 2020 to 2099") {
	CHECK(!valid_utc(2019, 12, 31));
	CHECK(valid_utc(2020, 1, 1));
	CHECK(valid_utc(2099, 12, 31));
	CHECK(!valid_utc(2100, 1, 1));
	CHECK(!valid_utc(2026, 0, 1));
	CHECK(!valid_utc(2026, 13, 1));
	CHECK(!valid_utc(2026, 1, 0));
	CHECK(valid_utc(2026, 1, 31));
	CHECK(!valid_utc(2026, 1, 32));
	CHECK(valid_utc(2026, 4, 30));
	CHECK(!valid_utc(2026, 4, 31));
}

TEST(gnss_utc_february, "UNIT-GNSS-UTC-002", "GNSS UTC accepts February 29 only in leap years") {
	CHECK(valid_utc(2024, 2, 29));
	CHECK(!valid_utc(2024, 2, 30));
	CHECK(valid_utc(2025, 2, 28));
	CHECK(!valid_utc(2025, 2, 29));
	CHECK(valid_utc(2096, 2, 29));
}

TEST(gnss_utc_time_limits, "UNIT-GNSS-UTC-003", "GNSS UTC rejects out-of-range time fields and accepts a leap second") {
	CHECK(valid_utc(2026, 6, 30, 23, 59, 59));
	CHECK(valid_utc(2026, 6, 30, 23, 59, 60));
	CHECK(!valid_utc(2026, 6, 30, 24, 0, 0));
	CHECK(!valid_utc(2026, 6, 30, 23, 60, 0));
	CHECK(!valid_utc(2026, 6, 30, 23, 59, 61));
}

#include "test.h"
#include <charge_indicator.h>

TEST(charge_inputs, "UNIT-CHARGE-001", "External power gates both active-low status signals")
{
	for (int bits = 0; bits < 4; ++bits) {
		CHECK(charge_state_from_inputs(false, bits & 1, bits & 2) == CHARGE_OFF);
	}
	CHECK(charge_state_from_inputs(true, true, true) == CHARGE_FULL);
	CHECK(charge_state_from_inputs(true, true, false) == CHARGE_FULL);
	CHECK(charge_state_from_inputs(true, false, true) == CHARGE_ACTIVE);
	CHECK(charge_state_from_inputs(true, false, false) == CHARGE_UNKNOWN);
}

TEST(charge_patterns, "UNIT-CHARGE-002", "mups18 ramp and fault blink timings")
{
	for (unsigned t = 0; t < 2000; ++t) {
		CHECK(charge_level(CHARGE_OFF, t) == 0);
		CHECK(charge_level(CHARGE_FULL, t) == 255);
		CHECK(charge_level(CHARGE_UNKNOWN, t) == ((t / 200) % 2 ? 0 : 255));
		CHECK(charge_level(CHARGE_ACTIVE, t) == charge_level(CHARGE_ACTIVE, 2000 - t));
		CHECK(charge_level(CHARGE_ACTIVE, t) == charge_level(CHARGE_ACTIVE, 2000 + t));
	}
	CHECK(charge_level(CHARGE_ACTIVE, 0) == 4);
	CHECK(charge_level(CHARGE_ACTIVE, 500) == 129);
	CHECK(charge_level(CHARGE_ACTIVE, 1000) == 255);
}

TEST(charge_dm_gate, "UNIT-CHARGE-003", "Only reminder modes allow a pending DM and unknown status wins")
{
	for (int hb = 0; hb <= LEDS_HB_MAX; ++hb) {
		bool enabled = hb == LEDS_HB_ALL || hb == LEDS_HB_UNREAD;
		CHECK(charge_dm_visible(CHARGE_OFF, true, hb) == enabled);
		CHECK(charge_dm_visible(CHARGE_ACTIVE, true, hb) == enabled);
		CHECK(charge_dm_visible(CHARGE_FULL, true, hb) == enabled);
		CHECK(!charge_dm_visible(CHARGE_UNKNOWN, true, hb));
		CHECK(!charge_dm_visible(CHARGE_OFF, false, hb));
	}
}

TEST(charge_dm_frames, "UNIT-CHARGE-004", "Red starts two seconds after green, inverted when full")
{
	for (auto state : {CHARGE_OFF, CHARGE_FULL, CHARGE_ACTIVE, CHARGE_UNKNOWN}) {
		for (unsigned t = 0; t < 8000; ++t) {
			auto base = charge_frame_at(state, t, false);
			CHECK(base.level == charge_level(state, t));
			if (state == CHARGE_OFF || state == CHARGE_FULL) {
				CHECK(base.next_ms == 0);
			}
			auto frame = charge_frame_at(state, t, true);
			unsigned phase = t % 4000;
			bool pulse = (phase >= 2000 && phase < 2050) || (phase >= 2200 && phase < 2250);
			if (pulse && state != CHARGE_UNKNOWN) {
				CHECK(frame.level == (state == CHARGE_FULL ? 0 : 255));
			} else {
				CHECK(frame.level == base.level);
			}
			CHECK(frame.next_ms > 0);
			if (state == CHARGE_UNKNOWN) {
				CHECK(frame.next_ms == 200 - t % 200);
			} else {
				unsigned edge = phase < 2000 ? 2000 : phase < 2050 ? 2050 : phase < 2200 ? 2200 : phase < 2250 ? 2250 : 6000;
				CHECK(frame.next_ms <= edge - phase);
				if (state != CHARGE_ACTIVE) {
					CHECK(frame.next_ms == edge - phase);
				}
			}
		}
	}
}

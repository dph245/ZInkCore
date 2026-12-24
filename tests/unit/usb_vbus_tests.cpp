// SPDX-License-Identifier: MIT
#include "test.h"
#include <adapters/usb/UsbVbus.h>

TEST(usb_cable, "UNIT-VBUS-001", "Battery boot, repeated edges, replug and terminal DFU detach") {
	UsbVbus bus;
	int calls = 0;
	auto change = [&](bool on) { calls = calls * 10 + (on ? 1 : 2); return 0; };
	CHECK(bus.start(true, false, change) == 0 && calls == 0);
	CHECK(bus.update(true, change) == 0);
	CHECK(bus.update(true, change) == 0 && calls == 1);
	CHECK(bus.update(false, change) == 0);
	CHECK(bus.update(false, change) == 0 && calls == 12);
	CHECK(bus.update(true, change) == 0 && calls == 121);
	CHECK(bus.detach(change) == 0);
	CHECK(bus.update(true, change) == 0 && calls == 1212);
}

TEST(usb_boot, "UNIT-VBUS-002", "Boot with a cable or a controller without detection") {
	for (int detect = 0; detect <= 1; ++detect) {
		UsbVbus bus;
		int calls = 0;
		auto change = [&](bool on) { calls += on ? 1 : 10; return 0; };
		CHECK(bus.start(detect, detect, change) == 0 && calls == 1);
		CHECK(bus.update(true, change) == 0 && calls == 1);
		CHECK(bus.update(false, change) == 0 && calls == (detect ? 11 : 1));
		CHECK(bus.detach(change) == 0 && calls == 11);
	}
}

TEST(usb_errors, "UNIT-VBUS-003", "Report errors and synchronize with the USB stack") {
	UsbVbus bus;
	int calls = 0;
	auto fail = [&](bool) { ++calls; return -EIO; };
	auto ok = [&](bool) { ++calls; return 0; };
	CHECK(bus.start(true, true, fail) == -EIO && calls == 1);
	CHECK(bus.update(true, ok) == 0 && calls == 2);
	CHECK(bus.update(false, fail) == -EIO && calls == 3);
	CHECK(bus.update(false, fail) == 0 && calls == 3);
	CHECK(bus.update(true, ok) == 0 && calls == 4);
	auto already = [&](bool) { ++calls; return -EALREADY; };
	CHECK(bus.update(false, already) == 0 && calls == 5);
	CHECK(bus.update(true, already) == 0 && calls == 6);
	CHECK(bus.update(true, ok) == 0 && calls == 6);
}

TEST(usb_replug, "UNIT-VBUS-004", "Replug enables USB immediately after a disable error") {
	UsbVbus bus;
	int enables = 0;
	auto change = [&](bool on) {
		if (!on) return -EIO;
		++enables;
		return 0;
	};
	CHECK(bus.start(true, true, change) == 0 && enables == 1);
	CHECK(bus.update(false, change) == -EIO);
	CHECK(bus.update(true, change) == 0 && enables == 2);
	CHECK(bus.update(true, change) == 0 && enables == 2);
}

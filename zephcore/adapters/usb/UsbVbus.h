// SPDX-License-Identifier: MIT
#pragma once

#include <errno.h>

// Serialized by the CDC adapter. Detach must also block queued cable events.
class UsbVbus {
	bool watching = false;
	bool enabled = false;

	template<class Switch>
	int apply(bool on, Switch set_enabled) {
		if (enabled == on) return 0;
		int rc = set_enabled(on);
		if (rc && rc != -EALREADY) {
			// Zephyr clears enabled even when the controller fails to disable.
			enabled = false;
			return rc;
		}
		enabled = on;
		return 0;
	}

public:
	template<class Switch>
	int start(bool can_detect, bool present, Switch set_enabled) {
		watching = can_detect;
		return apply(!can_detect || present, set_enabled);
	}

	template<class Switch>
	int update(bool present, Switch set_enabled) {
		return watching ? apply(present, set_enabled) : 0;
	}

	template<class Switch>
	int detach(Switch set_enabled) {
		watching = false;
		return apply(false, set_enabled);
	}
};

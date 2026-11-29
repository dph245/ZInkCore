/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdio.h>
#include <string.h>

static constexpr char BLE_SCAN_NAME_PREFIX[] = "MeshCore-ZInkCore";
static constexpr size_t BLE_SCAN_NAME_SIZE = 29;
static constexpr size_t BLE_SHORT_NAME_MAX = BLE_SCAN_NAME_SIZE - sizeof(BLE_SCAN_NAME_PREFIX) - 1;

static inline bool validBleShortName(const char *name)
{
	const size_t len = strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-");
	return len > 0 && len <= BLE_SHORT_NAME_MAX && name[len] == '\0';
}

static inline void formatBleScanName(char (&out)[BLE_SCAN_NAME_SIZE],
				     const char *gap_suffix, const char *short_name)
{
	if (short_name[0]) {
		snprintf(out, sizeof(out), "%s-%.*s", BLE_SCAN_NAME_PREFIX,
			 (int)BLE_SHORT_NAME_MAX, short_name);
	} else {
		snprintf(out, sizeof(out), "%s%.*s", BLE_SCAN_NAME_PREFIX,
			 (int)(BLE_SHORT_NAME_MAX + 1), gap_suffix);
	}
}

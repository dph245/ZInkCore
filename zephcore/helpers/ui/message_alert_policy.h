/* SPDX-License-Identifier: MIT */
#ifndef ZINKCORE_MESSAGE_ALERT_POLICY_H
#define ZINKCORE_MESSAGE_ALERT_POLICY_H

#include <stdbool.h>

enum {
	DM_ALERT = 1u << 0,
	GROUP_ALERT = 1u << 1,
};

static inline unsigned ui_offline_message_alert(bool group, bool client_connected)
{
	return client_connected ? 0 : (group ? GROUP_ALERT : DM_ALERT);
}

static inline unsigned ui_message_alert_mask(bool dm_only)
{
	return dm_only ? DM_ALERT : DM_ALERT | GROUP_ALERT;
}

#endif

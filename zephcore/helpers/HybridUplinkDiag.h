/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum uplink_query { DIAG_NONE, DIAG_STATUS, DIAG_IP, DIAG_WIFI_STATS, DIAG_MQTT_STATS, DIAG_LAST };

static inline enum uplink_query uplink_query_parse(const char *command)
{
	if (!strcmp(command, "get wifi.status")) return DIAG_STATUS;
	if (!strcmp(command, "get wifi.ip")) return DIAG_IP;
	if (!strcmp(command, "get wifi.stats")) return DIAG_WIFI_STATS;
	if (!strcmp(command, "get mqtt.stats")) return DIAG_MQTT_STATS;
	if (!strcmp(command, "get mqtt.last")) return DIAG_LAST;
	return DIAG_NONE;
}

struct wifi_history {
	uint32_t drops, recoveries, binds;
	int reason;
	bool pending;
};

static inline void wifi_diag_lost(struct wifi_history *h, int reason)
{
	h->drops++;
	h->reason = reason;
	h->pending = true;
}

static inline void wifi_diag_bound(struct wifi_history *h)
{
	h->binds++;
	if (h->pending) {
		h->recoveries++;
		h->pending = false;
	}
}

struct mqtt_history {
	uint32_t attempts;
	const char *phase, *error;
	int code;
	int64_t retry_at, connected_at, published_at;
};

static inline unsigned diag_wait(int64_t deadline, int64_t now)
{
	return deadline > now ? (unsigned)((deadline - now + 999) / 1000) : 0;
}

static inline void mqtt_diag_format(const struct mqtt_history *h, bool last,
				    int64_t now, char *out, size_t size)
{
	if (last) {
		snprintf(out, size, "> uptime=%us conn=%d pub=%d (uptime s, -1=never)",
			 (unsigned)(now / 1000), h->connected_at ? (int)(h->connected_at / 1000) : -1,
			 h->published_at ? (int)(h->published_at / 1000) : -1);
	} else {
		snprintf(out, size, "> tries=%u phase=%s err=%s:%d wait=%us",
			 (unsigned)h->attempts, h->phase ? h->phase : "idle",
			 h->error ? h->error : "none", h->code, diag_wait(h->retry_at, now));
	}
}

#ifdef __cplusplus
extern "C" {
#endif
void wifi_diag_reply(enum uplink_query key, char *out, size_t size);
void mqtt_diag_reply(bool last, char *out, size_t size);
#ifdef __cplusplus
}
#endif

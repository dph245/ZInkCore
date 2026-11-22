/* SPDX-License-Identifier: MIT */

#pragma once

#include <helpers/AdvertDataHelpers.h>
#include <mesh/Packet.h>

struct AdvertPath {
	uint8_t pubkey_prefix[7];
	uint8_t path_len;
	char name[32];
	uint32_t recv_timestamp;
	uint8_t path[MAX_PATH_SIZE];
#ifdef CONFIG_ZEPHCORE_UI_EINK_STATUS
	bool direct_repeater;
#endif
};

inline bool isDirectRepeaterAdvert(const mesh::Packet &packet, uint8_t type, bool imported)
{
	if (type != ADV_TYPE_REPEATER || imported || !mesh::Packet::isValidPathLen(packet.path_len) ||
	    packet.getPathHashCount() != 0) {
		return false;
	}

	// A transport-direct advert can be a shared contact's advert.
	return packet.getRouteType() == ROUTE_TYPE_DIRECT ||
	       (packet.isRouteFlood() &&
		(!packet.hasTransportCodes() || packet.transport_codes[0] || packet.transport_codes[1]));
}

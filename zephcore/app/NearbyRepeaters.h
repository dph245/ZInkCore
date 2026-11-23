/* SPDX-License-Identifier: MIT */

#pragma once

#include <helpers/AdvertDataHelpers.h>
#include <helpers/ContactInfo.h>
#include <mesh/Utils.h>
#include <stdio.h>
#include <string.h>

struct NearbyHop {
	const uint8_t *prefix;
	uint8_t size;
	unsigned int matches = 0;
	bool repeater = false;
	uint8_t pubkey[PUB_KEY_SIZE] = {};
	char name[32] = {};

	static const uint8_t *lastFloodHop(const mesh::Packet &packet)
	{
		if (!packet.isRouteFlood() || packet.getPayloadType() == PAYLOAD_TYPE_TRACE ||
		    !mesh::Packet::isValidPathLen(packet.path_len) || !packet.getPathHashCount()) {
			return nullptr;
		}
		return packet.path + packet.getPathByteLen() - packet.getPathHashSize();
	}

	void consider(const ContactInfo &contact)
	{
		if (contact.type == ADV_TYPE_NONE || memcmp(prefix, contact.id.pub_key, size) != 0) {
			return;
		}
		++matches;
		if (matches == 1 && contact.type == ADV_TYPE_REPEATER) {
			repeater = true;
			memcpy(pubkey, contact.id.pub_key, sizeof(pubkey));
			memcpy(name, contact.name, sizeof(name));
			name[sizeof(name) - 1] = '\0';
		}
	}
};

class NearbyRepeaters {
public:
	static constexpr unsigned int capacity = 16;
	static constexpr int64_t lifetime_ms = 30000;

	struct Entry {
		int64_t heard_ms;
		uint8_t pubkey[PUB_KEY_SIZE];
		uint8_t key_size;
		char name[32];
		char qualifier[sizeof(" (4294967295?)")];
		int16_t rssi;
		int8_t snr;
	};

	void heardAdvert(const uint8_t *pubkey, const char *name, int16_t rssi, int8_t snr, int64_t now)
	{
		heard(pubkey, PUB_KEY_SIZE, name, "", rssi, snr, now);
	}

	void heardHop(const NearbyHop &hop, int16_t rssi, int8_t snr, int64_t now)
	{
		char hash[7];
		mesh::Utils::toHex(hash, hop.prefix, hop.size);
		char qualifier[sizeof(Entry::qualifier)] = "";
		bool known = hop.matches == 1 && hop.repeater;
		const char *name = hash;
		if (hop.matches > 1) {
			snprintf(qualifier, sizeof(qualifier), " (%u?)", hop.matches);
		} else if (known && hop.name[strspn(hop.name, " \t\r\n")]) {
			name = hop.name;
			if (hop.size == 1) {
				snprintf(qualifier, sizeof(qualifier), " (%.2s?)", hash);
			}
		} else if (hop.size == 1) {
			strcpy(qualifier, "?");
		}

		if (known && hop.size > 1) {
			heard(hop.pubkey, PUB_KEY_SIZE, name, qualifier, rssi, snr, now);
		} else {
			heard(hop.prefix, hop.size, name, qualifier, rssi, snr, now);
		}
	}

	bool expire(int64_t now)
	{
		unsigned int before = _count;
		while (_count && nextExpiry() <= now) {
			--_count;
		}
		return _count != before;
	}

	int64_t nextExpiry() const { return _count ? _entries[_count - 1].heard_ms + lifetime_ms : 0; }
	const Entry *entries() const { return _entries; }
	unsigned int count() const { return _count; }

private:
	void heard(const uint8_t *key, uint8_t key_size, const char *name, const char *qualifier,
		   int16_t rssi, int8_t snr, int64_t now)
	{
		unsigned int index = 0;
		while (index < _count && (_entries[index].key_size != key_size ||
					  memcmp(_entries[index].pubkey, key, key_size) != 0)) {
			++index;
		}
		if (index == _count) {
			if (_count < capacity) {
				++_count;
			} else {
				--index;
			}
		}
		memmove(&_entries[1], &_entries[0], index * sizeof(Entry));
		_entries[0].heard_ms = now;
		memcpy(_entries[0].pubkey, key, key_size);
		_entries[0].key_size = key_size;
		snprintf(_entries[0].name, sizeof(Entry::name), "%s", name);
		strcpy(_entries[0].qualifier, qualifier);
		_entries[0].rssi = rssi;
		_entries[0].snr = snr;
	}

	Entry _entries[capacity];
	unsigned int _count = 0;
};

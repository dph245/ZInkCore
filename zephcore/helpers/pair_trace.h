// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Local-only diagnostic. Serialized by gps_mutex. Capture before decoding
// PAIR fields, including malformed checksums and unsolicited boot messages.
class PairTrace {
	static constexpr unsigned Slots = 16, Events = 48, Chunk = 104;
	struct Sample {
		char text[256];
		unsigned serial;
	};
	struct Event {
		uint32_t ms;
		unsigned serial; // RX sample number, zero for TX
		char label[12];
	};
	struct Count { unsigned id, hits; };
	Sample samples[Slots] = {};
	Event events[Events] = {};
	Count counts[32] = {};
	unsigned next = 0, stored = 0, serial = 0, dropped = 0;
	unsigned head = 0, used = 0, kinds = 0, excess = 0, unknown = 0;

	void record(uint32_t now, unsigned number, const char *label, unsigned len) {
		Event &e = events[head];
		e.ms = now;
		e.serial = number;
		memcpy(e.label, label, len);
		e.label[len] = 0;
		head = (head + 1) % Events;
		if (used < Events) ++used;
	}

	static bool index(const char *&p, unsigned &n) {
		if (*p < '0' || *p > '9') return false;
		n = 0;
		while (*p >= '0' && *p <= '9') {
			n = 10 * n + (*p++ - '0');
			if (n > 99) return false;
		}
		return true;
	}

public:
	void discard() { ++dropped; }

	void receive(const char *line, unsigned len, uint32_t now) {
		if (len < 5 || memcmp(line, "$PAIR", 5)) return;
		if (len >= sizeof(samples[0].text)) { discard(); return; }
		Sample &s = samples[next];
		memcpy(s.text, line, len);
		s.text[len] = 0;
		if (!++serial) ++serial;
		s.serial = serial;
		next = (next + 1) % Slots;
		if (stored < Slots) ++stored;
		const char *id = line + 5;
		if (len < 8 || strspn(s.text + 5, "0123456789") != 3) {
			++unknown;
			record(now, serial, "???", 3);
			return;
		}
		record(now, serial, id, 3);
		unsigned number = 100 * (id[0] - '0') + 10 * (id[1] - '0') + id[2] - '0';
		unsigned i = 0;
		while (i < kinds && counts[i].id != number) ++i;
		if (i == kinds) {
			if (kinds == 32) { ++excess; return; }
			counts[kinds++].id = number;
		}
		++counts[i].hits;
	}

	void transmit(const uint8_t *data, size_t size, uint32_t now) {
		if (size < 8 || memcmp(data, "$PAIR", 5)) return;
		unsigned n = 0;
		while (n < size - 5 && n < sizeof(events[0].label) - 1 && data[5+n] != '*') ++n;
		record(now, 0, reinterpret_cast<const char *>(data + 5), n);
	}

	bool command(const char *cmd, char *out, size_t cap) const {
		if (strncmp(cmd, "gps pair ", 9)) return false;
		const char *p = cmd + 9;
		unsigned slot = 0, page = 0;
		if (!strcmp(p, "raw")) {
			snprintf(out, cap, "> stored:%u total:%u dropped:%u unknown:%u excess:%u",
				 stored, serial, dropped, unknown, excess);
			return true;
		}
		if (!strncmp(p, "raw ", 4)) {
			p += 4;
			if (!index(p, slot) || slot >= Slots) return false;
			if (*p == ' ' && !index(++p, page)) return false;
			if (*p) return false;
			if (slot >= stored) {
				snprintf(out, cap, "> empty");
				return true;
			}
			const Sample &s = samples[(next + Slots - 1 - slot) % Slots];
			unsigned length = strlen(s.text);
			unsigned pages = (length + Chunk - 1) / Chunk;
			if (page >= pages) snprintf(out, cap, "Error, invalid page");
			else snprintf(out, cap, "> rx:%u p:%u/%u len:%u %.*s", s.serial, page,
				      pages, length, int(Chunk), s.text + page * Chunk);
			return true;
		}
		bool ids = !strncmp(p, "ids", 3);
		if (!ids && strncmp(p, "trace", 5)) return false;
		p += ids ? 3 : 5;
		if (*p == ' ' && !index(++p, page)) return false;
		if (*p) return false;
		unsigned per = ids ? 7 : 4;
		unsigned count = ids ? kinds : used;
		unsigned pages = (count + per - 1) / per;
		if (!count) snprintf(out, cap, "> empty");
		else if (page >= pages) snprintf(out, cap, "Error, invalid page");
		else {
			size_t n = snprintf(out, cap, "> p:%u/%u", page, pages);
			for (unsigned i = page * per; i < count && i < (page+1)*per && n < cap; ++i) {
				if (ids) {
					n += snprintf(out+n, cap-n, " %03u:%u", counts[i].id, counts[i].hits);
				} else {
					const Event &e = events[(head + Events - 1 - i) % Events];
					if (e.serial) n += snprintf(out+n, cap-n, " %u:R%u/%s",
								    unsigned(e.ms), e.serial, e.label);
					else n += snprintf(out+n, cap-n, " %u:T%s", unsigned(e.ms), e.label);
				}
			}
		}
		return true;
	}
};

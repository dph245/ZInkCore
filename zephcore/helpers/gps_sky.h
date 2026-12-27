// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

// The GPS manager serializes updates and CLI reads with gps_mutex.
// A GSV burst replaces one talker group (GP includes SBAS). Ages are
// frozen with the rows, so a client can fetch coherent pages across fixes.
class GpsSky {
public:
	struct Satellite {
		uint16_t azimuth;
		char system;
		uint8_t prn, elevation, signal; // 255 = missing, distinct from zero
	};

	static constexpr unsigned Limit = 64;
	static constexpr unsigned PerPage = 4;
	static constexpr int64_t Lifetime = 30000;

	void wake() {
		count = 0;
		overflow = 0;
		qualityAt = -1;
	}

	void quality(int64_t now, unsigned fix, unsigned used, unsigned hdop, int32_t altitude) {
		qualityAt = now;
		fixQuality = fix;
		satCount = used;
		hdopMilli = hdop;
		altitudeMm = altitude;
	}

	// Update one system at a time without retaining a driver-owned pointer.
	void begin(char system, int64_t now) {
		unsigned g = group(system);
		unsigned keep = 0;
		for (unsigned i = 0; i < count; ++i) {
			unsigned old = group(rows[i].system);
			if (old != g && now - seen[old] < Lifetime) rows[keep++] = rows[i];
		}
		count = keep;
		seen[g] = now;
		overflow &= ~(1u << g);
	}

	void add(Satellite sat) {
		if (count < Limit) rows[count++] = sat;
		else overflow |= 1u << group(sat.system);
	}

	bool command(const char *cmd, const char *state, int64_t now, char *out, size_t cap) {
		if (!strcmp(cmd, "gps quality")) {
			if (qualityAt < 0 || now - qualityAt >= Lifetime) {
				snprintf(out, cap, "> state:%s q:-", state);
			} else if (!fixQuality) {
				snprintf(out, cap, "> state:%s age:%u q:0", state, unsigned(now - qualityAt));
			} else {
				snprintf(out, cap, "> state:%s age:%u q:%u used:%u hdop_milli:%u alt_mm:%ld",
					 state, unsigned(now - qualityAt), fixQuality, satCount,
					 hdopMilli, (long)altitudeMm);
			}
			return true;
		}
		if (!strcmp(cmd, "gps sky")) {
			if (++id == 0) ++id;
			captured = now;
			total = 0;
			bool clipped = false;
			for (unsigned g = 0; g < 6; ++g) {
				if ((overflow & (1u << g)) && now - seen[g] < Lifetime) clipped = true;
			}
			for (unsigned i = 0; i < count; ++i) {
				int64_t age = now - seen[group(rows[i].system)];
				if (age < Lifetime) frozen[total++] = {rows[i], uint16_t(age)};
			}
			snprintf(out, cap, "> sky:1 id:%u n:%u pages:%u state:%s clipped:%u",
				 id, total, pages(), state, unsigned(clipped));
			return true;
		}
		if (strncmp(cmd, "gps sky ", 8)) return false;
		const char *p = cmd + 8;
		unsigned requested, page;
		if (!decimal(p, requested) || *p != ' ' || !decimal(++p, page) || *p) {
			snprintf(out, cap, "Error, gps sky <id> <page>");
		} else if (!id || requested != id || now - captured >= Lifetime) {
			snprintf(out, cap, "Error, stale sky");
		} else if (page >= pages()) {
			snprintf(out, cap, "Error, invalid page");
		} else {
			size_t n = snprintf(out, cap, "> id:%u p:%u/%u", id, page, pages());
			for (unsigned i = page * PerPage; i < total && i < (page + 1) * PerPage && n < cap; ++i) {
				const Satellite &s = frozen[i].sat;
				n += snprintf(out + n, cap - n, " %c%u,%u,%u,%u,%u", s.system,
					      unsigned(s.prn), unsigned(s.azimuth), unsigned(s.elevation),
					      unsigned(s.signal), unsigned(frozen[i].age));
			}
			if (n >= cap) snprintf(out, cap, "Error, short buffer");
		}
		return true;
	}

private:
	static unsigned group(char c) {
		switch (c) {
		case 'G': case 'S': return 0;
		case 'R': return 1;
		case 'E': return 2;
		case 'B': return 3;
		case 'Q': return 4;
		default: return 5;
		}
	}
	static bool decimal(const char *&p, unsigned &value) {
		if (*p < '0' || *p > '9') return false;
		value = 0;
		while (*p >= '0' && *p <= '9') {
			unsigned digit = *p++ - '0';
			if (value > (UINT32_MAX - digit) / 10) return false;
			value = value * 10 + digit;
		}
		return true;
	}
	unsigned pages() const { return (total + PerPage - 1) / PerPage; }

	Satellite rows[Limit];
	struct Row { Satellite sat; uint16_t age; } frozen[Limit];
	int64_t seen[6] = {}, captured = 0, qualityAt = -1;
	unsigned id = 0, total = 0, count = 0, overflow = 0;
	unsigned fixQuality = 0, satCount = 0, hdopMilli = 0;
	int32_t altitudeMm = 0;
};

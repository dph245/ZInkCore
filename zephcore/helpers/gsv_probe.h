// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// One T1000-E receiver. Caller serializes the GNSS worker and local CLI.
// Keep only complete printable GSV lines, without CR/LF, in volatile memory.
class GsvProbe {
	static constexpr unsigned Slots = 6;
	char line[116] = {};
	char samples[Slots][sizeof(line)] = {};
	char talkers[12][3] = {};
	unsigned len = 0, ids = 0, next = 0, stored = 0;
	unsigned raw = 0, longLines = 0, badChecksum = 0, noChecksum = 0;
	unsigned matched = 0, header = 0, empty = 0, sequence = 0, fields = 0, capacity = 0;
	unsigned published = 0, callbacks = 0, accepted = 0, incomplete = 0;
	int64_t pending = -1;
	bool skip = true;

	static int hex(char c) {
		if (c >= '0' && c <= '9') return c - '0';
		if (c >= 'A' && c <= 'F') return c - 'A' + 10;
		if (c >= 'a' && c <= 'f') return c - 'a' + 10;
		return -1;
	}

#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
	struct Entry {
		uint32_t ms;
		unsigned number;
		char reason;
		char text[116];
	};
	Entry faults[8] = {};
	unsigned faultCount = 0, cycle = 0;
	uint32_t stamp = 0;
	unsigned expected = 1, total = 0;
	char system[3] = {};

	void fault(char why, const char *text, uint32_t ms) {
		Entry &e = faults[faultCount++ % 8];
		e.ms = ms;
		e.number = cycle;
		e.reason = why;
		snprintf(e.text, sizeof(e.text), "%s", text);
	}

	// Independent wire observation. A chat chunk can contain multiple
	// sentences, so never attribute a matcher error to the last raw line.
	void observe(bool valid) {
		if (!valid) {
			fault('X', line, stamp);
			return;
		}
		if (len < 13 || line[8] != ',' || line[10] != ',' ||
		    line[7] < '1' || line[7] > '9' || line[9] < '1' || line[9] > line[7]) {
			fault('H', line, stamp);
			return;
		}
		if (line[11] == '0' && (line[12] == ',' || line[12] == '*' ||
		    (line[12] == '0' && (line[13] == ',' || line[13] == '*')))) return;
		unsigned part = line[9] - '0', count = line[7] - '0';
		if (part != expected || (expected > 1 &&
		    (memcmp(system, line + 1, 2) || total != count))) {
			char msg[96];
			snprintf(msg, sizeof(msg), "expected:%s%u/%u got:%.2s%u/%u",
				 system, expected, total, line + 1, part, count);
			fault('Q', msg, stamp);
		}
		memcpy(system, line + 1, 2);
		total = count;
		expected = part == count ? 1 : part + 1;
	}

public:
	void wake() {
		++cycle;
		skip = true;
		expected = 1;
		total = 0;
		system[0] = 0;
	}
private:
#endif
	void complete() {
		if (len < 7) return;
		line[len] = 0;
		++raw;
		unsigned i = 0;
		while (i < ids && memcmp(talkers[i], line + 1, 2)) ++i;
		if (i == ids && ids < 12) memcpy(talkers[ids++], line + 1, 2);
		const char *star = strchr(line, '*');
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		unsigned prior = badChecksum;
#endif
		if (!star) ++noChecksum;
		else {
			int sum = 0;
			for (const char *p = line + 1; p < star; ++p) sum ^= *p;
			if (star != line + len - 3 || hex(star[1]) != sum / 16 ||
			    hex(star[2]) != sum % 16) ++badChecksum;
		}
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		observe(star && prior == badChecksum);
#endif
		memcpy(samples[next], line, len + 1);
		next = (next + 1) % Slots;
		if (stored < Slots) ++stored;
	}

	void expire(int64_t now) {
		if (pending >= 0 && now - pending >= 3000) {
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
			fault('T', "pending >= 3000ms", uint32_t(now));
#endif
			++incomplete;
			pending = -1;
		}
	}

public:
	void feed(const uint8_t *bytes, size_t size, uint32_t now = 0) {
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		stamp = now;
#else
		(void)now;
#endif
		for (size_t i = 0; i < size; ++i) {
			char c = char(bytes[i]);
			if (c == '$') { len = 0; skip = false; }
			if (skip) continue;
			if (c == '\r' || c == '\n') {
				complete();
				skip = true;
				continue;
			}
			if (c < 32 || c > 126) { skip = true; continue; }
			if (len == sizeof(line) - 1) { ++longLines; skip = true; continue; }
			line[len++] = c;
			if (len == 7 && memcmp(line + 3, "GSV,", 4)) skip = true;
		}
	}

	// Diagnostic events only. Never change Zephyr's matcher state.
	void event(char code, int64_t now) {
		expire(now);
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		if (code && strchr("HSFBL", code)) fault(code, "matcher", uint32_t(now));
#endif
		switch (code) {
		case 'M': ++matched; return;
		case 'H': ++header; return;
		case 'Z': ++empty; return;
		case 'S': ++sequence; break;
		case 'F': ++fields; break;
		case 'B': ++capacity; break;
		case 'L': ++incomplete; pending = -1; return;
		case 'W': pending = now; return;
		case 'P': ++published; pending = -1; return;
		case 'C': ++callbacks; return;
		case 'A': ++accepted; return;
		default: return;
		}
		if (pending >= 0) ++incomplete;
		pending = -1;
	}

	bool command(const char *cmd, int64_t now, char *out, size_t cap) {
		if (strncmp(cmd, "gps gsv", 7)) return false;
		expire(now);
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		if (!strcmp(cmd, "gps gsv log")) {
			snprintf(out, cap, "> cycle:%u total:%u stored:%u", cycle, faultCount,
				 faultCount < 8 ? faultCount : 8);
			return true;
		}
		if (!strncmp(cmd, "gps gsv log ", 12) && cmd[12] >= '0' && cmd[12] <= '7' && !cmd[13]) {
			unsigned n = cmd[12] - '0';
			if (n >= faultCount) snprintf(out, cap, "> empty");
			else {
				const Entry &e = faults[(faultCount - 1 - n) % 8];
				snprintf(out, cap, "> c:%u %u %c %s", e.number, e.ms, e.reason, e.text);
			}
			return true;
		}
#endif
		if (!cmd[7]) {
			snprintf(out, cap, "> rx:%u match:%u pub:%u cb:%u sky:%u partial:%u open:%u",
				 raw, matched, published, callbacks, accepted, incomplete, unsigned(pending >= 0));
		} else if (!strcmp(cmd, "gps gsv errors")) {
			snprintf(out, cap, "> hdr:%u seq:%u sv:%u full:%u zero:%u bad:%u none:%u long:%u",
				 header, sequence, fields, capacity, empty, badChecksum, noChecksum, longLines);
		} else if (!strcmp(cmd, "gps gsv ids")) {
			size_t n = snprintf(out, cap, "> samples:%u ids:", stored);
			for (unsigned i = 0; i < ids && n < cap; ++i)
				n += snprintf(out + n, cap - n, "%s%s", i ? "," : "", talkers[i]);
		} else if (cmd[7] == ' ' && cmd[8] >= '0' && cmd[8] <= '5' && !cmd[9]) {
			unsigned index = cmd[8] - '0';
			snprintf(out, cap, "> %s", index < stored ?
				 samples[(next + Slots - 1 - index) % Slots] : "empty");
		} else return false;
		return true;
	}
};

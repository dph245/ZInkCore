// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
#include "pair_trace.h"
#endif

// AG3335 volatile GSV output experiment. All state protected by gps_mutex.
// Only the main thread sends commands, after the normal reapply sequence.
class GpsPair {
	enum Phase { Idle, All, Before, Set, After, Done } phase = Idle;
	int rates[10], before = -1, after = -1;
	int ackAll = -1, ackBefore = -1, ackSet = -1, ackAfter = -1;
	unsigned cycle = 0, bytes = 0, lines = 0, gga = 0, rmc = 0, gsv = 0;
	unsigned pair = 0, invalid = 0, unrelated = 0, sent = 0;
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
	PairTrace history;
	char line[256] = {};
#else
	char line[48] = {};
#endif
	unsigned len = 0;
	bool active = false;

	static int hex(char c) {
		if (c >= '0' && c <= '9') return c - '0';
		if (c >= 'a' && c <= 'f') return c - 'a' + 10;
		if (c >= 'A' && c <= 'F') return c - 'A' + 10;
		return -1;
	}

	void parse(uint32_t now) {
		(void)now;
		if (len < 7) return;
		++lines;
		line[len] = 0;
		if (!memcmp(line + 3, "GGA,", 4)) ++gga;
		if (!memcmp(line + 3, "RMC,", 4)) ++rmc;
		if (!memcmp(line + 3, "GSV,", 4)) ++gsv;
		if (memcmp(line, "$PAIR", 5)) return;
		++pair;
		unsigned sum = 0;
		for (unsigned i = 1; i < len - 3; ++i) sum ^= uint8_t(line[i]);
		if (line[len-3] != '*' || hex(line[len-2]) != int(sum / 16) ||
		    hex(line[len-1]) != int(sum % 16)) {
			++invalid;
			return;
		}
		line[len-3] = 0;
#ifdef CONFIG_ZEPHCORE_PAIR_TEST
		if (testReceive(now)) return;
#endif
		if (!strncmp(line, "$PAIR001,", 9) && len == 17 && line[12] == ',' &&
		    line[13] >= '0' && line[13] <= '9') {
			int result = line[13] - '0';
			if (!memcmp(line + 9, "062", 3) && phase == Set) ackSet = result;
			else if (!memcmp(line + 9, "063", 3)) {
				if (phase == All) ackAll = result;
				else if (phase == Before) ackBefore = result;
				else if (phase == After) ackAfter = result;
				else ++unrelated;
			} else ++unrelated;
			return;
		}
		if (!strncmp(line, "$PAIR063,", 9) && (len == 15 || len == 16) &&
		    line[9] >= '0' && line[9] <= '9' && line[10] == ',') {
			int type = line[9] - '0', rate = 0;
			for (unsigned i = 11; i < len - 3; ++i) {
				if (line[i] < '0' || line[i] > '9') { ++invalid; return; }
				rate = rate * 10 + line[i] - '0';
			}
			if (rate > 20) { ++invalid; return; }
			if (phase == All) rates[type] = rate;
			else if (type == 3 && phase == Before) before = rate;
			else if (type == 3 && phase == After) after = rate;
			else ++unrelated;
			return;
		}
		++unrelated;
	}

#ifdef CONFIG_ZEPHCORE_PAIR_TEST
	enum Stage { Ready, Pre, Lock, Post, Rates, Release, End } stage = Ready;
	struct Window {
		int ack = -1, ackMs = -1, versionMs = -1;
		unsigned versions = 0;
	} pre, post;
	uint32_t queryTime = 0;
	unsigned locks = 0, releases = 0;
	int lockAck = -1, releaseAck = -1;

#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
	unsigned reads = 0, writes = 0, checks = 0;
	const char *outcome = "idle";

	// Never repeat an unconfirmed write without a fresh, explicit zero.
	const char *guardedRates(unsigned &delay) {
		delay = 250;
		if (phase == Idle) return step();
		if (phase == All || (phase == Before && before < 0 && reads < 3)) {
			++reads;
			phase = Before;
			ackBefore = -1;
			++sent;
			return "$PAIR063,3*20\r\n";
		}
		if ((phase == Before && before == 0) ||
		    (phase == After && after == 0 && writes < 2)) {
			phase = Set;
			++writes;
			ackSet = -1;
			++sent;
			return "$PAIR062,3,1*3C\r\n";
		}
		if (phase == Set || (phase == Before && before > 0) ||
		    (phase == After && after < 0 && checks < 3)) {
			phase = After;
			++checks;
			after = ackAfter = -1;
			++sent;
			return "$PAIR063,3*20\r\n";
		}
		outcome = after > 0 ? "enabled" : after == 0 ? "disabled" :
			  before < 0 ? "no-read" : "no-verify";
		phase = Done;
		return releaseStep();
	}
#endif

	bool testReceive(uint32_t now) {
		if (!strncmp(line, "$PAIR001,382,", 13) && len == 17 &&
		    line[13] >= '0' && line[13] <= '9' && (stage == Lock || stage == Release)) {
			int &ack = stage == Lock ? lockAck : releaseAck;
			if (ack != 0) ack = line[13] - '0';
			return true;
		}
		if (stage != Pre && stage != Post) return false;
		Window &w = stage == Pre ? pre : post;
		if (!strncmp(line, "$PAIR001,021,", 13) && len == 17 &&
		    line[13] >= '0' && line[13] <= '9') {
			if (w.ack != 0) {
				w.ack = line[13] - '0';
				w.ackMs = int(now - queryTime);
			}
			return true;
		}
		if (!strncmp(line, "$PAIR021,", 9) && line[9]) {
			if (!w.versions++) w.versionMs = int(now - queryTime);
			return true;
		}
		return false;
	}

public:
	// Also used before cutting power. A missing ACK does not rule out a lock.
	const char *releaseStep() {
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		if (stage != End && stage != Release && phase != Done && lockAck == 0)
			outcome = "aborted";
#endif
		if (!locks || releaseAck == 0 || releases >= 4) {
			stage = End;
			return nullptr;
		}
		stage = Release;
		++releases;
		return "$PAIR382,0*2F\r\n";
	}

	const char *testStep(uint32_t now, unsigned &delay) {
		delay = 40;
		if (stage == End) return nullptr;
		if (stage == Ready) {
			stage = Pre;
			queryTime = now;
			delay = 900;
			return "$PAIR021*39\r\n";
		}
		if (stage == Pre || stage == Lock) {
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
			// Give the receiver a quiet interval after each burst.
			if (lockAck != 0) {
#ifdef CONFIG_ZEPHCORE_GSV_START
				const unsigned limit = cycle == 1 ? 100 : 75;
#else
				const unsigned limit = 75;
#endif
				if (locks >= limit) {
					outcome = "no-lock";
					return releaseStep();
				}
				stage = Lock;
				if (++locks % 25 == 0) delay = 700;
				return "$PAIR382,1*2E\r\n";
			}
#else
			if (locks < 25 && lockAck != 0) {
				stage = Lock;
				++locks;
				return "$PAIR382,1*2E\r\n";
			}
#endif
			stage = Post;
			queryTime = now;
			delay = 900;
			return "$PAIR021*39\r\n";
		}
		if (stage != Release) {
			stage = Rates;
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
			return guardedRates(delay);
#else
			if (const char *cmd = step()) {
				delay = 250;
				return cmd;
			}
#endif
		}
		return releaseStep();
	}
#endif

public:
	GpsPair() { reset(); }
	void reset() {
		for (int &r : rates) r = -1;
		phase = Idle;
#ifdef CONFIG_ZEPHCORE_PAIR_TEST
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		reads = writes = checks = 0;
		outcome = "pending";
#endif
		stage = Ready;
		pre = post = Window{};
		locks = releases = 0;
		lockAck = releaseAck = -1;
#endif
		before = after = ackAll = ackBefore = ackSet = ackAfter = -1;
		sent = len = 0;
		active = false;
	}
	void wake() { reset(); ++cycle; }
	void stop() { if (phase != Idle) phase = Done; active = false; }

	// The driver may split any sentence across chunks. For navigation data
	// retain just the seven-byte identifier, never the position fields.
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
	void transmit(const uint8_t *data, size_t size, uint32_t now) {
		history.transmit(data, size, now);
	}
#endif
	void feed(const uint8_t *data, size_t size, uint32_t now = 0) {
		(void)now;
		bytes += size;
		for (size_t i = 0; i < size; ++i) {
			char c = char(data[i]);
			if (c == '$') {
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
				if (active && len >= 5 && !memcmp(line, "$PAIR", 5)) history.discard();
#endif
				active = true;
				len = 0;
			}
			if (!active) continue;
			if (c == '\r' || c == '\n') {
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
				history.receive(line, len, now);
#endif
				parse(now);
				active = false;
				continue;
			}
			if (len >= 7 && memcmp(line, "$PAIR", 5)) continue;
			if (len >= sizeof(line)-1 || c < 32 || c > 126) {
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
				if (len >= 5 && !memcmp(line, "$PAIR", 5)) history.discard();
#endif
				++invalid;
				active = false;
				continue;
			}
			line[len++] = c;
		}
	}

	const char *step() {
		switch (phase) {
		case Idle:
			phase = All;
			++sent;
			return "$PAIR063,-1*0F\r\n";
		case All:
			phase = Before;
			++sent;
			return "$PAIR063,3*20\r\n";
		case Before:
			if (before != 1 && !(before < 0 && rates[3] == 1)) {
				phase = Set;
				++sent;
				return "$PAIR062,3,1*3C\r\n";
			}
			// Already enabled. Still read back independently.
			[[fallthrough]];
		case Set:
			phase = After;
			++sent;
			return "$PAIR063,3*20\r\n";
		case After:
		case Done:
			phase = Done;
			return nullptr;
		}
		return nullptr;
	}

	bool command(const char *cmd, char *out, size_t cap) const {
#ifdef CONFIG_ZEPHCORE_PAIR_TRACE
#ifdef CONFIG_ZEPHCORE_PAIR_TEST
#ifdef CONFIG_ZEPHCORE_PAIR_GUARD
		if (!strcmp(cmd, "gps pair guard")) {
			snprintf(out, cap, "> c:%u result:%s lock:%u/%d reads:%u writes:%u checks:%u unlock:%u/%d",
				 cycle, outcome, locks, lockAck, reads, writes, checks, releases, releaseAck);
			return true;
		}
#endif
		if (!strcmp(cmd, "gps pair test")) {
			static const char *const names[] = {"ready","pre","lock","post","rates","release","end"};
			snprintf(out, cap, "> c:%u %s pre:%d@%d v:%u@%d lock:%u/%d post:%d@%d v:%u@%d unlock:%u/%d",
				cycle, names[stage], pre.ack, pre.ackMs, pre.versions, pre.versionMs, locks, lockAck,
				post.ack, post.ackMs, post.versions, post.versionMs, releases, releaseAck);
			return true;
		}
#endif
		if (history.command(cmd, out, cap)) return true;
#endif
		if (!strcmp(cmd, "gps pair")) {
			static const char *const names[] = {"idle", "all", "before", "set", "after", "done"};
			snprintf(out, cap, "> cycle:%u phase:%s tx:%u pre:%d set:%d post:%d ack_all:%d ack_pre:%d ack_post:%d",
				 cycle, names[phase], sent, before, ackSet, after, ackAll, ackBefore, ackAfter);
		} else if (!strcmp(cmd, "gps pair rates")) {
			snprintf(out, cap, "> GGA:%d GLL:%d GSA:%d GSV:%d RMC:%d VTG:%d ZDA:%d GRS:%d GST:%d GNS:%d",
				 rates[0], rates[1], rates[2], rates[3], rates[4], rates[5], rates[6], rates[7], rates[8], rates[9]);
		} else if (!strcmp(cmd, "gps pair rx")) {
			snprintf(out, cap, "> bytes:%u lines:%u gga:%u rmc:%u gsv:%u pair:%u invalid:%u other:%u",
				 bytes, lines, gga, rmc, gsv, pair, invalid, unrelated);
		} else return false;
		return true;
	}
};

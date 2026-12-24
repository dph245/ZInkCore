/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdint.h>

namespace mesh {

/* Carried in the SPSC slot, never looked up by ring index after dequeue. */
struct RxCrcStamp {
	uint32_t seq, h1, h2;
	bool h1_valid;
};

struct RxCrcHistory {
	enum class Push : uint8_t { Unobserved, Oversize, Disconnected, Rejected, Accepted };
	struct Entry {
		RxCrcStamp stamp;
		uint32_t h3, h4;
		uint16_t queued_len, delivered_len, push_len;
		Push push;
		bool h4_valid;
	};
	static constexpr unsigned capacity = 32;
	Entry entries[capacity];
	uint32_t missing_h1, mismatch12, mismatch23, truncated, overwritten;
	uint32_t mismatch34, disconnected, rejected, accepted;
	uint8_t next, count;

	/* The dispatcher handles each dequeue synchronously before taking the next. */
	Entry &current() { return entries[(next + capacity - 1) % capacity]; }

	void finishPush(bool ok)
	{
		auto &e = current();
		e.push = ok ? Push::Accepted : Push::Rejected;
		if (ok) {
			++accepted;
		} else {
			++rejected;
		}
		if (e.delivered_len != e.push_len || e.h3 != e.h4) {
			++mismatch34;
		}
	}

	void record(const RxCrcStamp &stamp, uint32_t h3, uint16_t queued, uint16_t delivered)
	{
		entries[next] = {stamp, h3, 0, queued, delivered, 0, Push::Unobserved, false};
		if (!stamp.h1_valid) {
			++missing_h1;
		} else if (stamp.h1 != stamp.h2) {
			++mismatch12;
		}
		if (queued != delivered) {
			++truncated;
		} else if (stamp.h2 != h3) {
			++mismatch23;
		}
		if (count < capacity) {
			++count;
		} else {
			++overwritten;
		}
		next = (next + 1) % capacity;
	}
};

} // namespace mesh

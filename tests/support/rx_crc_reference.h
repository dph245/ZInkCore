#pragma once
#include <stddef.h>
#include <stdint.h>

/* Host substitute for Zephyr's table-driven crc32_ieee. */
static inline uint32_t crc32_ieee(const uint8_t *bytes, size_t len)
{
	uint32_t crc = UINT32_MAX;
	while (len--) {
		crc ^= *bytes++;
		for (unsigned bit = 0; bit < 8; ++bit) {
			crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320U : 0U);
		}
	}
	return ~crc;
}

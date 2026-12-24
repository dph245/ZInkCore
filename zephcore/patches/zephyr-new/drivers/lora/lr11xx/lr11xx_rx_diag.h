/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdint.h>

#define LR11XX_RX_HISTORY 32

enum lr11xx_rx_flags {
	LR_RX_DUTY = 1U << 0,
	LR_RX_STANDBY_BEFORE = 1U << 1,
	LR_RX_STANDBY_AFTER = 1U << 2,
	LR_RX_CRC_PRESENT = 1U << 3,
	LR_RX_CRC_ABSENT = 1U << 4,
	LR_RX_INFO_FAILED = 1U << 5,
	LR_RX_STATUS_VALID = 1U << 6,
	LR_RX_BUFFER_FAILED = 1U << 7,
	LR_RX_CLEAR_FAILED = 1U << 8,
	LR_RX_BUSY_TIMEOUT = 1U << 9,
	LR_RX_STATUS_EXHAUSTED = 1U << 10,
	LR_RX_BUFFER_STATUS_VALID = 1U << 11,
	LR_RX_PACKET_ACTIVE = 1U << 12,
#ifdef CONFIG_LORA_LR11XX_RX_DIAG_CRC32
	LR_RX_H1_VALID = 1U << 13,
#endif
};

struct lr11xx_rx_event {
	uint32_t seq, time_ms, raw_irq, irq;
#ifdef CONFIG_LORA_LR11XX_RX_DIAG_CRC32
	uint32_t h1;
#endif
	uint16_t flags, bad_opcode;
	int16_t result;
	uint8_t length, offset, read_len;
	int8_t rssi, signal_rssi, snr_x4;
	uint8_t retries, bad_stat1;
};

/* Single writer under the radio lock. next is independent of sequence wrap. */
struct lr11xx_rx_diag {
	uint32_t rx_done, crc_error, header_error, header_masked;
	uint32_t crc_absent, crc_info_fail, status_retry, status_exhausted;
	uint32_t buffer_fail, clear_fail, accepted, rejected, length_mod4[4];
	uint32_t sequence, overwritten;
	uint8_t next, count, active, packet_active;
	struct lr11xx_rx_event events[LR11XX_RX_HISTORY];
};

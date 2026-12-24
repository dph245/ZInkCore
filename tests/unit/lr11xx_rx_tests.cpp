#include "test.h"

extern "C" {
int lr11xx_test_h1();
int lr11xx_test_diag_equivalence();
int lr11xx_test_diag_spi();
int lr11xx_test_diag_ring();
int lr11xx_test_diag_crc();
int lr11xx_test_diag_irq();
int lr11xx_test_packet_rssi();
int lr11xx_test_busy();
int lr11xx_test_standby();
int lr11xx_test_settle();
int lr11xx_test_irq();
int lr11xx_test_sampler();
int lr11xx_test_watchdog();
}

static void verify(int line)
{
	if (line) {
		throw std::runtime_error("lr11xx_rx.c failed at line " + std::to_string(line));
	}
}

TEST(lr_settle, "UNIT-LR11XX-001", "Duty RX settles for at least 3 ms, continuous RX skips the delay")
{
	verify(lr11xx_test_settle());
}

TEST(lr_irq, "UNIT-LR11XX-002", "IRQ and restart timeouts restore once or end RX cleanly")
{
	verify(lr11xx_test_irq());
}

TEST(lr_sampler, "UNIT-LR11XX-003", "RSSI bus timeouts stop the burst and preserve the RX subscription")
{
	verify(lr11xx_test_sampler());
}

TEST(lr_watchdog, "UNIT-LR11XX-004", "A concurrent duty recovery supersedes the pending watchdog reset")
{
	verify(lr11xx_test_watchdog());
}

TEST(lr_busy, "UNIT-LR11XX-005", "Each BUSY wait clears the previous timeout indication")
{
	verify(lr11xx_test_busy());
}

TEST(lr_standby, "UNIT-LR11XX-006", "Verify standby on a lost command and bound the second attempt")
{
	verify(lr11xx_test_standby());
}

TEST(lr_packet_rssi, "UNIT-LR11XX-007", "One LR11xx status read supplies both RSSI fields and quarter-dB SNR")
{
	verify(lr11xx_test_packet_rssi());
}

TEST(lr_diag_irq, "UNIT-LR11XX-008", "Raw, masked and overlapping IRQs retain their original decisions")
{
	verify(lr11xx_test_diag_irq());
}

TEST(lr_diag_crc, "UNIT-LR11XX-009", "Absent, unreadable and disabled header CRC checks stay distinct")
{
	verify(lr11xx_test_diag_crc());
}

TEST(lr_diag_ring, "UNIT-LR11XX-010", "Metadata survives sequence wrap, history overwrite and truncated reads")
{
	verify(lr11xx_test_diag_ring());
}

TEST(lr_diag_spi, "UNIT-LR11XX-011", "Retry, exhaustion and failed reads preserve bus operations and outcomes")
{
	verify(lr11xx_test_diag_spi());
}

TEST(lr_diag_equivalence, "UNIT-LR11XX-012", "Diagnostics preserve RX bus order, returned bytes and result")
{
	verify(lr11xx_test_diag_equivalence());
}

TEST(lr_h1, "UNIT-LR11XX-013", "H1 covers successful SPI bytes even if clearing fails, only delivered reads yield a stamp")
{
	verify(lr11xx_test_h1());
}

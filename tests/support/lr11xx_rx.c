// Fake radio bus. A timeout persists until reset. Count any intervening access.

#define CONFIG_LORA_LR11XX_RX_DIAG 1
#define CONFIG_LORA_LR11XX_RX_DIAG_CRC32 1
#include "rx_crc_reference.h"
#include "lr11xx_rx_diag.h"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define LR11XX_STATUS_OK 0
#define LR11XX_SYSTEM_IRQ_ALL_MASK 0xffff
#define LR11XX_SYSTEM_IRQ_ERROR 1
#define LR11XX_SYSTEM_IRQ_HEADER_ERROR 2
#define LR11XX_SYSTEM_IRQ_SYNC_WORD_HEADER_VALID 4
#define LR11XX_SYSTEM_IRQ_PREAMBLE_DETECTED 8
#define LR11XX_SYSTEM_IRQ_CMD_ERROR 16
#define LR11XX_SYSTEM_STANDBY_CFG_RC 0
#define LR11XX_STATUS_ERROR 1
#define LR11XX_SYSTEM_CHIP_MODE_STBY_RC 2
#define WAIT_FOR(condition, duration, delay) (condition)
#define LR11XX_RADIO_RX_DUTY_CYCLE_MODE_RX 0
#define LORA_RADIO_OP_RX_DUTY_CYCLE 6
#define LORA_RADIO_OP_RX 5
#define LOG_WRN(...)
#define LOG_ERR(...)
#define ARG_UNUSED(x) (void)(x)
enum lora_radio_op { MOCK_OP = 6 };
#define LR11XX_SYSTEM_IRQ_RX_DONE 32
#define LR11XX_SYSTEM_IRQ_CRC_ERROR 64
#define LR11XX_HAL_STATUS_OK 0
#define LOG_DBG(...)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
typedef struct {
	int pld_len_in_bytes, buffer_start_pointer;
} lr11xx_radio_rx_buffer_status_t;
typedef int lr11xx_radio_lora_cr_t;
static unsigned raw_irq, packet_len, packet_start, info_reads, bad_status, writes, reads;
static bool crc_present, info_error;
static char trace[64];
static unsigned trace_pos;
static void record_op(char op)
{
	if (trace_pos < sizeof(trace) - 1) trace[trace_pos++] = op;
}
static int lr11xx_radio_get_lora_rx_info(void *ctx, bool *present, int *cr)
{
	(void)ctx;
	(void)cr;
	record_op('H');
	info_reads++;
	*present = crc_present;
	return info_error;
}
#define lr11xx_radio_get_rx_buffer_status(c, s) (record_op('L'), (s)->pld_len_in_bytes = packet_len, \
	(s)->buffer_start_pointer = packet_start, bus())
static const uint8_t packet_status[] = {213, 215, 233};
static uint8_t fill;
#define lr11xx_regmem_read_buffer8(c, b, i, n) (record_op('B'), memset(b, fill, n), bus())
#define lr11xx_regmem_clear_rxbuffer(c) ((void)(c), record_op('C'), bus())
#define CLAMP(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
#define atomic_set(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define atomic_inc(p) (++*(p))
#define atomic_get(p) (*(p))
#define K_NO_WAIT 0
#define k_busy_wait(x) ((void)(x))
#define k_mutex_unlock(p)
typedef unsigned lr11xx_system_irq_mask_t;
typedef int lr11xx_status_t, atomic_t, atomic_val_t;
typedef struct {
	int chip_mode;
} lr11xx_system_stat2_t;
struct lr11xx_config {
	int unused;
};
struct device {
	void *data;
	const struct lr11xx_config *config;
};
struct lr11xx_hal_context {
	bool busy_timeout, waking, radio_is_sleeping;
	struct lr11xx_rx_diag diag;
};
struct lr11xx_data {
	struct {
		unsigned bandwidth;
		bool packet_crc_disable;
	} modem_cfg;
	struct {
		const struct device *dev;
		int op, rx_cb, configured;
		struct {
			unsigned rx_us, sleep_us;
		} duty_cycle;
	} common;
	struct lr11xx_hal_context hal_ctx;
	struct {
		int rx_packet_active;
		unsigned preamble_seen_at_ms;
	} zc;
	bool in_standby, dc_failed;
	unsigned dio1_stuck_count, last_irq_raw, last_dio1_ms, dc_epoch;
	int *rx_active;
	int last_snr_x4;
	int8_t last_signal_rssi;
};
static int fail_again, active, reset_fail, resets, fail_at, steps, wedged, extra, arms;
static struct lr11xx_data data;
static int bus(void)
{
	if (wedged)
		extra++;
	if (++steps == fail_at || steps == fail_again)
		wedged = 1;
	data.hal_ctx.busy_timeout = wedged;
	return wedged;
}
static int read_irq(unsigned *p)
{
	record_op('I');
	*p = raw_irq;
	return bus();
}
#define lr11xx_system_get_irq_status(c, p) read_irq(p)
#define lr11xx_system_clear_irq_status(c, m) ((void)(c), record_op('A'), bus())
#define lr11xx_system_set_standby(c, m) bus()
static int lost, mode_reads;
#define lr11xx_system_get_status(c, a, b, d) \
	(mode_reads++, (b)->chip_mode = lost > 0 ? (lost--, 5) : LR11XX_SYSTEM_CHIP_MODE_STBY_RC, bus())
#define lr11xx_radio_set_rx_with_timeout_in_rtc_step(c, m) bus()
#define lr11xx_radio_get_rssi_inst(c, p) (*(p) = -107, bus())
#define lr11xx_preamble_grace_ms(d) 100
#define lora_radio_zc_irq_note(d, i) ((void)0)
#define lora_radio_zc_rx_reset(d) ((void)0)
#define lr11xx_status(x) ((x) ? -EIO : 0)
static int arm(unsigned rx, unsigned sl)
{
	if (rx != 328 || sl != 655)
		return -EINVAL;
	arms++;
	return bus();
}
#define lr11xx_radio_set_rx_duty_cycle_with_timings_in_rtc_step(c, r, s, m) arm(r, s)
static int lr11xx_hardware_reset(struct lr11xx_data *d, const struct lr11xx_config *c)
{
	(void)c;
	resets++;
	if (reset_fail)
		return -EIO;
	wedged = 0;
	d->hal_ctx.busy_timeout = false;
	d->in_standby = true;
	return 0;
}
static int lr11xx_rx_prepare(const struct device *dev)
{
	(void)dev;
	return bus() ? -EIO : 0;
}
static void lora_radio_op_end(const struct device *dev, int err)
{
	(void)dev;
	(void)err;
	data.common.op = 0;
	data.common.rx_cb = 0;
}
static void lora_radio_rx_restart(const struct device *dev);
#define LORA_RADIO_OP_NONE 0
#define lora_radio_op_abort lora_radio_op_end
#define bw_enum_to_khz(x) (x)
#define K_USEC(x) (x)
#define k_sleep(x) (slept += (x))
#define k_uptime_get_32() now
#define k_msleep(x) (now += (x))
#define LR11XX_WEDGE_IDLE_MS 12000
#define LR11XX_WEDGE_CONFIRM_MS 250
#define CONTAINER_OF(ptr, ty, member) ((void)(ptr), dev.data)
#define k_work_delayable_from_work(w) ((void)(w), NULL)
typedef int lr11xx_hal_status_t;
#define LR11XX_HAL_STATUS_ERROR 1
#define k_sem_reset(p) ((void)0)
#define K_MSEC(t) (t)
#define k_sem_take(p, t) (wait_ms = (t), sem_result)
static int wait_ms;
#define gpio_pin_interrupt_configure_dt(p, m) ((void)0)
static int sem_result;
#define gpio_pin_get_dt(p) (!low)
#define k_work_schedule_for_queue(a, b, c)
#define op_is_rx(op) ((op) == 6 || (op) == 5)
#define k_mutex_lock(a, b) enter()
struct k_work {
	int n;
};
struct k_work_delayable {
	int n;
};
static unsigned now, slept;
static bool concurrent, low;
static struct device dev = {&data, NULL};
static int enter(void);
static uint16_t last_opcode;
static unsigned last_cmd_time;
struct spi_buf { void *buf; unsigned len; };
struct spi_buf_set { const struct spi_buf *buffers; unsigned count; };
#define k_uptime_get() now
#define check_device_ready(c) 0
#define gpio_pin_set_dt(p, v) ((void)0)
#define spi_write(dev, cfg, tx) ((void)(tx), record_op('W'), ++writes, 0)
#define spi_read(dev, cfg, rx) read_status(rx)
static int read_status(const struct spi_buf_set *rx)
{
	record_op('R');
	*(uint8_t *)rx->buffers[0].buf = ++reads <= bad_status ? 4 : 6;
	memcpy(rx->buffers[1].buf, packet_status, sizeof(packet_status));
	return bus() ? -EIO : 0;
}
lr11xx_hal_status_t lr11xx_hal_read(const void *, const uint8_t *, uint16_t, uint8_t *, uint16_t);
#include "lr11xx_rx.inc"

static void lora_radio_rx_restart(const struct device *dev)
{
	if (lr11xx_rx_duty_cycle_start(dev, 10000, 20000) < 0) {
		unsigned irq;
		lr11xx_stop(dev, MOCK_OP);
		lr11xx_irq_get(dev, &irq);
		lr11xx_sleep(dev);
		lora_radio_op_end(dev, -EIO);
	}
}
static void init(int pos)
{
	trace_pos = 0;
	memset(trace, 0, sizeof(trace));
	now = slept = 0;
	raw_irq = LR11XX_SYSTEM_IRQ_HEADER_ERROR;
	fill = 42;
	packet_len = 8;
	packet_start = info_reads = bad_status = writes = reads = 0;
	crc_present = true;
	info_error = false;
	concurrent = low = false;
	memset(&data, 0, sizeof data);
	data.common.dev = &dev;
	active = 1;
	data.rx_active = &active;
	data.common.op = LORA_RADIO_OP_RX_DUTY_CYCLE;
	data.common.rx_cb = 7;
	data.common.configured = 1;
	data.common.duty_cycle.rx_us = 10000;
	data.common.duty_cycle.sleep_us = 20000;
	lost = mode_reads = 0;
	fail_again = 0;
	steps = resets = reset_fail = wedged = extra = arms = 0;
	fail_at = pos;
}

static int enter(void)
{
	if (concurrent)
		lr11xx_dc_restore(&dev);
	return 0;
}

#define VERIFY(x)                                                                                  \
	do {                                                                                       \
		if (!(x))                                                                          \
			return __LINE__;                                                           \
	} while (0)

int lr11xx_test_irq(void)
{

	unsigned irq = 99;
	init(2);
	lr11xx_irq_get(&dev, &irq);
	VERIFY(resets == 1 && !irq && data.common.op == LORA_RADIO_OP_RX_DUTY_CYCLE &&
	       data.common.rx_cb == 7 && active && !extra && arms == 1);
	init(0);
	VERIFY(!lr11xx_irq_get(&dev, &irq) && irq == 2 && !resets);
	init(1);
	lr11xx_irq_get(&dev, &irq);
	VERIFY(!irq && resets == 1 && !extra);
	init(2);
	reset_fail = 1;
	lr11xx_irq_get(&dev, &irq);
	VERIFY(resets == 1 && !active && !data.common.op && !data.common.rx_cb && !extra);
	for (int i = 1; i <= 4; i++) {
		init(i);
		lora_radio_rx_restart(&dev);
		VERIFY(!extra && resets == 1 && data.common.op == LORA_RADIO_OP_RX_DUTY_CYCLE &&
		       active && data.common.rx_cb == 7);
	}
	for (int i = 1; i <= 3; i++) {
		init(2);
		fail_again = 2 + i;
		lr11xx_irq_get(&dev, &irq);
		VERIFY(!active && !data.common.op && !data.common.rx_cb && resets == 1 && !extra);
	}
	init(4);
	reset_fail = 1;
	lora_radio_rx_restart(&dev);
	VERIFY(!active && !data.common.op && resets == 1 && !extra && !data.in_standby);
	for (int i = 1; i <= 2; i++) {
		init(i);
		data.last_irq_raw = 2;
		VERIFY(lr11xx_rx_read_diag(&dev, 2, NULL, 0, NULL, NULL) == -EIO);
		lora_radio_rx_restart(&dev);
		VERIFY(!extra && resets == 1 && active && data.common.rx_cb == 7);
	}
	return 0;
}

int lr11xx_test_sampler(void)
{
	int16_t out[8] = {0};
	/* The 17 original transfers plus verification after the sampler's SetStandby. */
	const int transfers = 17 + 1;
	for (int i = 1; i <= transfers; i++) {
		init(i);
		int got = lr11xx_get_rssi_burst(&dev, out, 8, 16);
		if (i <= 13)
			VERIFY(got < 8);
		VERIFY(!extra && resets == 1 && active && data.common.rx_cb == 7 &&
		       data.common.op == LORA_RADIO_OP_RX_DUTY_CYCLE);
	}
	init(0);
	VERIFY(lr11xx_get_rssi_burst(&dev, out, 8, 16) == 8 && steps == transfers &&
	       mode_reads == 2 && arms == 1 && !resets);
	init(0);
	data.common.op = LORA_RADIO_OP_RX;
	VERIFY(lr11xx_get_rssi_burst(&dev, out, 8, 16) == 8 && steps == 8 && arms == 0);
	init(3);
	VERIFY(lr11xx_get_rssi_inst(&dev) == -128 && resets == 1 && active && !extra);

	return 0;
}

int lr11xx_test_settle(void)
{
	int16_t out[8];
	init(0);
	data.modem_cfg.bandwidth = 62;
	VERIFY(lr11xx_get_rssi_burst(&dev, out, 8, 16) == 8);
	VERIFY(slept == 3000 && arms == 1);
	init(0);
	data.modem_cfg.bandwidth = 4;
	VERIFY(lr11xx_get_rssi_inst(&dev) == -107 && slept == 3744);
	init(0);
	data.common.op = LORA_RADIO_OP_RX;
	VERIFY(lr11xx_get_rssi_burst(&dev, out, 8, 16) == 8);
	VERIFY(!slept && !arms);
	return 0;
}

int lr11xx_test_watchdog(void)
{
	init(0);
	lr11xx_wedge_watchdog_handler(NULL);
	VERIFY(!resets);
	now = 13000;
	low = true;
	lr11xx_wedge_watchdog_handler(NULL);
	VERIFY(!resets);
	low = false;
	concurrent = true;
	lr11xx_wedge_watchdog_handler(NULL);
	VERIFY(resets == 1 && data.common.rx_cb == 7);
	concurrent = false;
	now += 15000;
	lr11xx_wedge_watchdog_handler(NULL);
	VERIFY(resets == 2 && active && data.common.op == 6);
	reset_fail = 1;
	now += 15000;
	lr11xx_wedge_watchdog_handler(NULL);
	VERIFY(resets == 3 && !active && !data.common.op && !data.common.rx_cb);
	return 0;
}

int lr11xx_test_busy(void)
{
	init(0);
	sem_result = -EAGAIN;
	data.hal_ctx.waking = true;
	VERIFY(wait_on_busy(&data.hal_ctx) == LR11XX_HAL_STATUS_ERROR &&
	       !data.hal_ctx.busy_timeout && wait_ms == 20);
	data.hal_ctx.waking = false;
	VERIFY(wait_on_busy(&data.hal_ctx) == LR11XX_HAL_STATUS_ERROR && data.hal_ctx.busy_timeout);
	VERIFY(wait_ms == 3000);
	low = true;
	VERIFY(wait_on_busy(&data.hal_ctx) == LR11XX_HAL_STATUS_OK && !data.hal_ctx.busy_timeout);
	low = false;
	sem_result = 0;
	VERIFY(wait_on_busy(&data.hal_ctx) == LR11XX_HAL_STATUS_OK && !data.hal_ctx.busy_timeout);
	return 0;
}

int lr11xx_test_standby(void)
{
	init(0);
	lost = 1;
	VERIFY(!lr11xx_stop(&dev, MOCK_OP) && data.in_standby && mode_reads == 2 &&
	       !data.hal_ctx.waking && data.hal_ctx.radio_is_sleeping);
	init(0);
	low = true;
	lost = 2;
	VERIFY(lr11xx_stop(&dev, MOCK_OP) == -EIO && !data.in_standby && mode_reads == 2 &&
	       !data.hal_ctx.waking && !data.hal_ctx.radio_is_sleeping);
	return 0;
}

int lr11xx_test_packet_rssi(void)
{
	uint8_t buf[8];
	int16_t rssi;
	int8_t snr;

	init(0);
	VERIFY(lr11xx_rx_read_diag(&dev, LR11XX_SYSTEM_IRQ_RX_DONE, buf, sizeof(buf), &rssi, &snr) == 8);
	VERIFY(rssi == -106 && data.last_signal_rssi == -116 && data.last_snr_x4 == -41);
	VERIFY(steps == 4);
	init(2);
	VERIFY(lr11xx_rx_read_diag(&dev, LR11XX_SYSTEM_IRQ_RX_DONE, buf, sizeof(buf), &rssi, &snr) == -EIO);
	return 0;
}

static int receive(unsigned mask, uint8_t capacity)
{
	uint8_t buf[255];
	int16_t rssi;
	int8_t snr;
	uint32_t irq;

	raw_irq = mask;
	if (lr11xx_irq_get(&dev, &irq) != 0) return -EINVAL;
	return lr11xx_rx_read_diag(&dev, irq, buf, capacity, &rssi, &snr);
}

int lr11xx_test_diag_irq(void)
{
	struct lr11xx_rx_diag *d = &data.hal_ctx.diag;
	struct lr11xx_rx_event *e = d->events;
	const unsigned done = LR11XX_SYSTEM_IRQ_RX_DONE;
	const unsigned hdr = LR11XX_SYSTEM_IRQ_HEADER_ERROR;
	const unsigned valid = LR11XX_SYSTEM_IRQ_SYNC_WORD_HEADER_VALID;

	init(0);
	VERIFY(receive(done | LR11XX_SYSTEM_IRQ_CRC_ERROR, 8) == -EIO);
	VERIFY(d->rx_done == 1 && d->crc_error == 1 && d->rejected == 1);
	VERIFY(!info_reads && !reads && steps == 3 && !d->active);
	VERIFY(receive(done | hdr, 8) == -EIO);
	VERIFY(d->header_error == 1 && !d->header_masked && !info_reads);
	VERIFY(receive(done | hdr | valid, 8) == 8);
	VERIFY(e[2].raw_irq == (done | hdr | valid) && e[2].irq == (done | valid));
	data.zc.rx_packet_active = 1;
	VERIFY(receive(done | hdr | LR11XX_SYSTEM_IRQ_CRC_ERROR, 8) == -EIO);
	VERIFY(e[3].flags & LR_RX_PACKET_ACTIVE);
	VERIFY(d->rx_done == 4 && d->crc_error == 2 && d->header_error == 3);
	VERIFY(d->header_masked == 2 && d->accepted == 1 && d->rejected == 3);
	VERIFY(info_reads == 1 && reads == 1 && !d->active);

	/* A suppressed header IRQ alone does not dispatch rx_read. */
	uint32_t irq;
	raw_irq = hdr;
	VERIFY(!lr11xx_irq_get(&dev, &irq) && !irq);
	VERIFY(d->header_error == 4 && d->header_masked == 3 && d->count == 4);
	data.common.op = LORA_RADIO_OP_NONE;
	VERIFY(!lr11xx_irq_get(&dev, &irq) && d->header_error == 4);
	return 0;
}

int lr11xx_test_diag_crc(void)
{
	struct lr11xx_rx_diag *d = &data.hal_ctx.diag;
	struct lr11xx_rx_event *e = d->events;

	init(0);
	crc_present = false;
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == -EIO);
	VERIFY(d->crc_absent == 1 && (e[0].flags & LR_RX_CRC_ABSENT) && !reads);
	info_error = true;
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == 8);
	VERIFY(d->crc_info_fail == 1 && (e[1].flags & LR_RX_INFO_FAILED));
	VERIFY(!(e[1].flags & (LR_RX_CRC_ABSENT | LR_RX_CRC_PRESENT)));
	data.modem_cfg.packet_crc_disable = true;
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == 8);
	VERIFY(info_reads == 2 && d->crc_info_fail == 1 && d->crc_absent == 1);
	VERIFY(!(e[2].flags & (LR_RX_CRC_ABSENT | LR_RX_CRC_PRESENT | LR_RX_INFO_FAILED)));
	packet_len = 0;
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == -EIO);
	VERIFY(!e[3].read_len && d->rejected == 2 && !d->buffer_fail && reads == 2);
	return 0;
}

int lr11xx_test_diag_ring(void)
{
	struct lr11xx_rx_diag *d = &data.hal_ctx.diag;

	init(0);
	d->sequence = UINT32_MAX - 1;
	for (unsigned i = 0; i < 36; ++i) {
		now = 100 + i;
		data.common.op = i % 2 ? LORA_RADIO_OP_RX : LORA_RADIO_OP_RX_DUTY_CYCLE;
		packet_len = 20 + i;
		packet_start = i * 4;
		VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 32) == (int)MIN(packet_len, 32));
		const struct lr11xx_rx_event *e = &d->events[i % 32];
		VERIFY(e->seq == i - 1 && e->time_ms == now && e->length == packet_len);
		VERIFY(e->offset == packet_start && e->read_len == MIN(packet_len, 32));
		VERIFY(e->result == e->read_len && !!(e->flags & LR_RX_DUTY) == !(i % 2));
		VERIFY((e->flags & LR_RX_STANDBY_AFTER) && (e->flags & LR_RX_CRC_PRESENT));
		VERIFY(e->rssi == -106 && e->signal_rssi == -116 && e->snr_x4 == -41);
	}
	VERIFY(d->count == 32 && d->overwritten == 4 && d->next == 4 && d->events[4].seq == 3);
	VERIFY(d->accepted == 36 && !d->rejected && steps == 36 * 6 && info_reads == 36);
	for (int i = 0; i < 4; ++i) VERIFY(d->length_mod4[i] == 9);
	VERIFY(receive(LR11XX_SYSTEM_IRQ_CRC_ERROR, 32) == -EIO);
	VERIFY(!d->events[4].length && !d->events[4].read_len && !(d->events[4].flags & LR_RX_STATUS_VALID));
	return 0;
}

int lr11xx_test_diag_spi(void)
{
	struct lr11xx_rx_diag *d = &data.hal_ctx.diag;
	struct lr11xx_rx_event *e = d->events;

	for (unsigned i = 0; i <= 3; ++i) {
		init(0);
		bad_status = i;
		VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == 8);
		VERIFY(reads == MIN(i + 1, 3) && writes == reads);
		VERIFY(d->status_retry == reads - 1 && e->retries == d->status_retry);
		VERIFY(d->status_exhausted == (i == 3));
		VERIFY(!!(e->flags & LR_RX_STATUS_EXHAUSTED) == (i == 3));
		VERIFY(!i || (e->bad_opcode == 0x0204 && e->bad_stat1 == 4));
	}
	uint8_t buf[3], cmd[2] = {2, 4};
	bad_status = 10;
	VERIFY(!lr11xx_hal_read(&data.hal_ctx, cmd, 2, buf, 3));
	VERIFY(d->status_retry == 2 && d->status_exhausted == 1 && d->count == 1);
	for (int step = 3; step <= 6; ++step) {
		init(step);
		VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == -EIO);
		VERIFY(!extra && steps == step && d->rejected == 1 && !d->active);
		VERIFY(e->flags & LR_RX_BUSY_TIMEOUT);
		VERIFY(d->buffer_fail == (step == 5) && d->clear_fail == (step == 6));
		VERIFY(!!(e->flags & LR_RX_BUFFER_FAILED) == (step == 5));
		VERIFY(!!(e->flags & LR_RX_CLEAR_FAILED) == (step == 6));
	}
	return 0;
}

int lr11xx_test_diag_equivalence(void)
{
	for (unsigned retries = 0; retries <= 3; ++retries) {
		for (int failure = 0; failure <= 6; ++failure) {
			uint8_t buf[2][8] = {0};
			int16_t rssi[2] = {0};
			int8_t snr[2] = {0};
			int result[2] = {0};
			char before[sizeof(trace)];
			for (int i = 0; i < 2; ++i) {
				init(failure);
				raw_irq = LR11XX_SYSTEM_IRQ_RX_DONE;
				bad_status = retries;
				packet_start = 42;
				uint32_t irq;
				int rc = i ? lr11xx_irq_get(&dev, &irq) : plain_irq_get(&dev, &irq);
				VERIFY(rc == 0);
				if (irq) {
					result[i] = i ? lr11xx_rx_read_diag(&dev, irq, buf[i], 8, &rssi[i], &snr[i])
						      : plain_rx_read(&dev, irq, buf[i], 8, &rssi[i], &snr[i]);
				}
				if (!i) memcpy(before, trace, sizeof(trace));
			}
			VERIFY(!strcmp(before, trace) && result[0] == result[1]);
			VERIFY(rssi[0] == rssi[1] && snr[0] == snr[1] && !memcmp(buf[0], buf[1], 8));
			if (!failure && !retries) VERIFY(!strcmp(trace, "IAHLWRBC"));
		}
	}
	return 0;
}

int lr11xx_test_h1(void)
{
	struct lr11xx_rx_diag *d = &data.hal_ctx.diag;
	uint32_t seq, h1;
	/* Independent zlib values for repeated 0x2a bytes. */
	const uint32_t expected[] = {0x69f86448, 0x71d7179d, 0x87761eb5, 0xb2351746};

	init(0);
	VERIFY(!lr11xx_last_rx_crc(&dev, 20, &seq, &h1));
	d->sequence = UINT32_MAX;
	for (unsigned i = 0; i < 36; ++i) {
		packet_len = 20 + i % 4;
		packet_start = i * 4;
		VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 255) == (int)packet_len);
		VERIFY(lr11xx_last_rx_crc(&dev, packet_len, &seq, &h1));
		VERIFY(seq == i && h1 == expected[i % 4]);
		VERIFY(!lr11xx_last_rx_crc(&dev, packet_len - 1, &seq, &h1));
	}
	packet_len = 255;
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 255) == 255);
	VERIFY(lr11xx_last_rx_crc(&dev, 255, &seq, &h1) && h1 == 0x2d845a94);
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == 8);
	VERIFY(lr11xx_last_rx_crc(&dev, 8, &seq, &h1) && h1 == 0x059a5f42);
	d->active = true;
	VERIFY(!lr11xx_last_rx_crc(&dev, 8, &seq, &h1));
	init(5);
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == -EIO);
	VERIFY(!(d->events[0].flags & LR_RX_H1_VALID));
	VERIFY(!lr11xx_last_rx_crc(&dev, 8, &seq, &h1));
	init(6);
	VERIFY(receive(LR11XX_SYSTEM_IRQ_RX_DONE, 8) == -EIO);
	VERIFY((d->events[0].flags & LR_RX_H1_VALID) && d->events[0].h1 == 0x059a5f42);
	VERIFY(!lr11xx_last_rx_crc(&dev, 8, &seq, &h1));
	return 0;
}

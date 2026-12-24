// Fake radio bus. A timeout persists until reset. Count any intervening access.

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
#define lr11xx_rx_header_lacks_crc(d) false
#define lr11xx_radio_get_rx_buffer_status(c, s) ((s)->pld_len_in_bytes = 8, bus())
static const uint8_t packet_status[] = {213, 215, 233};
#define lr11xx_hal_read(c, p, n, b, m) ((void)(p), memcpy(b, packet_status, m), bus())
#define lr11xx_regmem_read_buffer8(c, b, i, n) ((void)(b), bus())
#define lr11xx_regmem_clear_rxbuffer(c) ((void)(c), bus())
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
};
struct lr11xx_data {
	struct {
		unsigned bandwidth;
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
	*p = LR11XX_SYSTEM_IRQ_HEADER_ERROR;
	return bus();
}
#define lr11xx_system_get_irq_status(c, p) read_irq(p)
#define lr11xx_system_clear_irq_status(c, m) ((void)(c), bus())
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
	now = slept = 0;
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
		VERIFY(lr11xx_rx_read(&dev, 2, NULL, 0, NULL, NULL) == -EIO);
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
	VERIFY(lr11xx_rx_read(&dev, LR11XX_SYSTEM_IRQ_RX_DONE, buf, sizeof(buf), &rssi, &snr) == 8);
	VERIFY(rssi == -106 && data.last_signal_rssi == -116 && data.last_snr_x4 == -41);
	VERIFY(steps == 4);
	init(2);
	VERIFY(lr11xx_rx_read(&dev, LR11XX_SYSTEM_IRQ_RX_DONE, buf, sizeof(buf), &rssi, &snr) == -EIO);
	return 0;
}

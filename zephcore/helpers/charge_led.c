/* SPDX-License-Identifier: MIT */
#include "charge_led.h"

#if DT_NODE_HAS_PROP(DT_ALIAS(charge_pwm_led), pwms)
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "charge_indicator.h"
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(charge_led);

static const struct pwm_dt_spec red = PWM_DT_SPEC_GET(DT_ALIAS(charge_pwm_led));
static const struct gpio_dt_spec power = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), external_power_gpios);
static const struct gpio_dt_spec done = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), charge_done_gpios);
static const struct gpio_dt_spec charging = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), charging_gpios);

static void update(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(indicator, update);

void charge_led_refresh(void)
{
	k_work_reschedule(&indicator, K_NO_WAIT);
}

static atomic_t dm_pending;
static atomic_t green_start;

void charge_led_heartbeat(void)
{
	atomic_set(&green_start, k_uptime_get_32());
	if (atomic_get(&dm_pending)) {
		charge_led_refresh();
	}
}

void charge_led_set_dm(bool pending)
{
	if (atomic_set(&dm_pending, pending) != pending) {
		charge_led_refresh();
	}
}

static void changed(const struct device *port, struct gpio_callback *cb, gpio_port_pins_t pins)
{
	charge_led_refresh();
}

static int init_inputs(void)
{
	static const struct gpio_dt_spec *const inputs[] = { &power, &done, &charging };
	static struct gpio_callback callbacks[ARRAY_SIZE(inputs)];

	if (!pwm_is_ready_dt(&red)) {
		return -ENODEV;
	}
	for (size_t i = 0; i < ARRAY_SIZE(inputs); i++) {
		const struct gpio_dt_spec *pin = inputs[i];

		if (!gpio_is_ready_dt(pin)) {
			return -ENODEV;
		}
		int rc = gpio_pin_configure_dt(pin, GPIO_INPUT);
		if (rc) {
			return rc;
		}
		gpio_init_callback(&callbacks[i], changed, BIT(pin->pin));
		rc = gpio_add_callback(pin->port, &callbacks[i]);
		if (rc) {
			return rc;
		}
		rc = gpio_pin_interrupt_configure_dt(pin, GPIO_INT_EDGE_BOTH);
		if (rc) {
			return rc;
		}
	}
	return 0;
}

static void update(struct k_work *work)
{
	static bool initialized;
	static int init_error;
	static enum charge_state previous;
	static uint32_t start;
	bool dm = false;
	enum charge_state state = CHARGE_OFF;

	/* The first master gate update follows loading the saved preferences. */
	if (!initialized) {
		init_error = init_inputs();
		initialized = true;
		if (init_error) {
			LOG_ERR("Charge LED init: %d", init_error);
		}
	}
	if (init_error) {
		return;
	}
	if (!zephcore_leds_disabled()) {
		int p = gpio_pin_get_dt(&power);
		int d = gpio_pin_get_dt(&done);
		int c = gpio_pin_get_dt(&charging);

		if (p < 0 || d < 0 || c < 0) {
			LOG_ERR("Charge inputs: %d %d %d", p, d, c);
		} else {
			state = charge_state_from_inputs(p, d, c);
			dm = charge_dm_visible(state, atomic_get(&dm_pending), zephcore_leds_hb_mode());
		}
	}
	uint32_t green = atomic_get(&green_start);
	uint32_t now = k_uptime_get_32();

	if (state != previous) {
		start = now;
		previous = state;
	}
	if (dm) {
		start = green;
	}
	struct charge_frame frame = charge_frame_at(state, now - start, dm);
	int rc = pwm_set_pulse_dt(&red, (uint64_t)red.period * frame.level / 255);

	if (rc) {
		LOG_ERR("Charge PWM: %d", rc);
		return;
	}
	/* Preserve any immediate refresh already queued by an input edge. */
	if (frame.next_ms) {
		k_work_schedule(&indicator, K_MSEC(frame.next_ms));
	}
}
#endif

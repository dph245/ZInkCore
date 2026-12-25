/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <zephyr/devicetree.h>

#if DT_NODE_HAS_PROP(DT_ALIAS(charge_pwm_led), pwms)
void charge_led_refresh(void);
void charge_led_heartbeat(void);
void charge_led_set_dm(bool pending);
#else
static inline void charge_led_refresh(void) {}
static inline void charge_led_heartbeat(void) {}
static inline void charge_led_set_dm(bool pending) { (void)pending; }
#endif

/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   100

/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)

/* The devicetree node identifier for the "sw0" alias. */
#define SW0_NODE DT_ALIAS(sw0)

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(SW0_NODE, gpios);

int main(void)
{
	int ret;
	int last_val = -1;    

	if (!gpio_is_ready_dt(&led) || !gpio_is_ready_dt(&button)) {
		return -1; //convention: 0 sucess neg error
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return -1;
	}

	ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
	if (ret < 0) {
		return -1;
	}

	while (1) {
		bool val = gpio_pin_get_dt(&button);
		gpio_pin_set_dt(&led,val);

		if (val != last_val) {                /* print only on change */
			printf("Button %s, LED %s\n",
			       val ? "pressed" : "released",
			       val ? "ON" : "OFF");
			last_val = val;
		}
		k_msleep(SLEEP_TIME_MS);
	}
	return 0;
}

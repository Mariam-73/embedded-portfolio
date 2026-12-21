/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/sys/printk.h>

/* The devicetree node identifier for the "max30102". */
#define MAX_NODE DT_NODELABEL(max30102)
static const struct i2c_dt_spec dev_max = I2C_DT_SPEC_GET(MAX_NODE);

#define REG_PART_ID 0xFF
#define REG_PART_ID_VAL 0x15

#define REG_MODE_CONFIG 0x09
#define RESET 0x40

static int max_write(uint8_t reg, uint8_t value)
{
	uint8_t buf[2] = {reg, value};
	return i2c_write_dt(&dev_max, buf, sizeof(buf));
}

static int max_read(uint8_t reg, uint8_t *value)
{
    /* write the register number, then (repeated START) read 1 byte back */    
	return i2c_write_read_dt(&dev_max, &reg, 1, value, 1);
}



int main(void)
{
	if (!i2c_is_ready_dt(&dev_max)) {
		printk("I2C bus %s is not ready\n", dev_max.bus->name);
		return -1; //convention: 0 sucess neg error
	}

	uint8_t id = 0;
	if (max_read(REG_PART_ID, &id) !=0) {
		printk("No answer from the sensor\n");  
		return -1;
	}

	printk("PART_ID = 0x%02x\n", id);

	if (id != REG_PART_ID_VAL) {
		printk("Wrong chip ID");
		return -1;
	}
	uint8_t mode;
	max_write(REG_MODE_CONFIG, RESET);        // 1. start the reset
	do {
		k_msleep(1);                         // 2. wait 1 ms
		max_read(REG_MODE_CONFIG, &mode);    // 3. read the register back
	} while (mode & RESET);                   // 4. still 1? go back to step 2
	
	return 0;
}

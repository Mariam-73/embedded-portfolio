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

#define REG_MODE 0x09
#define MODE_RESET 0x40
#define MODE_SPO2 0x03 

#define REG_INT_STAT1 0x00
#define REG_INT_STAT2 0x01

#define REG_SPO2 0x0A
#define VAL_SPO2 0b00101111 /* 0 | 01 = 4096 nA | 011 = 400 sps | 11 = 411 us, 18-bit */

#define REG_LED1_PA  0x0C   /* red */
#define REG_LED2_PA  0x0D   /* IR */
#define VAL_LED_PA   0x1F   /* 6.2 mA */

#define REG_FIFO 0x08
#define VAL_FIFO 0b01011111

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

/* Read a register back and check it holds the value we wrote */
static void check_reg(uint8_t reg, uint8_t expected)
{
	uint8_t v = 0;

	max_read(reg, &v);
	printk("reg 0x%02x = 0x%02x %s\n", reg, v, (v == expected) ? "OK" : "<-- MISMATCH");
}

int main(void)
{

	// Check if sensor is attached and working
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

	// Reset the sensor
	uint8_t mode;
	max_write(REG_MODE, MODE_RESET);        // 1. start the reset
	do {
		k_msleep(1);                         // 2. wait 1 ms
		max_read(REG_MODE, &mode);    // 3. read the register back
	} while (mode & MODE_RESET);                   // 4. still 1? go back to step 2
	
	uint8_t int1;
	max_read(REG_INT_STAT1, &int1);
	uint8_t int2;
	max_read(REG_INT_STAT2, &int2);

	max_write(0x04, 0); 
	max_write(0x05, 0);
	max_write(0x06, 0);
	
	max_write(REG_FIFO, VAL_FIFO);
	check_reg(REG_FIFO, VAL_FIFO);

	max_write(REG_SPO2, VAL_SPO2);
	check_reg(REG_SPO2, VAL_SPO2);

	max_write(REG_LED1_PA, VAL_LED_PA);
	check_reg(REG_LED1_PA, VAL_LED_PA);
	
	max_write(REG_LED2_PA, VAL_LED_PA);
	check_reg(REG_LED2_PA, VAL_LED_PA);
	
	max_write(REG_MODE, MODE_SPO2);
	check_reg(REG_MODE, MODE_SPO2);


	return 0;
}

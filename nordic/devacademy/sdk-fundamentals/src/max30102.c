#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/logging/log.h>
#include "max30102.h"

LOG_MODULE_REGISTER(max30102, LOG_LEVEL_INF);

static const struct i2c_dt_spec dev_max = I2C_DT_SPEC_GET(DT_NODELABEL(max30102));

#define PART_ID_VALUE     0x15
#define MODE_RESET        0x40   /* bit 6, self-clearing (p. 18) */
#define MODE_SPO2         0x03   /* 011 = red + IR */
#define RESET_TIMEOUT_MS  100

struct reg_val {
	uint8_t reg;
	uint8_t val;
};

/* Settings, written in this order. Mode is last: it starts sampling. */
static const struct reg_val config[] = {
	{ MAX30102_REG_FIFO_WR_PTR, 0x00 },
	{ MAX30102_REG_OVF_COUNTER, 0x00 },
	{ MAX30102_REG_FIFO_RD_PTR, 0x00 },
	{ MAX30102_REG_FIFO_CONFIG, 0b01011111 },  /* avg 4 | rollover | A_FULL 15 */
	{ MAX30102_REG_SPO2_CONFIG, 0b00101111 },  /* 4096 nA | 400 sps | 411 us */
	{ MAX30102_REG_LED1_PA,     0x1F },        /* 6.2 mA */
	{ MAX30102_REG_LED2_PA,     0x1F },        /* 6.2 mA */
	{ MAX30102_REG_MODE_CONFIG, MODE_SPO2 },
};

static uint8_t fifo_buf[32 * 6];

int max30102_write_reg(uint8_t reg, uint8_t value)
{
	return i2c_reg_write_byte_dt(&dev_max, reg, value);
}

int max30102_read_reg(uint8_t reg, uint8_t *value)
{
	return i2c_reg_read_byte_dt(&dev_max, reg, value);
}

static int max30102_reset(void)
{
	uint8_t mode;
	int ret = max30102_write_reg(MAX30102_REG_MODE_CONFIG, MODE_RESET);

	if (ret) {
		return ret;
	}
	for (int i = 0; i < RESET_TIMEOUT_MS; i++) {
		k_msleep(1);
		ret = max30102_read_reg(MAX30102_REG_MODE_CONFIG, &mode);
		if (ret) {
			return ret;
		}
		if (!(mode & MODE_RESET)) {
			return 0;                 /* reset finished */
		}
	}
	return -ETIMEDOUT;
}

int max30102_init(void)
{
	uint8_t v;
	int ret;

	if (!i2c_is_ready_dt(&dev_max)) {
		LOG_ERR("I2C bus %s not ready", dev_max.bus->name);
		return -ENODEV;
	}

	ret = max30102_read_reg(MAX30102_REG_PART_ID, &v);
	if (ret) {
		LOG_ERR("No answer from sensor (%d)", ret);
		return ret;
	}
	if (v != PART_ID_VALUE) {
		LOG_ERR("Wrong chip ID: 0x%02x", v);
		return -ENODEV;
	}
	LOG_INF("PART_ID = 0x%02x", v);

	ret = max30102_reset();
	if (ret) {
		LOG_ERR("Reset failed (%d)", ret);
		return ret;
	}

	/* reading the status registers clears old flags (p. 12) */
	max30102_read_reg(MAX30102_REG_INT_STAT1, &v);
	max30102_read_reg(MAX30102_REG_INT_STAT2, &v);

	for (size_t i = 0; i < ARRAY_SIZE(config); i++) {
		ret = max30102_write_reg(config[i].reg, config[i].val);
		if (ret) {
			LOG_ERR("Write 0x%02x failed (%d)", config[i].reg, ret);
			return ret;
		}
		max30102_read_reg(config[i].reg, &v);
		if (v != config[i].val) {
			LOG_ERR("Reg 0x%02x = 0x%02x, expected 0x%02x",
				config[i].reg, v, config[i].val);
			return -EIO;
		}
	}

	LOG_INF("Configured: SpO2 mode, 100 samples/s");
	return 0;
}

int max30102_read_fifo(void)
{
	uint8_t wr, rd, ovf;

	max30102_read_reg(MAX30102_REG_FIFO_WR_PTR, &wr);
	max30102_read_reg(MAX30102_REG_OVF_COUNTER, &ovf);
	max30102_read_reg(MAX30102_REG_FIFO_RD_PTR, &rd);

	uint8_t num = (wr - rd) & 0x1F;	/* & 0x1F handles wrap-around */

	if (ovf > 0) {
		LOG_WRN("FIFO overflow: %u samples lost", ovf);
		max30102_write_reg(MAX30102_REG_FIFO_RD_PTR, wr);  /* oldest sample is at WR */
		num = 32;
	}
	LOG_INF("WR=%2u RD=%2u OVF=%2u -> waiting=%2u", wr, rd, ovf, num);
	
    if (num == 0) {
		return 0;			/* nothing to read */
	}

	/* Step 10b: read num samples, 6 bytes each */
	int ret = i2c_burst_read_dt(&dev_max, MAX30102_REG_FIFO_DATA, fifo_buf, num * 6);
    LOG_HEXDUMP_INF(fifo_buf, num * 6, "FIFO bytes:");
	for (int i = 0; i < num; i++) {
		uint8_t *s = &fifo_buf[i * 6];		/* start of sample i */

		uint32_t red = (((uint32_t)s[0] << 16) | ((uint32_t)s[1] << 8) | s[2]) & 0x3FFFF;
		uint32_t ir  = (((uint32_t)s[3] << 16) | ((uint32_t)s[4] << 8) | s[5]) & 0x3FFFF;

		LOG_INF("sample %2d: red=%6u ir=%6u", i, red, ir);
	}
	if (ret) {
		LOG_ERR("FIFO read failed (%d)", ret);
		return ret;
	}

	/* test only: what the pointers look like now */
	max30102_read_reg(MAX30102_REG_FIFO_WR_PTR, &wr);
	max30102_read_reg(MAX30102_REG_OVF_COUNTER, &ovf);
	max30102_read_reg(MAX30102_REG_FIFO_RD_PTR, &rd);
	LOG_INF("after:  WR=%2u RD=%2u OVF=%2u", wr, rd, ovf);

    return num;

}
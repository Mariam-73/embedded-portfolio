#ifndef MAX30102_H
#define MAX30102_H

#include <stdint.h>

/* Register map (datasheet pp. 10-11) */
#define MAX30102_REG_INT_STAT1    0x00
#define MAX30102_REG_INT_STAT2    0x01
#define MAX30102_REG_FIFO_WR_PTR  0x04
#define MAX30102_REG_OVF_COUNTER  0x05
#define MAX30102_REG_FIFO_RD_PTR  0x06
#define MAX30102_REG_FIFO_DATA    0x07
#define MAX30102_REG_FIFO_CONFIG  0x08
#define MAX30102_REG_MODE_CONFIG  0x09
#define MAX30102_REG_SPO2_CONFIG  0x0A
#define MAX30102_REG_LED1_PA      0x0C   /* red */
#define MAX30102_REG_LED2_PA      0x0D   /* IR */
#define MAX30102_REG_PART_ID      0xFF

int max30102_init(void);
int max30102_read_reg(uint8_t reg, uint8_t *value);
int max30102_write_reg(uint8_t reg, uint8_t value);
int max30102_read_fifo(void);

#endif /* MAX30102_H */
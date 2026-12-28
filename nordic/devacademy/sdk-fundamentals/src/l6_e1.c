#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "max30102.h"

int main(void)
{
	int ret = max30102_init();

	if (ret) {
		printk("MAX30102 init failed: %d\n", ret);
		return ret;
	}
	printk("MAX30102 ready\n");


	/* Test 1: normal, check every 100 ms */
	for (int i = 0; i < 5; i++) {
		k_msleep(100);
		max30102_read_fifo();
	}

	/* Test 2: overflow, wait 1 s so the FIFO overfills */
	k_msleep(1000);
	max30102_read_fifo();

	return 0;
}
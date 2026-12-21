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
	return 0;
}
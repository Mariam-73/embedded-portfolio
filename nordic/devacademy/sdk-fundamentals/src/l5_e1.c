#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>

#define SLEEP_TIME_MS      1000
#define RECEIVE_BUFF_SIZE  10     /* RX buffer size in bytes */
#define RECEIVE_TIMEOUT    100    /* RX timeout in microseconds */

/* LEDs 1-3 from the devicetree aliases */
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios);
static const struct gpio_dt_spec led2 = GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios);

/* Handle to UART0 */
const struct device *uart = DEVICE_DT_GET(DT_NODELABEL(uart0));

/* Message sent once at start-up */
static uint8_t tx_buf[] = {"nRF Connect SDK Fundamentals Course\r\n"
			   "Press 1-3 on your keyboard to toggle LEDS 1-3 on your development kit\r\n"};

/* Buffer the UART fills with received characters */
static uint8_t rx_buf[RECEIVE_BUFF_SIZE] = {0};

/* UART callback: called by the driver when something happens */
static void uart_cb(const struct device *dev, struct uart_event *evt, void *user_data)
{
	switch (evt->type) {

	case UART_RX_RDY:
		/* Data received: react only to single characters */
		if ((evt->data.rx.len) == 1) {
			if (evt->data.rx.buf[evt->data.rx.offset] == '1') {
				gpio_pin_toggle_dt(&led0);
			} else if (evt->data.rx.buf[evt->data.rx.offset] == '2') {
				gpio_pin_toggle_dt(&led1);
			} else if (evt->data.rx.buf[evt->data.rx.offset] == '3') {
				gpio_pin_toggle_dt(&led2);
			}
		}
		break;

	case UART_RX_DISABLED:
		/* Receiving stopped (buffer full): start it again */
		uart_rx_enable(dev, rx_buf, sizeof(rx_buf), RECEIVE_TIMEOUT);
		break;

	default:
		break;
	}
}

int main(void)
{
	int ret;

	/* Check the UART driver started */
	if (!device_is_ready(uart)) {
		printk("UART device not ready\r\n");
		return -1;
	}

	/* Check the GPIO drivers for the LEDs started */
	if (!gpio_is_ready_dt(&led0) || !gpio_is_ready_dt(&led1) || !gpio_is_ready_dt(&led2)) {
		return -1;
	}

	/* Configure the LEDs as outputs, starting on */
	ret = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return -1;
	}
	ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return -1;
	}
	ret = gpio_pin_configure_dt(&led2, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return -1;
	}

	/* Register the UART callback */
	ret = uart_callback_set(uart, uart_cb, NULL);
	if (ret) {
		return -1;
	}

	/* Send the welcome message (asynchronously) */
	ret = uart_tx(uart, tx_buf, sizeof(tx_buf), SYS_FOREVER_US);
	if (ret) {
		return -1;
	}

	/* Start receiving into rx_buf */
	ret = uart_rx_enable(uart, rx_buf, sizeof(rx_buf), RECEIVE_TIMEOUT);
	if (ret) {
		return -1;
	}

	while (1) {
		k_msleep(SLEEP_TIME_MS);
	}
}
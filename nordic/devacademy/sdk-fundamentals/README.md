# nRF Connect SDK Fundamentals: exercises

Exercises from Nordic DevAcademy's nRF Connect SDK Fundamentals course,
on the nRF52 DK (nRF52832) with nRF Connect SDK v3.4.3.

**How to build an exercise:** set `EXERCISE` in `CMakeLists.txt`
(e.g. `set(EXERCISE l2_e1)`), then build and flash.

| Exercise | What it does | Source |
|---|---|---|
| L1 | Blinky: LED1 toggles every 100 ms | `src/l1_e2.c` |
| L2 E1 | Button controls LED (polling) | `src/l2_e1.c` |
| L2 E2 | Button controls LED (interrupt) | `src/l2_e2.c` |
| L5 | Control LEDs 1–3 from the keyboard over UART (async API) | `src/l5_e1.c` |
| L6 | I2C: read MAX30102  `src/l6_e1.c` |
| L7 | Threads: two threads at the same priority, starvation, time slicing | `src/l7_e1.c` |
---

## L1: Blinky

LED1 (P0.17) toggled every 100 ms, measured with a logic analyzer.

![Hardware setup](docs/l1_e2_setup.jpeg)

![Logic analyzer capture of P0.17](docs/l1_e2_logic_analyzer.png)

---

## L2 E1: Button controls LED (polling)

Button 1 (P0.13) is read every 100 ms; LED1 (P0.17) follows it.

| Released | Pressed |
|---|---|
| ![LED off](docs/l2_e1_button_released.jpeg) | ![LED on](docs/l2_e1_button_pressed.jpeg) |

![Logic analyzer: LED while pressing the button](docs/l2_e1_logic_analyzer.png)

**Observation:** the LED only changes when the loop reads the button, so edges land on a ~100 ms grid (gaps of 100, 200, 300 ms…). 

## L2 E2: Button toggles LED (interrupt)

Button 1 triggers a GPIO interrupt; the callback toggles LED1. `main()` sleeps (`k_sleep(K_FOREVER)`).

![Logic analyzer: LED toggling on each press](docs/l2_e2_logic_analyzer.png)

**Observation:** the LED flips at the exact moment of each press (gaps of ~1.2–2.6 s, no 100 ms grid), with no polling delay and no missed presses. The CPU stays asleep between presses.

---

## L5: Controlling LEDs through UART

At start-up the board sends a welcome message with `uart_tx()`. `uart_rx_enable()` then
receives characters in the background (EasyDMA). Typing `1`, `2` or `3` in the terminal
toggles LED1 (P0.17), LED2 (P0.18) or LED3 (P0.19) in the `UART_RX_RDY` callback.

**Config:** `CONFIG_SERIAL=y`, `CONFIG_UART_ASYNC_API=y`

![Serial terminal: welcome message sent with uart_tx()](docs/l5_e1_serial_output.png)

Note: the welcome message appears before the boot banner. The banner goes through the
deferred logger (`CONFIG_LOG=y`), while `uart_tx()` writes directly to UART0.

![Logic analyzer: LEDs 1-3 toggled from the keyboard](docs/l5_e1_logic_analyzer.png)

**Observation:** each key press toggles only its own LED (LEDs are active-low: low = on).
Typing 1, 2, 3 twice each toggles each LED on and off; typing 1-2-3 quickly turns all three
on in sequence.

## L6: I2C with the MAX30102

Used my own MAX30102 heart-rate sensor instead of the course's BME280, and read its PART_ID register to check the I2C connection.

**Wiring:** VIN → VDD, GND → GND, SCL → P0.27, SDA → P0.26 (board's default I2C0 pins, so no pinctrl needed).

**Address:** the datasheet gives 0xAE (write) / 0xAF (read). Zephyr uses the 7-bit address: **0x57**.

**Result:** `PART_ID = 0x15` ✓

![I2C read of PART_ID](docs/l6_e1_logic_analyzer.png)

PulseView decode: address 0x57 + W → register 0xFF → repeated START → address 0x57 + R → **0x15**. Clock 100 kHz.

- **SCL (D1)** is the clock, driven by the nRF52. It says *when* to read the data.
- **SDA (D3)** is the data. A bit is read while SCL is **high** (high = 1, low = 0). SDA only changes while SCL is low.
- **Exception:** if SDA changes *while SCL is high*, it's a special signal, not data. Falling = **Start**, rising = **Stop**.
- **9 clock pulses per byte:** 8 data bits + 1 ACK. On the 9th pulse, SDA low = ACK ("got it") and SDA high = NACK ("stop").

### Reset

Before configuring, the sensor is reset to a known state: write **0x40** (bit 6 = RESET) to MODE_CONFIG (0x09), then read it back until bit 6 clears itself.

![Reset sequence](docs/l6_e1_reset.png)

Capture: read PART_ID (0x15) → write 0x09 ← 0x40 (no repeated START: a write only goes one way) → 1 ms wait → read 0x09 = **0x00**. The reset finished within 1 ms, so the loop ran once.


### Debugging the FIFO read

**1. WR moved by about 10 every loop**
- Saw: `WR=10 → 20 → 31` with nothing reading the FIFO.
- Why: 400 samples/s with averaging of 4 = 100 samples/s, and the loop ran every ~101.7 ms
  (from the log timestamps), so 10 or 11 new samples each time.

**2. Overflow**
- Saw: `WR=10 RD=0 OVF=10`, then `WR=20 RD=0 OVF=20`, then
  `WR=28 RD=0 OVF=31`. WR kept moving, RD stayed at 0, and OVF stopped at 31.
- Cause: with rollover on, the FIFO keeps overwriting the oldest samples. Waiting samples = `WR − RD` gave 10, 20
  and 28 instead of 32.
- Fix: check `ovf > 0`. Then the FIFO is full and the oldest sample is at WR, so write WR
  into RD and read all 32.

**3. Values over the 18-bit maximum with a finger on**
- Saw: bytes `15 83 c7` → 1,409,991. The maximum for 18 bits is 262,143.
- Cause: the top 6 bits of the first byte weren't 0 (`0x15` = bits 20, 18 and 16 set). Without
  a finger the first byte was `00`.
- Fix: mask with `0x3FFFF` → 99,271.


**4. ADC values**

- 1 count = 4096 nA / 262,144 = 15.625 pA, from SPO2_CONFIG in `max30102.c`:

```
MAX30102_REG_SPO2_CONFIG, 0b00101111   /* 0 | 01: 4096 nA | 011: 400 sps | 11: 411 us, 18-bit */
```



| | Reading | Photodiode current | % of full scale |
|---|---|---|---|
| Finger on, red | ~103,000 | ~1,609 nA | 39% |
| Finger on, IR | ~126,000 | ~1,969 nA | 48% |
| Finger off, red | ~945 | ~15 nA | 0.4% |
| Finger off, IR | ~690 | ~11 nA | 0.3% |

- both channels sit at 39–48% of full scale with a finger on, so the current settings (4096 nA range, 6.2 mA LEDs) work. No reconfiguration needed.

## L7: Threads


- Nothing printed at first. With `CONFIG_LOG=y` (from Lesson 4), printk goes through the deferred
  logger, and thread0 never gave up the CPU, so the low-priority logging thread never ran.
  Fixed with `CONFIG_LOG_PRINTK=n`.
- Then both threads printed in bursts instead of only thread0. In SDK v3.4.3 time
  slicing is on by default (`CONFIG_TIMESLICE_SIZE=20`), so same-priority threads swap every 20 ms.
  Set `CONFIG_TIMESLICE_SIZE=0` to get the course's result.


- work queue thread:

1. `offload_function()` calls `emulate_work()`. Needed because the work queue only calls functions of the form `void f(struct k_work *)`.
2. `k_work_queue_start(&offload_work_q, ...)` starts the work queue thread (own stack `my_stack_area`, priority `WORKQ_PRIORITY`).
3. `k_work_init(&my_work.work, offload_function)` links the job to its function.
4. In the loop, thread0 calls `k_work_submit_to_queue(&offload_work_q, &my_work.work)`, which adds `my_work.work` to `offload_work_q` and returns immediately. The work queue thread then runs `offload_function()` when thread0 and thread1 aren't using the CPU, which calls `emulate_work()`.
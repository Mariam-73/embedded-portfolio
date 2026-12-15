# nRF Connect SDK Fundamentals: exercises

Exercises from Nordic DevAcademy's nRF Connect SDK Fundamentals course,
on the nRF52 DK (nRF52832) with nRF Connect SDK v3.4.3.

**How to build an exercise:** set `EXERCISE` in `CMakeLists.txt`
(e.g. `set(EXERCISE l2_e1)`), then build and flash.

| Exercise | What it does | Source |
|---|---|---|
| L1 E2 | Blinky: LED1 toggles every 100 ms | `src/l1_e2.c` |
| L2 E1 | Button controls LED (polling) | `src/l2_e1.c` |
| L2 E2 | Button controls LED (interrupt) | `src/l2_e2.c` |

---

## L1 E2: Blinky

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
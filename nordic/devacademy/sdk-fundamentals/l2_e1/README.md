# Lesson 2, Exercise 1: Button controls LED (polling)

Button 1 (P0.13) is read every 100 ms; LED1 (P0.17) follows it.

| Released | Pressed |
|---|---|
| ![LED off](docs/button_released_led_off.jpeg) | ![LED on](docs/button_pressed_led_on.jpeg) |

![Logic analyzer: button and LED](docs/button_led_logic_analyzer.png)

**Observation:** the LED only changes when the loop reads the button, so edges land on a ~100 ms grid (gaps of 100, 200, 300 ms…). 
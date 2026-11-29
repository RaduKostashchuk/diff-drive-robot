## 1. Overview

Diff-drive robot. In development. Built on top of stm32-motor-controller [stm32-motor-controller](https://github.com/RaduKostashchuk/stm32-motor-controller). Stages: firmware → mechanics → ROS2 → SLAM → Nav2

---

## 2. Hardware
| Unit | Model | Purpose |
|---|---|---|
| MCU | NUCLEO-G474RE | Control |
| Motor | JGA25-370B (12V, with gear (45:1, rpm range: 5 - 95) and encoder) | Drive |
| Driver | TB6612-V2 (dual H-bridge, 3.2A) | Motor control |
| Encoder | Embedded, 1980 ticks/rev | Motor feedback |
| Voltage divider | Custom | Voltage monitoring |

**Connection layout:**
- Encoder 1 channel A - STM PA0
- Encoder 1 channel B - STM PA1
- Encoder 2 channel A - STM PC12
- Encoder 2 channel B - STM PB2
- Driver motor 1 PWM - STM PC0
- Driver motor 1 direction 1 - STM PA5
- Driver motor 1 direction 2 - STM PA6
- Driver motor 2 PWM - STM PA9
- Driver motor 2 direction 1 - STM PA7
- Driver motor 2 direction 2 - STM PB6
- Voltage divider output - STM PC1
- Power supply for motor and MCU board (J5 at E5V) provided by 3S 18650 assembly via HXYP-TY-T20 BMS.
- Commands and telemetry exchange goes via CN1 micro Usb connector of MCU board.

**Timers**
- TIM1: CH1, PSC 32, ARR 255 - PWM for motor 1 power (PWM frequency: 20 KHz; PWM range: 0 - 255).
- TIM1: CH2, PSC 32, ARR 255 - PWM for motor 2 power (PWM frequency: 20 KHz; PWM range: 0 - 255).
- TIM2: CH1, CH2, 2x encoder mode - master timer for drive 1 velocity estimation.
- TIM5: CH1, CH2, 2x encoder mode - master timer for drive 2 velocity estimation.
- TIM3: PSC 99, ARR 65535 - slave reset mode with input capture at ch1. Slave timer for t-method speed estimation drive 1.
- TIM4: PSC 99, ARR 65535 - slave reset mode with input capture at ch1. Slave timer for t-method speed estimation drive 2.
- TIM6: PSC: 1699, ARR: 4999 - hardware timer for PID controller execution
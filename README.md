## 1. Overview

Diff-drive robot. In development. Built on top of stm32-motor-controller [stm32-motor-controller](https://github.com/RaduKostashchuk/stm32-motor-controller). Stages: firmware → mechanics → ROS2 → SLAM → Nav2

---

## 2. Architecture

**Layers:**

Application functions spreaded across several layers.
Main application layer is responsible for^
- UART communication with PC for commands and telemetry exchange
- Other layers orchestration

Other application layers are independent (no mutual dependencies) from each other and HAL.

![Application architecture](docs/app_arch.png)

**Key points:**
- **TIM encoder mode** - 2х quadrature encoder mode
- **UART reader FSM** — Idle / Reading / Discarding - for supporting command batching and symbol by symbol command transmission
- **Hardware PID timer** — controller module runs at 100 Hz in ISR context
- **UART DMA RX TX** - CPU offload

Master timers TIM2/5 (2x encoder) generate TRGO on each A-edge. Slave TIM3/4 timers reset on TRGO and capture the previous counter value in CCR1. 
The captured value is the time between consecutive encoder edges. Sliding average over 22 edges (one full quadrature cycle) cancels disc eccentricity harmonics, giving residual ±0.3% RPM. 

---

## 3. Hardware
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

---

## 4. Kinematics & Odometry

### Coordinate convention (ROS REP-103)
- `x` — forward (direction at boot), `y` — left, `θ` — CCW from `x`
- `θ` normalized to `[-π, π]`
- Origin = robot pose at `odometry_init()`. Relative, not world frame.
- Units: `x, y` — meters, `θ` — radians

### DRIVE command

DRIVE <v_mps> <omega_rad_s>

Translates a robot-level velocity into per-motor RPM targets. Both motors switch to `VEL` mode (FF + PID still active — no bypass).

**Inverse kinematics:**
```
v_r = v + ω·L/2
v_l = v − ω·L/2
rpm = 60·v / (2π·R)
```

**Clamp (|rpm| > MAX_WHEEL_RPM):** both wheels scaled by the same coefficient `k = MAX / max(|rpm_l|, |rpm_r|)`. Arc (ratio `rpm_r/rpm_l`) is preserved, robot moves slower than requested → ACK `OK CLAMPED`.

**Deadband (0 < |rpm| < MIN_WHEEL_RPM):** wheel snapped to 0 → ACK `OK DEADBAND`. Arc is **not** preserved (robot pivots around the stalled wheel). Trade-off, see Limitations.

**ACK:** `OK` / `OK CLAMPED` / `OK DEADBAND` / `OK CLAMPED DEADBAND`.

### Odometry
Consumes **encoder positions** (`dpos`), not velocity — position is a clean integrator, velocity carries estimation noise.

Called from main loop at 100 Hz (flag from TIM6 ISR, **not** in ISR — no float in interrupt context).

**Per tick:**
```
Δs_l = dpos_l · (2πR / TICKS_PER_REV)
Δs_r = dpos_r · (2πR / TICKS_PER_REV)
Δs = (Δs_r + Δs_l) / 2
Δθ = (Δs_r − Δs_l) / L
θ_mid = θ + Δθ/2
x += Δs · cos(θ_mid)
y += Δs · sin(θ_mid)
θ = normalize(θ + Δθ) // wrap to [-π, π]
```

Chord approximation (no `sinc`). Error at 100 Hz / Δθ≈0.01 rad is ~4·10⁻⁶ — negligible.

**`ODOM_RESET`:** zeroes `{x, y, θ}`, does **not** touch encoder counters (`pos_l/pos_r`). Sets current position as new origin.

### Telemetry
```
T:<ts>,<motor1 block>,<motor2 block>,<x>,<y>,<θ>,<vbat>
```
### `robot_config.h`
```
WHEEL_BASE 0.2f
WHEEL_R 0.0335f
MAX_WHEEL_RPM 90.0f
MIN_WHEEL_RPM 10.0f
```
---

## 5. Results

Verified on hardware with wheels off the ground (motors fixed, no chassis yet). Both tests use closed-loop `VEL` mode (FF + PI), `DRIVE` command over serial.

### Straight line — `DRIVE 0.2 0`
```
Target: v = 0.2 m/s, ω = 0
Targets: L = +57.0 RPM, R = +57.0 RPM (ACK: OK)
```
| Metric | Value | Expected |
|---|---|---|
| Tracking (both wheels) | 56–57 RPM | 57 RPM |
| x over 0.65 s | 0.00 → 0.12 m | ~0.13 m (ramp-up) |
| y drift | ≈ 0 | 0 |
| θ drift | +0.01 rad (~0.6°) | 0 |
| Δpos_l / Δpos_r | 545 / 554 ticks | equal |

`Δpos` mismatch (~1.65%) is the source of θ drift — motors are not identical. Over 10 s of straight driving, extrapolates to ~8.6°. Fixed by BNO085 yaw fusion at Stage 6 (IMU).

### Spin in place — `DRIVE 0 0.5`
```
Target: v = 0, ω = 0.5 rad/s
Targets: L = −14.25 RPM, R = +14.25 RPM (ACK: OK)
```
| Metric | Value | Expected |
|---|---|---|
| x, y | 0.00 / 0.00 | 0 (no false drift) |
| θ rate | 0.489 rad/s | 0.5 rad/s (−2%) |
| θ wrap | +3.14 → −3.14 → −2.86 | continuous, no jump |
| Tracking settle time | ~250 ms | — |

θ normalization confirmed: crossing `+π` wraps to `−π` without discontinuity. Right wheel spins up faster than left in the first ~250 ms (physical asymmetry); θ rate is slightly high during that transient.

### Summary
| Check | Status |
|---|---|
| Inverse kinematics (`DRIVE`) | ✅ |
| Clamp preserves arc (`OK CLAMPED`) | ✅ tested at parser level |
| Deadband (`OK DEADBAND`) | ✅ tested at parser level |
| Odometry straight / spin | ✅ |
| θ normalization | ✅ |
| `ODOM_RESET` | ✅ |

---

## 6. Testing

Unit tests for host execution (Unity): **161**.

| Module | Tests | Coverage |
|---|---|---|
| format | 46 | INT32_MIN, float rounding, NULL guards, buffer overflow |
| parser | 42 | Valid/invalid commands, long tokens, edge whitespace |
| reader | 11 | FSM, ring buffer, multi-command, discard, CR/LF |
| estimator m-method + t-method | 20 | Bidirectional, glitch rejection, boundary, recovery |
| velocity controller | 13 | P/I/D, anti-windup (both directions), deadband, saturation |
| position controller | 8 | P, deadband |
| kinematic | 12 | forward, inverse, clamping, deadband |
| odometry | 12 | forward, backward, spinning, theta normalizing, arc |

Run: `cd test && make test`

---

## 7. Limitations

Deadband (MIN_WHEEL_RPM) exists due to static friction. If wheel target rpm falls below, it get clamped to 0, so trajectory doesnt stay the same - robot starts spin over one stale wheel. It is reasonable trade-off, because teleop smoothness more significant then trajectory correctness at low speed.

When calculated motor speed exceeds MAX_WHEEL_RPM both wheels scaled by same coefficient to preserve trajectory.
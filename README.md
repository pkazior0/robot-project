# Mobile robot with telemetry (STM32 + ESP32)
  
### 💻 Used tools:
![C](https://img.shields.io/badge/-%2300599C.svg?style=flat&logo=c&logoColor=white)
![C++](https://img.shields.io/badge/-00599C?style=flat-square&logo=c%2B%2B&logoColor=white)
![Makefile](https://img.shields.io/badge/-%23A42E2B?style=flat&logo=gnu&logoColor=white)
<img src="https://cdn.jsdelivr.net/gh/devicons/devicon/icons/vscode/vscode-original.svg" height="20" alt="VS Code">
![STM32](https://img.shields.io/badge/-03234B?style=flat&logo=STMicroelectronics&logoColor=white)
![ESP32](https://img.shields.io/badge/-black?style=flat&logo=Espressif&logoColor=#E7352C)
![Python](https://img.shields.io/badge/-3670A0?style=flat&logo=python&logoColor=ffdd54)
![FreeRTOS](https://img.shields.io/badge/FreeRTOS-5A9E3C?style=flat)
![MQTT](https://img.shields.io/badge/-660066?style=flat&logo=mqtt&logoColor=white)
![Docker](https://img.shields.io/badge/-2496ED?style=flat&logo=docker&logoColor=white)
![Grafana](https://img.shields.io/badge/-F46800?style=flat&logo=grafana&logoColor=white)

[![CI](https://img.shields.io/github/actions/workflow/status/pkazior0/robot-project/ci.yml?label=CI&logo=github)](https://github.com/pkazior0/robot-project/actions/workflows/ci.yml)
[![CD](https://img.shields.io/github/actions/workflow/status/pkazior0/robot-project/release.yml?label=CD&logo=github)](https://github.com/pkazior0/robot-project/actions/workflows/release.yml)
[![Release](https://img.shields.io/github/v/release/pkazior0/robot-project?logo=github)](https://github.com/pkazior0/robot-project/releases)


Two-wheel differential-drive robot built as an embedded portfolio project.
**Bare-metal C on STM32** (CMSIS registers only, no HAL, own Makefile): closed-loop wheel speed control,
gyro heading control and a safety state machine. **ESP32 with FreeRTOS** adds phone control over WiFi
and MQTT telemetry to a **Grafana dashboard** on the PC. Measured and documented step by step on real hardware,
with unit tests and CI/CD.

# Highlights

- **Whole project built from only had stuff**
- **Bare-metal STM32L476** at 80 MHz: clock, SysTick, GPIO, USART, TIM PWM, TIM input capture, ADC, I2C, DMA, IWDG on registers
- **Wheel speed PI** with feed-forward and anti-windup, tuned from measured motor characteristics ([measurements](#measurements))
- **Gyro heading** (MPU6050): drive straight with a P regulator, turn by a given angle (`t 90`)
- **Safety**: watchdog, command fail-safe, stall detection, battery monitor, obstacle stop, state machine IDLE / DRIVE / FAULT
- **STM32 ↔ ESP32 link**: text protocol with XOR checksum, TX with DMA (CPU time per telemetry line **~3000 µs → 23 µs**, measured with the DWT cycle counter)
- **ESP32 (FreeRTOS)**: 3 tasks (UART link, web server, MQTT), shared telemetry protected by a mutex
- **IoT backend** in Docker Compose: Mosquitto → Telegraf → InfluxDB → Grafana
- **64 unit tests** (Unity) on PC and in CI, cppcheck, clang-format, automatic GitHub releases for both MCUs

<div align="center">
  <img src="docs/robot.jpg" alt="robot" width="55%" />
  <br/>
  <i>The robot: Nucleo-L476RG, ESP32, L298N, MPU6050, HC-SR04, 2 × 18650</i>
  <br/><br/>
  <img src="docs/square_demo.gif" alt="square demo: 4 x (50 cm forward + 90° turn)" height="300px" />
  <br/>
  <i>Square demo: 4 × (drive straight 50 cm + turn 90° on the gyro), started with the USER button</i>
</div>

# Architecture

| **Part**                    | **Role**                                                                                     |
| ----------------------------|----------------------------------------------------------------------------------------------|
| **STM32 Nucleo-L476RG**     | everything time-critical: PWM, encoders, speed PI, sensors, fail-safe, safety, gyro heading  |
| **ESP32 DevKit (FreeRTOS)** | connectivity only: WiFi access point + web page, MQTT telemetry                              |
| **PC**                      | unit tests, Mosquitto, Telegraf, InfluxDB, Grafana (Docker Compose)                          |

The ESP32 sends the same commands as a person on the UART terminal. All checks (limits, state machine, fail-safe) stay on the STM32, so a WiFi or ESP32 problem can never make the robot unsafe.

# Hardware

- (base) 2WD chassis, wheels Ø 64 mm, track 10.5 cm, mass 443 g
- (drive) 2x TT gear motor, **L298N** motor driver, PWM from STM32 (ENA/ENB activated)
- (encoder) **DFRobot SEN0038** slotted encoders, 1 channel per wheel, 20 pulses per revolution
- (power supply) 2× 18650 (7.4 V nominal) → L298N and LM2596 → 5 V rail (Nucleo E5V, ESP32, sensors), common GND
- (sensors) **MPU6050** gyro (I2C), **HC-SR04** ultrasonic
- (link) STM32 PA9 (USART1 TX) → ESP32 GPIO16, PA10 (USART1 RX) ← GPIO17, common GND

### STM32 pins

| **Pin**    | **Function**                | **Peripheral**                              |
|------------|-----------------------------|---------------------------------------------|
| PA0, PA1   | L298N ENA, ENB (PWM 1 kHz)  | TIM2_CH1, CH2 (AF1)                         |
| PB0, PB1   | L298N IN1, IN2 (left)       | GPIO output                                 |
| PB4, PB5   | L298N IN3, IN4 (right)      | GPIO output                                 |
| PC8, PC9   | encoder left, right         | TIM3_CH3, CH4 input capture (AF2)           |
| PA8        | HC-SR04 ECHO (5 V tolerant) | TIM1_CH1 input capture, both edges (AF1)    |
| PB10       | HC-SR04 TRIG                | GPIO output                                 |
| PB8, PB9   | MPU6050 SCL, SDA            | I2C1, open-drain (AF4)                      |
| PA4        | battery voltage (divider)   | ADC1_IN9                                    |
| PA9, PA10  | link to ESP32 TX, RX        | USART1 + DMA1 channel 4 (AF7)               |
| PA2, PA3   | PC terminal (ST-Link VCP)   | USART2 (AF7)                                |
| PA5        | LED                         | GPIO output                                 |
| PC13       | USER button                 | GPIO input                                  |

# Structure

| Directory     | Description                                            |
| --------------|--------------------------------------------------------|
| src/common/   | clock, systick, gpio, pins, watchdog                   |
| src/drivers/  | uart, link (USART1 + DMA to ESP32), motor (TIM2 PWM), encoder (TIM3 input capture), battery (ADC), I2C and MPU6050, ultrasonic (HC-SR04)    |
| src/app/      | pid, cmd, robot, heading, steer, checksum (pure C)     |
| esp32/        | ESP32 firmware (PlatformIO, Arduino), WiFi access point, web control page, telemetry |
| tools/        | pwm_plot.py, pid_plot.py                               |
| docs/         | measurements, plots, hardware debugging log, photos    |
| tests/        | Unit tests on PC                                       |
| dashboard/    | Docker Compose: Mosquitto, Telegraf, InfluxDB, Grafana |

# List of UART commands to control the robot

| Command         | Reaction                                       |
| ----------------|------------------------------------------------|
| `v <rpm>`       | move forward x rpm both wheels                 |
| `v -<rpm>`      | move backward x rpm both wheels                |
| `v <rpm> <rpm>` | move forward left wheel x rpm, right y rpm     |
| `s`             | stop command                                   |
| `r`             | reset fault (only in FAULT state)              |
| `t <deg>`       | turn robot x degrees left                      |
| `t -<deg>`      | turn robot x degrees right                     |

# ESP32: control from a phone

The ESP32 is a WiFi access point with a web page. Buttons on the page send the same
UART commands as the PC (`v <l> <r>`, `s`), the STM32 checks and executes them.
The STM32 sends telemetry every 200 ms, the page shows it.

<div align="center">
  <img src="docs/web_page.PNG" alt="web page" height="400px" />
</div>

- WiFi `robot`, page `http://192.168.4.1`
- buttons send a command every 150 ms while pressed: lost WiFi = no commands = **STM32 fail-safe stops the robot after 500 ms**
- telemetry line: `T,<battery mV>,<state>,<distance cm>,<heading deg>,<rpm L>,<rpm R>,<last reason>`

```
cp esp32/src/secrets.example.h esp32/src/secrets.h    # home WiFi + PC address, never committed
pio run -d esp32 -t upload                            # build and flash the ESP32
```

# Dashboard (MQTT → Grafana)

The ESP32 also connects to the home WiFi and publishes the telemetry as JSON on `robot/telemetry` every 500 ms.
On the PC everything runs in Docker Compose: **Mosquitto** (MQTT broker) → **Telegraf** (subscribes and writes to the database)
→ **InfluxDB** (time series database) → **Grafana** (live plots).

<div align="center">
  <img src="docs/dashboard.jpg" alt="Grafana dashboard" width="90%" />
  <br/>
</div>

```
cd dashboard
docker compose up -d      # Grafana: http://localhost:3000
docker compose down
```

# Measurements

The speed controller was designed from measurements, not from the datasheet (the datasheet values did not match the motors).

| Open-loop PWM → RPM (dead zone ~40 %) | P vs PI on the floor |
|:---:|:---:|
| <img src="docs/pwm_open_loop/pwm_rpm_open_loop.png" width="400"/> | <img src="docs/p_vs_pi_test.png" width="400"/> |

Problems found and solved on the hardware like flash wait states, PWM too fast for the L298N, 50 Hz noise on a floating
encoder input are described in [docs/hardware_debug.md](docs/hardware_debug.md)

# Safety

- **watchdog** (IWDG 200 ms): code stucked → reset
- **fail-safe** (500 ms): no command (UART or WiFi) → stop
- **stall detection**: high PWM and wheel not turning → FAULT
- **battery**: below 7 V for 2 s → FAULT, `r` accepted only above 7.1 V
- **obstacle** (HC-SR04, 15 cm): forward blocked, backwards and turning allowed
- **turn timeout** (3 s): gyro does not see the turn → stop
- **link checksum**: damaged line from the ESP32 → rejected (`ERR`)

# Build and tools

```
make all        # build/robot.elf and robot.bin
make flash      # flash with st-flash
make full       # format + cppcheck + build
make test       # start unit tests
```

Debug: VS Code + Cortex-Debug + OpenOCD (`.vscode/launch.json`), SVD file in `STM32_drivers/`

**CI** on every push: clang-format check, cppcheck, STM32 build (own Docker image), unit tests, ESP32 build

**CD** on a `v*` tag: GitHub release with the STM32 (`.elf`, `.bin`) and ESP32 (`.bin`) firmware

# Roadmap
- [x] Clock 80 MHz, SysTick, UART logs
- [x] PWM + direction, encoders, open-loop characteristics
- [x] Wheel speed PI + feedforward, both wheels
- [x] Unit tests for `pid.c` on PC, run (CI)
- [x] Run release version (CD)
- [x] IWDG watchdog, fail-safe (no command for X ms → stop)
- [x] State machine
- [x] MPU6050 gyro, heading control straight
- [x] Turning heading
- [x] Obstacle sensor HC-SR04, battery monitor, square demo
- [x] STM32 ↔ ESP32 UART link, ESP32 web control and live telemetry, ESP32 build in CI/CD
- [x] Link checksum (corrupted lines rejected), UART with DMA
- [x] ESP32: FreeRTOS tasks, MQTT
- [x] Dashboard: Mosquitto, InfluxDB, Grafana

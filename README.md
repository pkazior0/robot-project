# Mobile robot with telemetry (STM32 + ESP32)
  
### 💻 Used tools:
![C](https://img.shields.io/badge/-%2300599C.svg?style=flat&logo=c&logoColor=white)
![Makefile](https://img.shields.io/badge/-%23A42E2B?style=flat&logo=gnu&logoColor=white)
<img src="https://cdn.jsdelivr.net/gh/devicons/devicon/icons/vscode/vscode-original.svg" height="20" alt="VS Code">
![STM32](https://img.shields.io/badge/-03234B?style=flat&logo=STMicroelectronics&logoColor=white)
![ESP32](https://img.shields.io/badge/-black?style=flat&logo=Espressif&logoColor=#E7352C)
![Python](https://img.shields.io/badge/-3670A0?style=flat&logo=python&logoColor=ffdd54)

[![CI](https://img.shields.io/github/actions/workflow/status/pkazior0/robot-project/ci.yml?label=CI&logo=github)](https://github.com/pkazior0/robot-project/actions/workflows/ci.yml)
[![CD](https://img.shields.io/github/actions/workflow/status/pkazior0/robot-project/release.yml?label=CD&logo=github)](https://github.com/pkazior0/robot-project/actions/workflows/release.yml)


Two-wheel differential-drive robot built as an embedded portfolio project.
Bare-metal C on STM32 (registers only, no HAL), closed-loop wheel speed control,
measured and documented step by step.

<div align="center">
  
  <img src="docs/robot.jpg" alt="robot" width="60%" />\

  <img src="docs/robot_1st.gif" alt="gif" height="300px" />
  
</div>

# Architecture

| **Part**                    | **Role**                                                               |
| ----------------------------|------------------------------------------------------------------------|
| **STM32 Nucleo-L476RG**     | everything time-critical: PWM, encoders, speed PI, sensors, fail-safe  |
| **ESP32 DevKit (FreeRTOS)** | connectivity: WiFi, MQTT, OTA, web UI, BME280, PIR                     |
| **PC**                      | Unit tests, Mosquitto, InfluxDB, Grafana dashboard                     |

# Hardware

- (base) 2WD chassis, wheels Ø 65 mm, track 10.5 cm, mass 443 g
- (drive) 2x TT gear motor, **L298N** motor driver, PWM from STM32 (ENA/ENB activated)
- (encoder) **DFRobot SEN0038** slotted encoders, 1 channel per wheel, 20 pulses per revolution
- (power supply) 2× 18650 (7.4 V nominal) → L298N and LM2596 → 5 V rail (Nucleo E5V, ESP32, sensors), common GND
- (connected) **MPU6050** (I2C), **HC-SR04**

# Structure

| Directory     | Description                                           |
| --------------|-------------------------------------------------------|
| src/common/   | clock, systick, gpio, pins                            |
| src/drivers/  | uart, motor (TIM2 PWM), encoder (TIM3 input capture)  |
| src/app/      | pid, cmd, robot (pure C)                              |
| tools/        | pwm_plot.py, pid_plot.py                              |
| docs/         | measurements, plots, decision log                     |
| tests         | Unit tests on PC                                      |

# List of UART commands to control the robot

| Command     | Reaction                                       |
| ------------|------------------------------------------------|
| "v 100"     | move forward 100 rpm both wheels               |
| "v -80"     | move backward 80rpm both wheels                |
| "v 120 90"  | move forward left wheel 120 rpm, right 90 rpm  |
| "s"         | stop command                                   |
| "r"         | reset fault (only in FAULT state)              |


# Safety

**Watchdog 200 ms, fail-safe 500 ms, stall detection**

# Build and tools

```
make all        # build/robot.elf and robot.bin
make flash      # flash with st-flash
make full       # format + cppcheck + build
make test       # start unit tests
```

Debug: VS Code + Cortex-Debug + OpenOCD (`.vscode/launch.json`), SVD file in `STM32_drivers/`.

# Roadmap
- [x] Clock 80 MHz, SysTick, UART logs
- [x] PWM + direction, encoders, open-loop characteristics
- [x] Wheel speed PI + feedforward, both wheels
- [x] Unit tests for `pid.c` on PC, run (CI)
- [x] Run release version (CD)
- [x] IWDG watchdog, fail-safe (no command for X ms → stop)
- [x] State machine
- [ ] MPU6050 gyro, heading control, state machine
- [ ] STM32 ↔ ESP32 protocol (frame + CRC16, unit tests), UART with DMA
- [ ] ESP32: FreeRTOS tasks, WiFi, MQTT, web control
- [ ] Dashboard: Mosquitto, InfluxDB, Grafana

# Mobile robot with telemetry (STM32 + ESP32)

[![CI](https://github.com/pkazior0/robot-project/actions/workflows/ci.yml/badge.svg)](https://github.com/pkazior0/robot-project/actions/workflows/ci.yml)
[![CD](https://github.com/pkazior0/robot-project/actions/workflows/release.yml/badge.svg)](https://github.com/pkazior0/robot-project/actions/workflows/release.yml)
![Python](https://shields.io)
![C](https://shields.io)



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
| src/app/      | pid (pure C, no registers)                            |
| tools/        | pwm_plot.py, pid_plot.py                              |
| docs/         | measurements, plots, decision log                     |
| tests         | Unit tests on PC                                      |

# Build and tools

```
make all        # build/robot.elf and robot.bin
make flash      # flash with st-flash
make full       # format + cppcheck + build
```

Debug: VS Code + Cortex-Debug + OpenOCD (`.vscode/launch.json`), SVD file in `STM32_drivers/`.

# Roadmap
- [x] Clock 80 MHz, SysTick, UART logs
- [x] PWM + direction, encoders, open-loop characteristics
- [x] Wheel speed PI + feedforward, both wheels
- [x] Unit tests for `pid.c` on PC, run (CI)
- [x] Run release version (CD)
- [x] IWDG watchdog, fail-safe (no command for X ms → stop)
- [ ] State machine
- [ ] MPU6050 gyro, heading control, state machine
- [ ] STM32 ↔ ESP32 protocol (frame + CRC16, unit tests), UART with DMA
- [ ] ESP32: FreeRTOS tasks, WiFi, MQTT, web control
- [ ] Dashboard: Mosquitto, InfluxDB, Grafana

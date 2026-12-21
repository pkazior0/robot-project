# Mobile robot with telemetry (STM32 + ESP32)
  
### 💻 Used tools:
![C](https://img.shields.io/badge/-%2300599C.svg?style=flat&logo=c&logoColor=white)
![C++](https://img.shields.io/badge/-00599C?style=flat-square&logo=c%2B%2B&logoColor=white)
![Makefile](https://img.shields.io/badge/-%23A42E2B?style=flat&logo=gnu&logoColor=white)
<img src="https://cdn.jsdelivr.net/gh/devicons/devicon/icons/vscode/vscode-original.svg" height="20" alt="VS Code">
![STM32](https://img.shields.io/badge/-03234B?style=flat&logo=STMicroelectronics&logoColor=white)
![ESP32](https://img.shields.io/badge/-black?style=flat&logo=Espressif&logoColor=#E7352C)
![Python](https://img.shields.io/badge/-3670A0?style=flat&logo=python&logoColor=ffdd54)

[![CI](https://img.shields.io/github/actions/workflow/status/pkazior0/robot-project/ci.yml?label=CI&logo=github)](https://github.com/pkazior0/robot-project/actions/workflows/ci.yml)
[![CD](https://img.shields.io/github/actions/workflow/status/pkazior0/robot-project/release.yml?label=CD&logo=github)](https://github.com/pkazior0/robot-project/actions/workflows/release.yml)


Two-wheel differential-drive robot built as an embedded portfolio project.
Bare-metal C on STM32 (registers only, no HAL), closed-loop wheel speed control,
measured and documented step by step. CI/CD and unit tests implemented.

<div align="center">
  
  <img src="docs/robot.jpg" alt="robot" width="60%" />\

  <img src="docs/square_demo.gif" alt="gif" height="300px" />
  
</div>

# Architecture

| **Part**                    | **Role**                                                               |
| ----------------------------|------------------------------------------------------------------------|
| **STM32 Nucleo-L476RG**     | everything time-critical: PWM, encoders, speed PI, sensors, fail-safe  |
| **ESP32 DevKit (FreeRTOS)** | connectivity: WiFi, MQTT, OTA, web UI, BME280, PIR                     |
| **PC**                      | Unit tests, Mosquitto, InfluxDB, Grafana dashboard                     |

# Hardware

- (base) 2WD chassis, wheels Ø 64 mm, track 10.5 cm, mass 443 g
- (drive) 2x TT gear motor, **L298N** motor driver, PWM from STM32 (ENA/ENB activated)
- (encoder) **DFRobot SEN0038** slotted encoders, 1 channel per wheel, 20 pulses per revolution
- (power supply) 2× 18650 (7.4 V nominal) → L298N and LM2596 → 5 V rail (Nucleo E5V, ESP32, sensors), common GND
- (connected) **MPU6050** (I2C), **HC-SR04**

# Structure

| Directory     | Description                                           |
| --------------|-------------------------------------------------------|
| src/common/   | clock, systick, gpio, pins, watchdog                  |
| src/drivers/  | uart, link (USART1 to ESP32), motor (TIM2 PWM), encoder (TIM3 input capture), battery (ADC), I2C and MPU6050, ultrasonic (HC-SR04)    |
| src/app/      | pid, cmd, robot, heading, steer (pure C)              |
| esp32/        | ESP32 firmware (PlatformIO, Arduino), WiFi access point, web control page, telemetry |
| tools/        | pwm_plot.py, pid_plot.py                              |
| docs/         | measurements, plots, decision log, photos, videos     |
| tests         | Unit tests on PC                                      |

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
pio run -d esp32 -t upload     # build and flash the ESP32
```


# Safety

- **watchdog** (IWDG 200 ms): code stucked → reset
- **fail-safe** (500 ms): no command (UART or WiFi) → stop
- **stall detection**: high PWM and wheel not turning → FAULT
- **battery**: below 7 V for 2 s → FAULT, `r` accepted only above 7.1 V
- **obstacle** (HC-SR04, 15 cm): forward blocked, backwards and turning allowed
- **turn timeout** (3 s): gyro does not see the turn → stop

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
- [x] MPU6050 gyro, heading control straight
- [x] Turning heading
- [x] Obstacle sensor HC-SR04, battery monitor, square demo
- [x] STM32 ↔ ESP32 UART link, ESP32 web control and live telemetry, ESP32 build in CI/CD
- [x] Link checksum (corrupted lines rejected), UART with DMA
- [ ] ESP32: FreeRTOS tasks, MQTT
- [ ] Dashboard: Mosquitto, InfluxDB, Grafana

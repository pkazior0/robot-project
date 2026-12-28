# Hardware debugging log

Problems found while bringing up the robot, how they were diagnosed and solved.
Tools: oscilloscope, multimeter, laboratory power supply, debugger (Cortex-Debug, registers via SVD), UART logs

---

## STM32 and motors

1. Program jumped to address 0x00000000 after switching to 80 MHz

- **Diagnosis:** stepping through the code in the debugger showed that the program "jumped away" right after `clock_init_80mhz()`.
- **Cause:** missing Flash read wait states. At 80 MHz the Flash is too slow for zero wait states.
- **Solution:** `FLASH->ACR` latency = 4 wait states, set **before** switching SYSCLK to the PLL. Verified with an oscilloscope: the test LED blinks with a period of 1.000 s.

2. Motor got 0.45 V instead of ~3 V at 50 % PWM

- **Diagnosis by elimination:**
  - motors work from a 6 V laboratory supply → motors OK;
  - with the ENA/ENB jumpers set (constant 5 V) everything works → battery, L298N and direction signals OK;
  - so the problem is the PWM signal itself.
- **Cause:** the L298N is a slow bipolar H-bridge. At 20 kHz its switching times took most of the PWM period.
- **Solution:** 1 kHz PWM (TIM2 PSC = 19, ARR = 3999).

3. Encoder showed 149 RPM while the wheel was not moving

- **Diagnosis:** 149 RPM corresponds to a 20 ms period = 50 Hz, the mains frequency.
- **Cause:** the PC8 input had no pull-up, it was floating and worked as an antenna.
- **Solution:** internal pull-ups on PC8 and PC9.

4. Datasheet values did not match the measurements

- **Measured:** ~150 RPM at 50 % PWM (10 revolutions in 4 s). The datasheet says 90 RPM at 6 V.
- The motor constants from the datasheet are not consistent with each other.
- **Conclusion:** datasheet values are only rough estimates, the controller is tuned on measured values.

5. Different motor voltages at the same PWM duty (4.1 V vs 3.8 V)

- **Cause:** tolerances of the motors and of the two L298N channels. The multimeter also measures the back-EMF of the turning motor.
- **Conclusion:** open-loop PWM is not enough, each wheel needs its own speed controller (PI + feed-forward).

6. Dead zone: the motors start only at ~40 % PWM

- See the plots in `docs/pwm_open_loop/`.
- **Solution:** feed-forward model `duty = B + A · rpm` gives the PI controller a starting point above the dead zone, minimum speed limit 30 RPM.

---

## Sensors

7. MPU6050 not found on I2C

- **Symptom:** `MPU6050 NOT FOUND`, the WHO_AM_I register could not be read.
- **Cause:** SCL and SDA were configured as **push-pull**. I2C is an open-drain bus
- **Solution:** both pins as **open-drain** (AF4). The sensor answered immediately.

8. Gyro: strange value -4294934528 in the log

- **Symptom:** sometimes `GZ -4294934528` while turning the robot by hand.
- **Cause 1 (print bug):** the value was -32768. Negating `int16_t -32768` for printing overflows, the result was cast to `uint32_t`. Fixed by printing through `int32_t`.
- **Cause 2 (real):** -32768 is the end of the range, the sensor was **saturated**. At ±250 °/s the robot turned by hand faster than the range.
- **Decision:** ±250 °/s kept for the best resolution (131 LSB per °/s), the turn speed is limited in software (`TURN_MAX_RPM`, ~220 °/s with a 10.5 cm track).

9. HC-SR04 gave no readings

- **Diagnosis:** the code and timer (TIM1 input capture, both edges) were checked first, the echo pulse was then checked directly on the pin.
- **Cause:** a damaged jumper wire.
- **Lesson:** check the wiring with a continuity tester before debugging the code.

10. Battery voltage from the ADC differed from the multimeter

- **Cause:** the calculation assumed VDDA = 3.300 V, the real reference on the Nucleo is different.
- **Solution:** ADC self-calibration at start and the reference calibrated against the multimeter: `VDDA_MV = 3350`.

---

## Control

11. Turn by angle: the robot stopped at ~80° and then crept to 90°

- **Diagnosis:** UART log every 50 ms (remaining angle, wheel setpoint, measured RPM, PWM). In the last 10° the wheels fell to 22–33 RPM with a 35 RPM setpoint: turning in place has much more friction (the wheels slide sideways) than driving straight.
- **Second problem:** a higher `TURN_MIN_RPM` in `steer.h` had **no effect** on the robot. The Makefile did not track header dependencies, so after changing only the `.h` file the old object file was flashed.
- **Solution:** `-MMD -MP` in `CFLAGS` and `-include $(OBJS:.o=.d)` in the Makefile, then a higher minimum turning speed. The turn is smooth now.

12. Distance from integrated RPM was 8 % too long (108 cm instead of 100 cm)

- **Cause:** the RPM is measured from the pulse period, so it is 0 for the first pulses after the start, it is an integer, and the robot rolls on after the stop.
- **Conclusion:** for distance, count encoder pulses directly (1 pulse = π · 64 mm / 20 ≈ 10 mm).

---

## Power supply

13. ESP32 restarted and WiFi disappeared when powered from the 5 V rail

- **Symptom:** the red LED on the ESP32 and the LED on the gyro board pulsed together, the WiFi network came and went. From USB everything worked.
- **Diagnosis:** LM2596 output 5.2 V, but between the 5 V rail and the rail GND only **4.6 V**. Measured against the L298N GND the same rail had 5.1 V, so the **rail GND was ~0.5 V above the real ground**.
- **Cause:** a weak ground connection to the rail. The return current of the ESP32 (WiFi peaks up to ~0.5 A) caused a voltage drop on it, the ESP32 browned out, the current dropped, the voltage came back, and so on.
- **Solution:** a short, thick GND wire from the LM2596 output straight to the rail

---

## Tools

14. Mosquitto: "Unable to open config file" although the file existed

- **Diagnosis:** file permissions were fine. `strace -e trace=openat` showed `EACCES (Permission denied)`, `dmesg` showed `apparmor="DENIED" profile="mosquitto"`.
- **Cause:** on Ubuntu the AppArmor profile lets Mosquitto read its configuration only from `/etc/mosquitto/`, not from the home folder.
- **Solution:** the broker runs in Docker Compose with the configuration file from the repository mounted into the container.

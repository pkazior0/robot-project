Hardware Debugging Summary

1. Program execution jumped to address 0x00000000 after switching to 80 MHz

Diagnosis: Stepping through the code in the debugger revealed that the program would "jump away" immediately after the `clock_init_80mhz()` function.
Cause: Missing Flash read wait states
Solution: Set 'FLASH->ACR = 4' (wait states) before switching the system clock (SYSCLK) to the PLL. Verified with an oscilloscope: the LED now blinks with a period of 1.000 seconds.

2. Motor receiving 0.45V instead of approximately 3V at 50% PWM

Diagnosis by elimination:
Motors functioned correctly when powered by a 6V laboratory power supply, confirming they were operational.
With ENA/ENB jumpers set (constant 5V), the system worked as expected, indicating that the battery, L298N driver, and direction signals were all fine.
Conclusion: The issue lay within the PWM signal itself.
Cause: The L298N is a slow bipolar H-bridge; at 20 kHz, the switching times consumed the majority of the PWM period. Solution: 1 kHz PWM (TIM2 PSC = 19)

3. Encoder reported 149 RPM while the wheel was stationary

Diagnosis: 149 RPM corresponds to a 20 ms period, or 50 Hz—the frequency of the mains power supply.
Cause: The PC8 input, lacking a pull-up resistor, was "floating" and acted as an antenna, picking up interference.
Solution: Enable internal pull-up resistors on PC8 and PC9.

4. Manufacturer’s specifications inconsistent with measurements

Speed: Manually measured at approximately 150 RPM at 50% PWM (10 rotations in 4 seconds). The manufacturer specifies 90 RPM at 6V.
Consistency: Motor constants derived from the datasheet are mutually inconsistent.
Conclusion: Treat the datasheet values ​​as rough estimates; use measured values ​​for calculations.

5. Discrepant motor voltages at the same PWM duty cycle (4.1V vs. 3.8V)

Cause: Variations in motor tolerances and L298N driver channels. Additionally, the multimeter also measures the back-EMF (voltage induced by the rotating motor).
Conclusion: Controlling the motors via PWM alone is insufficient. A PID speed controller is required for each wheel individually.

6. Dead zone of the motors is almost 40% of PWM to start (plots in docs folder)

We have to shot with higher voltage to start the motor, then we can decrease the speed to desired values.


Tools: oscilloscope, multimeter, laboratory power supply, debugger (Cortex-Debug, registers via SVD), UART logs.
# Hardware and wiring

The firmware expects a Raspberry Pi Pico, an MPU6050, a TCS34725, two ultrasonic distance sensors, two motors and a dual motor driver with two direction/PWM inputs per motor. Use a motor supply sized for the motors and driver. Exact driver, ultrasonic module, and battery models are unspecified in the sketches.

| Connection | Pico GPIO | Physical pin |
| --- | --- | ---: |
| Driver left input L1 | GP0 | 1 |
| Driver left input L2 | GP1 | 2 |
| Driver right input R1 | GP2 | 4 |
| Driver right input R2 | GP3 | 5 |
| MPU6050 and TCS34725 SDA | GP8 | 11 |
| MPU6050 and TCS34725 SCL | GP9 | 12 |
| Front ultrasonic trigger | GP16 | 21 |
| Front ultrasonic echo | GP17 | 22 |
| Left ultrasonic trigger | GP20 | 26 |
| Left ultrasonic echo | GP21 | 27 |

[Official Pico pinout](https://pip-assets.raspberrypi.com/categories/610-raspberry-pi-pico/documents/RP-008309-DS-1-Pico-R3-A4-Pinout.pdf)

- Tie the Pico, sensors, and motor driver grounds together. Connect motors to the driver outputs and follow the driver's documentation for motor power, logic power, and any enable or standby pins.
- Check sensor supply requirements and use 3.3 V-compatible Pico signals. If an ultrasonic module outputs a 5 V echo, use a level shifter or correctly sized voltage divider before the Pico echo pin. Ensure the trigger input accepts 3.3 V or use suitable level shifting.
- Connect both I2C sensors to the shared bus. SDA and SCL pull-ups must go to 3.3 V. Check the breakout boards for existing pull-ups and follow their power requirements.
- Aim the front sensor straight ahead and the left sensor perpendicular to the left wall. Keep the TCS34725 facing the floor at a fixed height and the MPU6050 rigidly mounted.
- Test both motor directions with the wheels raised. Confirm that the motor driver's wiring makes each printed direction match the robot's physical movement.

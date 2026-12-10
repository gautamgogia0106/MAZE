# Calibration and operation

## Start the robot

1. Open the Serial Monitor at **115200 baud** and reset the Pico. Keep the chassis still while the MPU6050 measures its offsets.
2. When the calibration prompt appears, place the sensor over the white, blue, and black samples in turn. Keep the sensor at its normal height and use the lighting expected in the maze. Send the matching command for each tile and wait for the reading before moving the robot.
3. Send **p** to check the calculated thresholds. The clear channel must read black < blue < white, and blue must have the highest blue-to-clear ratio. If the values fail this check, adjust the setup and recapture.
4. Place the robot on the white starting tile and send **s**. A successful save writes the thresholds to Pico flash and starts navigation after a three-second countdown.

| Command | Action |
| --- | --- |
| w | Capture 20 readings on white |
| b | Capture 20 readings on blue |
| k | Capture 20 readings on black |
| p | Preview thresholds |
| r | Clear the current samples |
| s | Save thresholds and start moving |
| c | Enter calibration again while navigating, when the main loop next processes serial input |

The sketch loads stored values at boot and still requires a fresh calibration before driving. The serial recalibration command can be delayed during a maneuver.

## Navigation and tile behavior

- **Normal driving** follows the left wall at a nominal 12 cm using proportional and derivative wall correction with gyro heading correction. A left reading above 30 cm is treated as an opening. The robot aligns forward for up to 750 ms before turning into an opening when the front is clear.
- **Blocked front** stops forward travel below 12 cm. The robot turns left if open, otherwise right. If the front is still blocked after turning right, it attempts a second right turn.
- **Blue** requires two consecutive detections. The robot stops for five seconds, then drives forward for up to 1.5 seconds while checking front clearance. The final maze sketch shows solid blue on its status pixels during the stop. The original `tillcolor` sketch blinks its built-in LED.
- **Black** requires two consecutive detections. The robot reverses for 0.5–1.2 seconds, checking for five consecutive white readings, then attempts two right turns. After a successful U-turn, black detection rearms once forward driving has begun and five consecutive white readings are counted after the 500 ms rearm delay.

## Tuning and troubleshooting

| Symptom | Check |
| --- | --- |
| MPU6050 or TCS34725 startup error | Check GP8/GP9, sensor power, shared ground, and I2C pull-ups. Reset after correcting the wiring. |
| Wrong direction or turn timeout | Verify motor directions using the motor-only sketch. For a physical left turn, set LEFT_GYRO_SIGN to match the direction of change in MPU Z. Turns time out after four seconds. |
| Turn overshoots or undershoots | Check gyro orientation and adjust TURN_ANGLE (86° by default) for the chassis and floor. |
| Robot oscillates along a wall | Use serial distance and yaw readings to tune wallKp, wallKd, wallHeadingKp, and baseSpeed one at a time. |
| Ultrasonic distance repeatedly reads 200 cm | Check power, trigger, echo, and alignment. A timeout or out-of-range reading is treated as 200 cm and can appear as open space. |
| Blue or black is missed | Recalibrate on the actual tiles. Inspect the logged clear-channel and blue-percent values at driving height. If a black-tile turn times out, reset before continuing because the black detection lock can remain active. |

The current navigation uses a left-wall rule and does not maintain a maze map. Some layouts can lead it back through the same route.

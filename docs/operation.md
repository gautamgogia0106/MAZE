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
- **Black** requires two consecutive detections. The robot reverses for at least 0.5 seconds and waits for five consecutive white readings, up to its 1.2 second reverse window. Only then does it attempt two right turns. If it cannot confirm white or either turn times out, the motors lock until reset. After a successful U-turn, black detection rearms once forward driving has begun and five consecutive white readings are counted after the 500 ms rearm delay.

## Navigation faults

A front reading without an echo stops the motors immediately after the sensor times out. The sketch waits 35 ms and retries once. A second miss locks the motors until reset. An open area with no reflecting surface within range can also cause this stop. A missed left reading is retried once. If it is still unknown, the robot holds heading when the front is clear and waits when the front is blocked. It does not use a missing left echo to start a turn or to confirm victim range.

On a latched failure the Serial Monitor prints `NAVIGATION FAULT` and the cause. `final_maze` turns the status pixels amber. `tillcolor` and the navigation-only sketch turn the Pico's built-in LED solid on. Inspect the robot before resetting.

## Tuning and troubleshooting

| Symptom | Check |
| --- | --- |
| MPU6050 or TCS34725 startup error | Check GP8/GP9, sensor power, shared ground, and I2C pull-ups. Reset after correcting the wiring. |
| Wrong direction or turn timeout | Verify motor directions using the motor-only sketch. For a physical left turn, set LEFT_GYRO_SIGN to match the direction of change in MPU Z. Turns time out after four seconds. |
| Turn overshoots or undershoots | Check gyro orientation and adjust TURN_ANGLE (86° by default) for the chassis and floor. |
| Robot oscillates along a wall | Use serial distance and yaw readings to tune wallKp, wallKd, wallHeadingKp, and baseSpeed one at a time. |
| Front sonar fault or repeated `-1` on the left | Check power, trigger, echo, and alignment. The front stops and retries once, then locks the motors if the retry also misses. A left read that still misses after retry is unknown. |
| Blue or black is missed | Recalibrate on the actual tiles. Inspect the logged clear-channel and blue-percent values at driving height. If the reverse never confirms white floor or either turn times out, inspect and reposition the robot before resetting the motor lock. |

The current navigation uses a left-wall rule and does not maintain a maze map. Some layouts can lead it back through the same route.

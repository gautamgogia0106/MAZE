# Calibration and operation

Before startup, check both driver channels and the front and left ECHO dividers against the [Stage 4 wiring diagram](pico-maze-wiring.svg) and [pin table](wiring.md#signal-connections-for-stage-4).

## Start the robot

For `tillcolor` and `final_maze`, connect MPU6050 SDA to GP6 and SCL to GP7. The TCS34725 uses GP10 SDA and GP11 SCL. Grove Vision uses GP8 SDA and GP9 SCL in `final_maze`. Stage 2 uses the same GP6/GP7 pair for the MPU6050.

If valid tile thresholds are saved, the robot skips color calibration and starts as soon as the sensors are ready. Stages 2–4 share gyro offsets on the same Pico. Keep it still for 500 readings the first time or if the saved offsets are invalid. Later boots load the offsets. To refresh them, raise the wheels on a stand, empty the gate and send `g` at 115200 baud. Keep still through any retries. Driving can resume immediately after calibration unless the color menu is open. Keep the wheels raised and send `c` to recalibrate. If the saved record is missing or invalid, the robot stays stopped and prompts you to calibrate.

1. Open the Serial Monitor at **115200 baud** and reset the Pico. Keep the chassis still while the MPU6050 measures its offsets.
2. When the calibration prompt appears, place the sensor over the white, blue, and black samples in turn. Keep the sensor at its normal height and use the lighting expected in the maze. Send the matching command for each tile and wait for the reading before moving the robot.
3. Send **p** to check the calculated thresholds. Black must have the lowest clear-channel reading, and blue must have the highest blue-to-clear ratio. Blue and white can read in either brightness order. If the values fail this check, adjust the setup and recapture.
4. Place the robot on the white starting tile and send **s**. A successful save writes the thresholds to Pico flash and starts navigation immediately.

| Command | Action |
| --- | --- |
| w | Capture 20 readings on white |
| b | Capture 20 readings on blue |
| k | Capture 20 readings on black |
| p | Preview thresholds |
| r | Clear the current samples |
| s | Save thresholds and start moving |
| c | Enter calibration again while navigating, when the main loop next processes serial input |

The five thresholds are stored in Pico flash and reused after power cycles. Recalibrate if the floor material, lighting, or sensor mounting changes. The serial `c` command can be delayed during a maneuver.

### Recalibrate during a run

In Stage 3 or 4, send `c` or `C` in Serial Monitor at 115200 baud. Wait for `COLOR CALIBRATION - ROBOT STOPPED`. The old maneuver is canceled. A camera request may take time to return. If a kit sweep has started, the gate closes and any remaining drops are canceled. Check the actual kits. The software count is preserved. A color sensor fault queues the request until three valid samples return.

Capture white (`w`), blue (`b`) and black (`k`). Preview with `p` or clear samples with `r`. Put the robot on white facing the path, then send `s`. A white flash confirms the save. Navigation starts immediately.

## Navigation and tile behavior

- **Normal driving** follows the left wall at a nominal 10 cm using proportional and derivative wall correction with gyro heading correction. Two valid left readings above 30 cm confirm an opening. With a clear front, the robot advances for up to `LEFT_OPENING_ALIGN_MS` (750 ms by default) to line up the chassis before pivoting. The advance stops if the front becomes blocked or unknown.
- **Blocked front** stops the motors as soon as the front reads below 8 cm, before checking the left side. A confirmed left opening allows a left turn. A valid left wall reading allows a right turn. If the front remains blocked after the right turn, the robot attempts a second right turn.
- **Blue** requires two consecutive detections. The robot stops for five seconds, then checks the floor and sonar before normal wall following resumes. Three white readings allow a new blue stop. Both sketches show blue and blink the built-in LED during the pause.
- **Black** stops the motors on the first reading. A second consecutive reading starts retreat. Black detection is active immediately after the U-turn. The robot backs up and confirms five consecutive white readings before turning. If necessary, it can reverse for up to 1.8 seconds total, then waits and keeps checking the floor. An incomplete right turn gets one retry for the remaining angle. If that fails, the robot waits for a safe heading and continues once the gyro confirms it.

## Navigation faults

A missed front echo pauses forward motion and triggers a retry after 35 ms. The robot keeps checking automatically and resumes when the front sensor reports a valid echo. Outside the post-turn check and turn cooldown, the robot can turn in place toward a confirmed left opening if the front echo is still missing. After a gyro turn, it waits for two valid front readings that agree on whether the path is blocked. A missing left echo cannot establish an opening. With a valid clear front reading and an unknown left reading, the robot holds its heading. With a blocked front and an unknown left reading, it waits and checks again.

During recovery, `tillcolor` and `final_maze` show yellow on the status pixels. Invalid color reads stop the motors until three valid samples return. An interrupted retreat waits for five white readings before turning. The Serial Monitor logs recovery progress. A persistent sensor failure, unconfirmed black-tile clearance, or unresolved turn can keep the robot stationary. A reset is unnecessary when valid measurements return.

## Speed settings

Normal navigation cruises at up to a nominal PWM of 195. With a valid front distance, it tapers toward PWM 100 before the 8 cm front stop threshold. Slowdown begins at 28 cm in Maze Navigation and 38 cm in TillColor and Final Maze. Steering corrections can raise an individual motor to PWM 210. Turns use PWM 120. Timed left-opening alignment, new-wall search, blue-tile exit and black-tile backing use a nominal PWM of 100. Retest stopping distance and turn overshoot on your own floor before running the course at full speed.

## Tuning and troubleshooting

| Symptom | Check |
| --- | --- |
| MPU6050 or TCS34725 startup error | Check GP6/GP7 for the MPU6050 or GP10/GP11 for the TCS34725, then check sensor power, shared ground, and I2C pull-ups. Reset after correcting the wiring. |
| Wrong direction or turn timeout | Verify motor directions using the motor-only sketch. For a physical left turn, set LEFT_GYRO_SIGN to match the direction of change in MPU Z. Turns time out after four seconds. |
| Pivot starts too early or too late | Adjust `LEFT_OPENING_ALIGN_MS` after observing the pivot position on white flooring. |
| Turn overshoots or undershoots | Record `SETTLED TURN DEGREES` and adjust `LEFT_TURN_CUTOFF_DEG` or `RIGHT_TURN_CUTOFF_DEG` as needed. The tested motor cutoffs are 82° left and 84° right. See the [corner tuning test](testing.md#2-maze-navigation-only). |
| Robot oscillates along a wall | Use serial distance and yaw readings to tune wallKp, wallKd, wallHeadingKp, and baseSpeed one at a time. |
| Front sonar stays unknown, or left reads −1 repeatedly | Check sensor power, trigger, echo and alignment. The front keeps retrying automatically. The left is treated as unknown until a usable echo returns. |
| Blue or black is missed | Recalibrate on the actual tiles. Inspect the logged clear-channel and blue-percent values at driving height. If the robot is waiting for white floor or a safe heading, check the floor color, wheels and gyro before continuing. |

The current navigation uses a left-wall rule and does not maintain a maze map. Some layouts can lead it back through the same route.

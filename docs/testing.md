# Step-by-step robot testing

Keep the MPU6050 on GP6/GP7 from Stage 2 onward. Follow the [Stage 4 wiring diagram](pico-maze-wiring.svg) and [pin table](wiring.md#signal-connections-for-stage-4).

Test one sketch at a time on the Raspberry Pi Pico. Complete each stage before uploading the next sketch.

1. [Movement test](#1-movement-test)
2. [Maze navigation only](#2-maze-navigation-only)
3. [Tile color and maze navigation](#3-tile-color-and-maze-navigation)
4. [Final maze integration](#4-final-maze-integration)

## Before you start

- Use the [wiring diagram](wiring.md) and the [Arduino setup instructions](../README.md#build-and-upload). Select **Raspberry Pi Pico** in Arduino IDE, open the sketch from its matching folder, run **Verify**, then **Upload**. Each upload replaces the previous sketch on the Pico.
- Start with the drive wheels lifted, the dispenser empty, and the motor power switch within reach. Switch off power before changing wiring. Use a flat, enclosed test course. Use a black sample on a flat floor for the black-tile test.
- Open Serial Monitor at **115200 baud** for all four stages. Select the Pico's COM port after each upload if it changes. Keep the robot stationary whenever the MPU6050 is calibrating.

## 1. Movement test

**Sketch** [movment.ino](../movment/movment.ino)  
**Hardware** Pico, motor driver, and both motors. **Library** Arduino-Pico board core only.

1. Upload with the wheels raised. The sketch immediately cycles through forward, reverse, left, and right. Each command runs for two seconds with a one-second stop between commands. The test runs forward and reverse at PWM 195 and turns at PWM 120.
2. Compare each Serial Monitor message to the wheel motion. Both wheels should drive the robot forward during `FORWARD` and backward during `BACKWARD`. During `LEFT` and `RIGHT`, the wheels should drive in opposite directions and produce the named turn.
3. Use the latest movement build, which corrects the reported direction reversal on both motors. Keep the existing motor lead connections for this build. If a direction still looks wrong, turn off power and check the affected motor polarity and driver input mapping. Repeat all four directions after any wiring change. Turn off motor power when finished because this sketch repeats continuously.

**Pass when** all four directions match and both motors stop between commands.

## 2. Maze navigation only

**Sketch** [maze_navigation.ino](../maze_navigation/maze_navigation.ino)  
**Hardware** Add the MPU6050, front ultrasonic sensor, and left ultrasonic sensor. **Libraries** `MPU6050_light` and `Adafruit NeoPixel`. Connect the optional WS2812B strip to GP15 to check the RGB signals.

1. Upload with the wheels raised. Keep the chassis still through gyro startup. Navigation starts as soon as the gyro is ready without a serial command.
2. Place a flat target in front of each ultrasonic sensor in turn. Check that the corresponding `FRONT` or `LEFT` distance changes in Serial Monitor. Turn the chassis gently by hand and check that `YAW` responds. If the physical left turn decreases MPU Z, set `LEFT_GYRO_SIGN` to `-1` and re-upload.
3. On the floor, test a straight left wall first. The default wall distance is about 10 cm. In a clear corridor the nominal cruising PWM reaches 195. It tapers toward PWM 100 within 20 cm of the front stop threshold. Verify that it still stops and turns cleanly before increasing either speed again. Then test a confirmed left opening, a blocked front, and a dead end. For the front-wall check, measure from the ultrasonic sensor face and confirm the motors stop below 8 cm before the robot checks the left side. At a left gap, verify the robot turns only after two valid left readings above 30 cm. Check that stops and turns match the course and that the robot finds the next left wall.
4. With the wheels raised, try a front-sonar miss by pointing the sensor into an area without an echo. Look for `FRONT SONAR UNKNOWN`. Restore a clear, measurable front target beyond the stopping threshold and check for automatic recovery. During this isolated check, keep the left side closed so the robot does not select an alternative turn. Verify an unknown left reading by itself does not trigger a left turn.

With the wheels raised and the gate empty, send `g` at 115200 baud. Keep still and check for `GYRO SAVED`. Power cycle and check for `GYRO LOADED` if the monitor connects in time. Startup does not wait for USB. Repeat in stages 3 and 4 and verify saved colors still work.

The strip shows purple during the gyro calibration and each gyro turn through the settling period. Check that the status pixels return to green before driving resumes.

**Corner tuning.** Use white flooring. Mark the center of the robot's pivot and observe where it lines up after the left opening is confirmed. Start with `LEFT_OPENING_ALIGN_MS = 750`. Reduce it if the pivot goes too far past the center of the opening, or increase it if the pivot starts too early. Rerun the same corner after each adjustment.

Run five left turns and five right turns and record `SETTLED TURN DEGREES` at 115200 baud. `LEFT_TURN_CUTOFF_DEG` and `RIGHT_TURN_CUTOFF_DEG` start at 82° and 84°, respectively. If one direction consistently settles short of 90°, increase that direction's cutoff slightly. If it overshoots, decrease the cutoff. Change only one setting per test.

**Pass when** the robot follows the left wall, handles the course turns, and can recover from a temporary missed front reading without a reset.

## 3. Tile color and maze navigation

**Sketch** [tillcolor.ino](../tillcolor/tillcolor.ino)  
**Hardware** Keep the MPU6050 SDA on GP6 and SCL on GP7. Add the downward-facing TCS34725 on GP10 SDA and GP11 SCL and the WS2812B strip on GP15. **Libraries** Install `MPU6050_light`, `Adafruit TCS34725`, and `Adafruit NeoPixel`.

1. Upload and watch for the startup message. If valid thresholds are already saved, keep the wheels raised and send `c` to repeat this test. With no valid record, the calibration prompt appears automatically. At the sensor's mounted height, use `w` on white, `b` on blue, and `k` on black. Use `p` to preview the thresholds. Black must have the lowest clear reading (`C`), and blue must have the highest Blue %. Blue and white can read in either brightness order. If the sketch rejects them, check lighting and sensor height, then recapture.
2. Put the robot on white and send `s` to save calibration and start navigation immediately. Do the first run with the wheels raised. The strip status pixels glow purple during MPU6050 and tile calibration, flash white after saving and turn green when navigation starts. The first pixel is reserved for the final maze sketch.
3. On a white-only test section, confirm navigation still works. Then place a blue tile in the path. The robot should stop for about five seconds, show solid blue on the status pixels and blink its built-in LED, and then attempt to drive off the tile if the front is clear.
4. On a flat course with room behind the robot, test a black sample. Confirm that it reverses and gets five consecutive white readings before attempting two right turns. If white clearance cannot be confirmed, it waits and keeps checking. See [recovery behavior](operation.md#navigation-faults) for an incomplete turn.

**Pass when** white supports normal navigation, blue produces the five-second stop, and the robot backs off black before turning.

## 4. Final maze integration

**Sketch** [final_maze.ino](../final_maze/final_maze.ino)  
**Hardware** Add the Grove Vision AI V2 with OV5647 and the MG90 dispenser. **Libraries** Use the Stage 3 libraries plus `Seeed Arduino SSCMA`. Set `STRIP_PIXEL_COUNT` to your installed count. See the [vision and dispenser guide](victim-vision.md).

1. **Test the strip first.** Flash `04-final_maze.uf2` with the kit gate unloaded. Vision and dispensing are enabled. The gate can move at startup. Verify purple at startup and green when navigation starts. Test mid-run recalibration with the wheels raised and the gate empty. Send `c` during the blue stop and check that the wheels stay stopped until you save. Enter tile calibration with `c` if needed to check purple there too. Repeat the Stage 3 tile tests. This sketch shows solid blue on the status pixels during the five-second blue stop.
2. **Test vision with no kits loaded.** Deploy your three-class Grove model and confirm the numeric IDs in SenseCraft AI. Connect the Grove to GP8 SDA and GP9 SCL, then flash `04-final_maze.uf2`. At 115200 baud, check for `VICTIM CAMERA READY`. Let the sketch reuse valid floor thresholds, or recalibrate if prompted or if the setup changed. Present your Φ, Ψ, and Ω markers at the normal driving distance. Include a nearby wall within the configured left sonar range and test blank walls and unrelated shapes.
3. **Check the victim signal.** Verify that the correct class is printed over Serial, the robot stops near the marker, and the first strip pixel flashes red for five seconds at 500 ms on and 500 ms off. The other pixels go dark during the signal. Measure the actual distance from the robot to the marker where it stops.
4. **Test the MG90 last.** With the gate unloaded, calibrate the closed and release angles and check the mechanism for binding. Verify one kit per sweep and match `KITS_LOADED_AT_START` to the actual load before a run. Check Φ requests two drops, Ψ one, and Ω zero. Verify the kits land near the marker and that the robot resumes navigation.
5. Run a short integrated course with a straight wall, a corner, a blue tile, a flat black sample, and letter victims. Watch for sensor recovery messages, false victim signals, LED flicker, or resets under servo load. Fix any issue in the earliest stage that reproduces it, then repeat the integrated run.

**Pass when** the robot completes the test course with the expected navigation, tile stops, strip indications, and kit counts.

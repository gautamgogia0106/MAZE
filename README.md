# Pico Maze Robot

Arduino firmware for a Raspberry Pi Pico robot built for RoboCup Rescue Maze. It follows the left wall using front and left ultrasonic sensors, uses an MPU6050 to hold its heading and measure turns, and uses a TCS34725 to detect floor tiles.

| Sketch | Purpose |
| --- | --- |
| [final_maze/final_maze.ino](final_maze/final_maze.ino) | Combined maze navigation, victim vision, and MG90 dispenser firmware |
| [tillcolor/tillcolor.ino](tillcolor/tillcolor.ino) | Autonomous maze navigation and interactive color calibration |
| [maze_navigation/maze_navigation.ino](maze_navigation/maze_navigation.ino) | Navigation only with MPU6050 and front/left ultrasonic sensors |
| [movment/movment.ino](movment/movment.ino) | Repeating forward, reverse, left, and right motor test |

## Camera and dispenser bench test

[Download the test UF2](firmware/vision_test.uf2?raw=true) · [Arduino sketch](vision_test/vision_test.ino) · [Step-by-step instructions](docs/vision-test.md)

Test Grove Vision and the MG90 without running navigation. At 115200 baud, send `?` for controls and `v` for camera preview. Only use `a` after checking the model and gate.

## Student handbook

The eight-page A4 handbook includes the current wiring diagram, firmware downloads, and test steps for all four stages.

- [Download the print-ready PDF](docs/MAZE-Student-Handbook-GP10-GP11.pdf?raw=true)
- [Download the editable Word document](docs/MAZE-Student-Handbook-GP10-GP11.docx?raw=true)

## Wiring diagram

![Stage 4 Pico wiring for the motor driver, three I²C modules, both ultrasonic sensors, servo, LED strip and power](docs/pico-maze-wiring.svg)

[Zoomable SVG](docs/pico-maze-wiring.svg) · [Full-resolution PNG](docs/pico-maze-wiring.png) · [Power and wiring guide](docs/wiring.md)

| Stage 4 connection | Pico GPIO | Physical pins |
| --- | --- | --- |
| Left motor driver L1 / L2 | GP0 / GP1 | 1 / 2 |
| Right motor driver R1 / R2 | GP2 / GP3 | 4 / 5 |
| MPU6050 SDA / SCL | GP6 / GP7 | 9 / 10 |
| Grove Vision AI V2 SDA / SCL | GP8 / GP9 | 11 / 12 |
| TCS34725 SDA / SCL | GP10 / GP11 | 14 / 15 |
| MG90 signal | GP14 | 19 |
| WS2812B DIN (8 pixels) | GP15 | 20 |
| Front ultrasonic TRIG / ECHO | GP16 / GP17 | 21 / 22 |
| Left ultrasonic TRIG / ECHO | GP20 / GP21 | 26 / 27 |
| Common ground | GND | 38, for example |

Connect the motors to the driver outputs. Use a separate [voltage divider](docs/wiring.md#ultrasonic-echo) on each 5 V ECHO line. Keep all Pico inputs at 3.3 V logic.

**Changing stages.** Keep the MPU6050 on GP6/GP7 throughout Stages 2–4. With power off, add the TCS34725 on GP10/GP11. Keep both pairs separate. The firmware switches `Wire1` between them. Stage 4 adds Grove Vision on GP8/GP9 using `Wire`.

## Robot test sequence

Stages 2–4 use the GP15 RGB strip. The status pixels glow purple during gyro turns, their brief settling period, and the three-second startup countdown. The pixels turn green when the turn or countdown is complete.

Flash one UF2 at a time to the **Raspberry Pi Pico (RP2040)** and finish each stage before moving on. See the [step-by-step test guide](docs/testing.md) for wiring, calibration, and pass checks.

1. [01-movment.uf2](firmware/01-movment.uf2) — Verify motor directions and stops.
2. [02-maze_navigation.uf2](firmware/02-maze_navigation.uf2) — Verify sonar, gyro, wall following, and turns.
3. [03-tillcolor.uf2](firmware/03-tillcolor.uf2) — Verify calibration, the GP15 status strip, and blue/black tile behavior.
4. [04-final_maze.uf2](firmware/04-final_maze.uf2) — Verify the WS2812B strip and full navigation. Grove Vision is enabled on GP8 SDA and GP9 SCL. The MG90 dispenser is enabled on GP14. Test with the gate empty first.

The stage 2–4 UF2 files use the tested 8 cm front-wall cutoff and 10 cm left-wall target. Measure from the face of the front ultrasonic sensor when checking the cutoff. The robot confirms the front reading after each gyro turn and briefly limits its drive speed on exit. During the corner test, check `SETTLED TURN DEGREES` in Serial Monitor at 115200 baud. The robot stops as soon as it reads a blocked front and requires two valid left echoes above the opening threshold before turning into a gap. For a left turn into a gap, the alignment advance starts at 750 ms. The independent left and right gyro motor cutoffs start at 82° left and 84° right. See [Stage 2](docs/testing.md#2-maze-navigation-only) for how to measure and adjust them.

These builds use the corrected motor polarity and faster speed settings for the tested robot. Normal navigation cruises at up to PWM 125 and slows on approach. Turns use PWM 120. Stage 3 uses the camera-free tile-color sketch. Stages 3 and 4 reuse valid saved color thresholds at boot and start after a three-second countdown. Send `c` during the countdown to recalibrate. To flash, hold **BOOTSEL** while connecting the Pico by USB and copy the selected file onto **RPI-RP2**. Use **115200 baud** in Serial Monitor.

## Build and upload

1. In Arduino IDE Preferences, add the Arduino-Pico package index to **Additional Boards Manager URLs**. [Arduino-Pico installation guide](https://github.com/earlephilhower/arduino-pico/blob/master/docs/install.rst)
   
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
2. In Boards Manager, install **Raspberry Pi Pico/RP2040/RP2350** by Earle F. Philhower, III. Select **Raspberry Pi Pico** under Tools > Board.
3. In Library Manager, install **MPU6050_light** and **Adafruit TCS34725**. Accept any requested dependencies. The Arduino-Pico core supplies Wire and EEPROM. Install **Adafruit NeoPixel** for the maze navigation, tile-color, and final maze sketches. Install **Seeed Arduino SSCMA** for the final maze sketch. The motor test only needs the board core.
4. Connect the hardware using the [complete wiring diagram](docs/wiring.md). Open one sketch at a time and select the Pico's port. For the initial upload, hold **BOOTSEL** while plugging in the Pico by USB and use the UF2 upload option if the serial port is unavailable.
5. Upload `movment.ino` first with the wheels raised. After about two seconds it starts cycling through four directions at two seconds each, with a one-second stop between them. Verify each direction against the Serial Monitor at **115200 baud**.
6. Upload `final_maze/final_maze.ino`. Keep the robot still while the gyro measures offsets, then follow the [calibration and operation guide](docs/operation.md) before running it on the maze.

Each sketch is stored in a directory matching its filename so Arduino IDE can open it independently.

## Tile color calibration

Use this process with `tillcolor.ino` or `final_maze.ino`.

1. Open Arduino IDE's **Serial Monitor at 115200 baud** and reset the Pico. Keep the robot still while the MPU6050 measures its offsets. The color prompt appears automatically if flash has no valid thresholds. If thresholds are already saved, send `c` during the three-second startup countdown to recalibrate before moving.
2. Put the TCS34725 over the **white** sample and send `w`. Wait for the reading before moving the robot.
3. Repeat over **blue** with `b`, then over **black** with `k`. Keep the sensor at its installed height and use the lighting you expect on the course.
4. Send `p` to preview the thresholds. Black must have the lowest clear-channel reading, and blue must have the highest blue-to-clear ratio. Blue and white can read in either brightness order. If the samples are rejected, check the lighting and mounting height, then send `r` to clear the samples and capture all three again.
5. Put the robot on the **white starting tile** and send `s`. The Pico saves the thresholds to flash and **starts moving after three seconds**. Keep the wheels raised for the first test.

On later boots, valid saved thresholds are reused automatically. Recalibrate if the tiles, lighting, or sensor height change. [Calibration and troubleshooting guide](docs/operation.md#start-the-robot)

## Navigation-only sketch

Open [`maze_navigation.ino`](maze_navigation/maze_navigation.ino), select **Raspberry Pi Pico**, and install **MPU6050_light** and **Adafruit NeoPixel**. The sketch uses the same motor pins (GP0–GP3), MPU6050 I²C pins (GP6/GP7), front sonar (GP16/GP17), and left sonar (GP20/GP21). See the [wiring guide](docs/wiring.md) for power and echo voltage protection.

Keep the robot still during MPU6050 calibration and raise the wheels for the first test. The robot starts driving after a three-second countdown without any serial commands. Use the **115200 baud** Serial Monitor to see range, yaw, and turn messages. Use a test course without black drop-off tiles. This sketch follows walls and has no floor-tile detection. For automatic front sonar recovery and left echo behavior, see [navigation faults](docs/operation.md#navigation-faults).

## Victim detection and kit dispenser

See the [victim vision guide](docs/victim-vision.md) for the 2026 target classes, Grove Vision AI V2 and OV5647 setup, dedicated LED, WS2812B status lighting and the dedicated red victim pixel, and the optional MG90 dispenser.

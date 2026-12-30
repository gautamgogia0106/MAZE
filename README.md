# Pico Maze Robot | Grade 5

[Student PDF](docs/MAZE-Grade-5.pdf?raw=true) · [Full Maze UF2](firmware/04-final_maze.uf2?raw=true) · [Gyro](#wheels-walls-and-turns) · [Colors](#teach-the-floor-colors) · [Camera](#camera-and-gate) · [Lights](#read-the-rgb-lights) · [Quick help](#when-something-goes-wrong) · [Competition checklist](#competition-checklist)

The page numbers below match the student PDF. Print page 10 for competition day.

## Your five jobs

Follow this order. The camera test does not drive, so Full Maze is the fifth job but the fourth driving file. Look for 04 on the file and Stage 4 on the map.

| Job | Download | What to check |
|---|---|---|
| 1. Wheels | [01-movment.uf2](firmware/01-movment.uf2?raw=true) | Watch both wheels turn on a stand. See page 4. |
| 2. Walls | [02-maze_navigation.uf2](firmware/02-maze_navigation.uf2?raw=true) | Test the left wall and a corner. See page 4. |
| 3. Colors | [03-tillcolor.uf2](firmware/03-tillcolor.uf2?raw=true) | Teach white, blue and black. See page 5. |
| 4. Camera and gate | [camera_servo.uf2](firmware/camera_servo.uf2?raw=true) | Show one sign and count the drops. See page 6. |
| 5. Full Maze | [04-final_maze.uf2](firmware/04-final_maze.uf2?raw=true) | Use this file for the competition. See page 7. |

> **Before you switch on**
> Raise the wheels and empty the gate for practice. Keep fingers and hair away. The robot can move as soon as it has power.

## Wiring map

Ask an adult to check this map with the battery and both USB cables unplugged. GP numbers are the names used in code. Pin numbers show where the wires go.

[![Pico wiring diagram](docs/pico-maze-wiring.png)](docs/pico-maze-wiring.svg)

[Power and wiring details](docs/wiring.md)

**Shared power**
The robot board supplies regulated 5 V to VSYS, pin 39. The Grove 5 V wire shares pin 39. Both use common ground. Keep VBUS, pin 40, separate. Leave Grove USB-C unplugged on the robot.

**Follow the signal wires**
Grove SDA goes to GP8 (pin 11). SCL goes to GP9 (pin 12). The gate servo uses GP14 (pin 19). The light strip uses GP15 (pin 20).

> **Power check**
> Disconnect battery power before using Pico USB unless an adult has checked that the two supplies are isolated. Never change wires during a round.

## Load a program

A UF2 file gives the Pico one job. Each new file replaces the last one. Keep the five files on your laptop so you can switch jobs at practice.

**1   Choose a job**
Use the links on page 1. Start with 01-movment.uf2. Use the file spelling shown here. Check that the file ends in .uf2.

**2   Get the Pico ready**
Switch off battery power. Put the robot on a stable stand with the wheels clear. Hold BOOTSEL on the Pico while plugging its USB data cable into the computer. Let go.

**3   Copy one file**
Open the RPI-RP2 drive. Copy just the file you chose. The drive disappears when the Pico restarts. That is normal. Keep clear of the wheels and gate.

**4   Read the robot’s messages**
In Arduino IDE, select the Pico port. Open Serial Monitor. Choose 115200 baud. To send a command, type one letter and press Enter. Wait for the reply.

**5   Change jobs**
Switch off and unplug the Pico. Repeat steps 1 to 4 with the next file. The camera has its own model. Copying a Pico file does not change that model.

> **No drive on the computer?**
> Check that you held BOOTSEL before plugging in. Try a cable that carries data. A charging-only cable cannot copy files.

## Wheels, walls and turns

The four driving programs use 195 PWM as the main motor setting. That number controls motor power. Turns and slow moves can use lower settings.

**1   Test the wheels on the stand**
Load 01-movment.uf2. Watch for forward, backward, left and right. Each move lasts two seconds with a one-second pause. The test repeats. Turn it off before moving the robot.

**2   Teach the gyro what still means**
Load 02-maze_navigation.uf2. The gyro measures turns. On the first start, leave the robot completely still for 500 readings. GYRO SAVED means the Pico remembers the correction.

**3   Look for GYRO LOADED**
Walls, Colors and Full Maze share the saved gyro setting on this Pico. A saved setting skips those 500 readings. There is no countdown. Keep the path clear.

**4   Check a corner**
Try a short, flat course with a wall on the left. Aim for about 10 cm between the wall and the left sensor. Watch for a turn before the front touches the wall.

**5   Fix drifting at practice**
Raise the wheels and empty the gate. Keep the stand still. Send g in Serial Monitor, even if a run has started. Wait for GYRO SAVED and MPU READY. If a color menu was open, finish it on page 5.

> **Yellow and GYRO RETRY**
> Let go of the robot and keep the table still. It tries again by itself. If it says GYRO SAVE FAILED, the new setting lasts only until power goes off.

## Teach the floor colors

Load 03-tillcolor.uf2. Keep wheels raised. Hold each sample at the same distance from the floor sensor as a real tile. Use the practice area’s lighting.

**1   Open the color menu**
The menu opens if colors are missing. To teach them again during a run, send c. Wait for COLOR CALIBRATION - ROBOT STOPPED. A gate move may finish first. Keep clear.

**2   Show three samples**
Put white under the sensor and send w. Wait for the reply. Show blue and send b. Wait again. Show black and send k. Keep shadows off the samples.

**3   Check the readings**
Send p. Look for Calculated color thresholds. If the check fails, fix the light and sample height. Send r in the color menu to start the readings over.

**4   Save and restart**
Put white back under the sensor. Stand clear and send s. A white flash means saved. Driving can restart at once. If saving fails, stay on the stand and try s again.

**5   Test on a flat course**
Use flat black paper with room behind the robot. It should back away. On blue it should wait five seconds. Try white between blue tiles. Check the lights on page 8.

> **Remember the letters**
> Use g for the gyro and c for colors. Saving one keeps the other. A computer is needed to send letters. With saved settings, the robot can start on battery power alone.

## Camera and gate

Load camera_servo.uf2 with the gate empty. The test starts by itself. For the first travel check, have an adult disconnect the linkage and check the full 180° swing.

**1   Check the camera**
Open Serial Monitor at 115200. Wait for CAMERA READY. The Grove Vision AI V2 needs the four classes below in this order. Hold one sign still. A sign needs a score of 73% or higher.

| ID | Class | Action |
|---|---|---|
| 0 | Φ  PHI | 2 kits |
| 1 | Ψ  PSI | 1 kit |
| 2 | Ω  OMEGA | 0 kits |
| 3 | NOTHING | No drop |

**2   Count the openings**
One kit takes one cycle. The servo waits at 0°, opens to 180° and comes back to 0°. It waits 0.8 seconds at each position. Keep the sign still. It should react only once.

**3   Get ready for the next sign**
Remove the sign. Point at a blank wall. Look for REARM 1/3, 2/3 and 3/3. The camera needs three NOTHING readings in a row at 55% or more. Wait for READY FOR NEXT SIGN.

**4   Test PSI again**
Show PSI again. Expect one more cycle. A different sign or a weak, empty or failed reading resets the count. If the gate repeats while the same sign stays up, pause and check the scores.

> **Only in this test**
> Send s to pause and close, a to resume or ? for status. A move may finish first. In the color menu, s saves and starts driving.

## Run Full Maze

Do one practice run with the gate empty before loading kits. One Pico core reads the camera. The other drives, reads the floor and gyro, and runs the gate.

**1   Check one real kit first**
In Camera and gate, switch off before loading one kit. Start with no sign visible. Show PSI. Check that just one kit drops and the gate closes. If it sticks, turn off power. Never force the gate.

**2   Load the competition file**
Empty the gate. Load 04-final_maze.uf2 on the stand. Keep the robot still over white. Look for MPU READY, COLOR SENSOR READY and VICTIM CAMERA READY. Driving can start even if the camera fails.

**3   Check the left wall**
Put a sign about 10 cm from the left sensor with a clear path ahead. Full Maze needs a valid left distance of 12.5 cm or less and a sign score of at least 73%. It ignores readings older than half a second.

**4   Watch the first light**
The robot stops. Only the first light flashes red five times. PHI gets two kits, PSI gets one and OMEGA gets none. The gate returns to 0°. The robot can drive again right away.

**5   Move past a blank wall**
Three NOTHING readings in a row at 55% or more let the next sign count. The camera waits 100 ms after each scan. A sign shown again after a blank wall can count again.

> **Count the real kits**
> The Pico starts at eight on every restart. It counts gate openings even when empty. Check the real number and the event limit before you start.

## Read the RGB lights

Look at the whole strip first. A single flashing light means something different from a red strip. The camera-and-gate test uses Serial Monitor instead of the strip.

**Green**
Ready to drive. The wheels may already be moving. Keep the path clear.

**Purple**
Starting, turning or learning colors. Keep the robot still at startup. If the color menu is open, finish page 5.

**White flash**
The Pico saved your colors. It can start driving again right away.

**Blue**
Two blue readings start a five-second wait. The robot then checks the floor and walls. Three white readings let it stop for another blue tile.

**Red strip**
The first black reading stops the wheels. A second makes the robot back up for at least half a second. It needs five white readings before turning around.

**Yellow**
Waiting for a good reading. Keep clear. The robot can move again when the problem clears. See page 9.

**First light only**
Five red flashes mean Full Maze found a sign. The other lights go dark. Watch for the kit count on page 6.

> **Practice check**
> Try a white tile, a blue tile and flat black paper. Leave room behind the robot. Never test at the edge of a table or a real drop.

## When something goes wrong

During a round, ask the official before touching the robot or using a laptop. At practice, use the stand and an empty gate for these checks.

**The wheels stay still**
Check which file you loaded. Camera and gate never drives. In Full Maze, read Serial Monitor. MPU NOT READY points to the turn sensor. A color menu needs the steps on page 5.

**A wall reading stays at -1**
The sensor did not get a usable echo. Try a flat wall about 10 cm away. If it still reads -1, switch off and have an adult check the sensor and wires.

**COLOR SENSOR FAULT**
The robot stops and tries again. Wait for three good readings. If you sent c, wait for the menu. If it stopped while backing up, give it room to finish.

**No sign or only PSI**
Try page 6. Show PHI, PSI, OMEGA and blank paper one at a time. Check each name and score. If every sign says PSI, check the four labels in SenseCraft before loading kits.

**INFERENCE FAILED or status 3**
The camera reply may be late or missing. After five failures in a row the Pico tries to reconnect. If it keeps failing, switch off and have the GP8 and GP9 wires and shared power checked.

**The gate opens only once**
One cycle is right for PSI. Remove the sign and watch the rearm count. If you sent c during a rescue, check how many kits fell. The remaining drops for that sign may be canceled.

> **Stop if the gate jams**
> Turn off power when safe. Never reach into a moving gate. If you smell burning or see smoke, step away and tell an adult or official right away.

## Competition checklist

Use this list in order. Ask the official what you may touch and when you may restart. Save your settings at the practice table.

**Before leaving home**
Pack the robot, charged battery, kits, signs, white, blue and black samples, a USB data cable and this guide. Bring a laptop if allowed. Ask an adult to check power, wires and gate travel.

**At the practice table**
Check the gyro on page 4 and colors on page 5. Test the signs on page 6. Reload 04-final_maze.uf2. Try a turn, a blue stop, flat black paper and a left-wall sign on battery power.

**Before the round**
Switch off. Count the kits and follow the event limit. Check the gate is closed. Unplug USB. Put the robot on the white start tile with the camera facing the left wall.

**When the official says go**
Make sure the path is clear. Switch on once. Move your hands away and let the robot stay still during its checks. There is no separate Go button.

**During the round**
Watch from outside the maze. Blue means wait five seconds. Five red flashes on the first light mean a rescue. Ask before touching the robot, even if it stops.

**At the finish**
The robot cannot tell when time is up. Follow the official’s instructions. Switch off before lifting it. If a restart is allowed, count the real kits again.

> **Last check**
> Full Maze loaded? Colors and gyro saved? Camera facing left? Gate closed? USB unplugged? Path clear?

## For grown-ups and teachers

Both camera programs use 400 kHz I2C on GP8 and GP9. With Seeed Arduino SSCMA 1.0.3 the command AT+INVOKE=1,0,1 requests repeated classifications without image data. The camera test waits up to 10 seconds per request. Full Maze rejects results older than 500 ms. Verify PHI, PSI, OMEGA and NOTHING on the actual Grove before competition.

[Wiring diagram](docs/pico-maze-wiring.png) · [Power and wiring](docs/wiring.md) · [Camera model](docs/victim-vision.md) · [Gate test](camera_servo/README.md) · [Course tests](docs/testing.md) · [Troubleshooting](docs/operation.md)

## Code and build notes

| Sketch | Purpose |
| --- | --- |
| [movment/movment.ino](movment/movment.ino) | Repeating forward, reverse, left, and right motor test |
| [maze_navigation/maze_navigation.ino](maze_navigation/maze_navigation.ino) | Navigation only with MPU6050 and front/left ultrasonic sensors |
| [tillcolor/tillcolor.ino](tillcolor/tillcolor.ino) | Autonomous maze navigation and interactive color calibration |
| [camera_servo.ino](camera_servo/camera_servo.ino) | Automatic camera and gate test |
| [final_maze/final_maze.ino](final_maze/final_maze.ino) | Combined maze navigation, victim vision, and MG90 dispenser firmware |

1. In Arduino IDE Preferences, add the Arduino-Pico package index to **Additional Boards Manager URLs**. [Arduino-Pico installation guide](https://github.com/earlephilhower/arduino-pico/blob/master/docs/install.rst)

   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
2. In Boards Manager, install **Raspberry Pi Pico/RP2040/RP2350** by Earle F. Philhower, III. Select **Raspberry Pi Pico** under Tools > Board.
3. In Library Manager, install **MPU6050_light** and **Adafruit TCS34725**. Accept any requested dependencies. The Arduino-Pico core supplies Wire and EEPROM. Install **Adafruit NeoPixel** for the maze navigation, tile-color, and final maze sketches. Install **Seeed Arduino SSCMA 1.0.3** for the final maze and camera test sketches. The motor test only needs the board core. Use ArduinoJson 7 for the automatic camera test.

# Pico Maze Robot | Grade 5

[Download the student PDF](docs/MAZE-Grade-5.pdf?raw=true)

[Test the servo and camera](#try-the-camera-and-gate) · [Download the test UF2](firmware/vision_test.uf2?raw=true)

**Competition day** [Gyro calibration](#teach-the-gyro-to-stay-straight) · [Recalibrate during a run](#teach-the-floor-sensor) · [RGB lights](#read-the-rgb-lights) · [Start the run](#my-competition-checklist) · [Quick help](#what-if-i-get-stuck)

In the PDF, print pages 7–11 for the practice table and competition. Page 6 is the wiring map. Page 10 is the RGB light guide. Page 11 explains the gyro.

> **Raise the wheels before powering on or flashing.** The motor test starts immediately. Navigation starts as soon as the sensors and saved settings are ready. Keep still for the gyro.

## Meet your maze robot

Can you help a robot find its way and drop the right number of rescue kits?

### What does each part do?

- The Pico is a tiny computer. It runs the steps you give it.
- Two sensors use sound to find walls. A gyro tells the robot how far it has turned.
- A color sensor looks at the floor. A camera looks for signs on the left wall.
- A small motor called a servo opens a gate. A kit falls out when the gate opens.

### Get ready with an adult

- Ask an adult to check the wires and power. Turn off the robot and unplug USB before changing wires.
- Put the robot on a stand so its wheels can spin in the air. Empty the gate. Keep hands and hair away from moving parts.
- Find the power switch. Ask your helper to stay near it. The robot can start moving on its own.

> Point to the part that spots a wall. Which part spots a sign?

## Wiring diagram

Ask an adult to unplug the battery and USB cable before changing wires. The Pico and Grove Vision share power at **VSYS (pin 39)**. The robot board sends 5 V to pin 39. The Grove 5 V wire connects to that same pin. Its GND wire goes to common ground. Leave the Grove USB-C port empty during a run. Pin 40 is VBUS. Keep these pins separate. Ask your helper to check the [power guide](docs/wiring.md) before plugging in USB.

[![Pico wiring map for the motors, camera, kit gate, lights, wall sensors, gyro and floor sensor](docs/pico-maze-wiring.png)](docs/pico-maze-wiring.png)

**Follow a wire.** Find the MG90 kit gate on the left. Trace its blue line to **GP14 p19**. The code calls this spot **GP14**. On the Pico, it is **pin 19**.

**Your turn.** Follow the two green lines from Grove Vision. Which pins do SDA and SCL reach?

[Zoom in on the diagram](docs/pico-maze-wiring.svg) · [Print the wiring map on page 6](docs/MAZE-Grade-5.pdf?raw=true)

## Give the Pico a job

A program is a list of steps. Each blue link below gives the Pico one job. The file name ends in .uf2.

### Pick one file at a time

- [Wheels   /   01-movment.uf2](https://github.com/gautamgogia0106/MAZE/raw/refs/heads/main/firmware/01-movment.uf2)
- [Walls   /   02-maze_navigation.uf2](https://github.com/gautamgogia0106/MAZE/raw/refs/heads/main/firmware/02-maze_navigation.uf2)
- [Colors   /   03-tillcolor.uf2](https://github.com/gautamgogia0106/MAZE/raw/refs/heads/main/firmware/03-tillcolor.uf2)
- [Camera and gate   /   vision_test.uf2](https://github.com/gautamgogia0106/MAZE/raw/refs/heads/main/firmware/vision_test.uf2)
- [Full maze   /   04-final_maze.uf2](https://github.com/gautamgogia0106/MAZE/raw/refs/heads/main/firmware/04-final_maze.uf2)

### Copy the file with your helper

- 1. Download Wheels. It starts as soon as the file loads.
- 2. With the wheels up and battery off, hold BOOTSEL on the Pico. Plug its USB cable into the computer. Let go.
- 3. Open the drive called RPI-RP2. Copy the file to it. The drive goes away when the Pico starts its new job.
- 4. In Arduino IDE, pick the Pico port. Open Serial Monitor and choose 115200. This is where you read and send messages.

> Each new file replaces the last one.

## Wheels, walls and colors

Try one job at a time. Use the file list above each time you switch jobs.

### 1. Wheels • On the stand

- Watch the wheels go forward, backward, left and right. They pause between moves. The test repeats. Turn it off when you finish.

### 2. Walls • On a flat floor

- Ask your helper to set up a short maze with a left wall and a corner. Keep the robot still while it starts.
- Look for a gap of about 10 cm between the left sensor and the wall. Does the robot turn before it hits the wall?

### 3. Colors • Back on the stand

- Keep the floor sensor at its usual height above each sample. If it already knows the colors, raise the wheels and send c to teach it again.
- Send one letter at a time. Use w on white, b on blue and k on black. Wait for a reply each time. Send p to check.
- Put white under the sensor. Send s to save and start. On a flat course, blue means wait five seconds. Black means back away. Use black paper, never a real drop.

> If the colors are mixed up, check the light and try again with the sensor at the same height.

## Try the camera and gate

Empty the gate and raise the wheels before you load Camera and gate (vision_test.uf2). Keep your fingers clear. The gate moves to 0° at startup, even without a camera.

**One drop**  0° closed → 70° open → 0° closed

### 1   Try the empty gate

- In Arduino IDE, open Serial Monitor at 115200. Send one command at a time. Press Enter and wait for each move to finish.
- Send `o` (letter O) to hold the gate open at 70°. Send `c` to close it at 0°.
- Send `1` for one drop. Then send `2` for two drops. Check that the gate closes at 0° between drops and after the last one.

### 2   Check the camera

- Send `?` and look for VICTIM CAMERA READY. Send `v` to see the scores. The gate stays still. Show one sign at a time. Match its ID below.
- If the IDs are wrong, stop. Ask a helper to check the camera model. The Pico file alone cannot teach the camera the signs.

### 3   Test one sign at a time

- Send `a` and show one sign. The camera must see the same sign twice in a row and score it at least 73% each time. Count the openings. Remove the sign and send `a` again for the next test.

| Sign | Camera ID | Gate openings |
|---|---|---|
| Φ PHI | 0 | 2 |
| Ψ PSI | 1 | 1 |
| Ω OMEGA | 2 | 0 |

> In Camera and gate, s stops the test and closes the gate. If the gate buzzes or sticks, switch off power and ask for help. Never force it.

## Run a rescue mission

The test and Full maze use the same angles. The servo starts at 0°, opens to 70° and returns to 0° after every kit.

### Try one real kit

- Stay in Camera and gate. Switch off power before loading one kit. Turn it on. Check that the gate closes and the kit stays inside.
- Send `1`. Did exactly one kit fall out? Did the gate close all the way? If either check fails, switch off and ask for help before adding more kits.
- The test counts drops even when empty. Send `r` while idle to reset the count to eight. Count the real kits yourself.

### Load Full maze

- Load 04-final_maze.uf2 with the gate empty. Keep the robot still on white. Put a sign on the left wall about 10 cm from the left sensor. Place a wall about 30 cm ahead. Full maze checks for a sign only when the left wall is 12.5 cm away or closer.
- Watch for five red flashes on the first light. Count the gate openings. Show a blank wall for three clear camera views before the next sign.
- When the empty test works, switch off. Ask your helper to load the kits. Try a short run on the floor.

> In Full maze, c starts color calibration. In that menu, s saves the colors and starts the robot. The gate test commands only work in Camera and gate.

## Teach the gyro to stay straight

Use `g` in **Walls**, **Colors** or **Full maze** at the practice table.

### What does the Pico remember?

- The gyro senses turns. Even when it sits still, it may report a tiny turn. The Pico measures this error so it can take it away.
- The first time, keep the robot still for 500 readings. The Pico saves the result. All three programs on that Pico can use it. Next time, GYRO LOADED means it skipped the 500 readings. The robot can move right after its checks.

### How to calibrate again

- Put the robot on a steady stand with the wheels up and gate empty. Use a USB data cable. Open Arduino IDE, pick the Pico port and open Serial Monitor at 115200.
- Send `g` or `G` and press Enter. The motors stop. A gate sweep may finish first. Keep the robot still while the lights are purple.
- Look for GYRO SAVED. Stay clear. Driving can start again right away. If you were in the color menu, it stays open. Finish the colors on page 7.

### When should I repeat the test?

- Try a straight path and a corner at practice. If the robot drifts, the room is much warmer or colder, or you changed the gyro, repeat the test with `g`.
- Yellow and GYRO RETRY? Stop touching the robot. It tries again on its own. If it keeps trying, switch off and ask for help.
- GYRO SAVE FAILED means the new setting works for this run only. Try `g` again at practice. Check the next start for GYRO LOADED.

> Remember: g teaches the gyro. In Colors and Full maze, c teaches floor colors. One does not erase the other.

## Teach the floor sensor

Colors and Full maze  /  Start here if the robot mixes up tiles

### 1   Get ready at the practice table

- Put the robot on a stand with its wheels up and gate empty. Use the same light and sensor height as on the floor.
- Use a USB data cable. In Arduino IDE, pick the Pico port. Open Tools > Serial Monitor. Choose 115200. Type one letter and press Enter.

### 2   Recalibrate during a run

- Send c or C while driving, turning, backing up or waiting on blue. Keep the wheels raised. There is no start delay. If the color menu is already open, go to step 3.
- Wait for COLOR CALIBRATION - ROBOT STOPPED. Check the wheels and gate have stopped. A camera check or gate move may finish first. If the lights stay yellow, see page 9.

### 3   Take three readings

- w   Put white under the sensor. Send w. Wait for the reply.
- b   Switch to blue. Send b. Wait for the reply.
- k   Switch to black. Send k. Wait for the reply.
- p   Send p to check. Look for “Calculated color thresholds”. If the check fails, fix shadows, send r and repeat step 3.

### 4   Save and start again

- Put white back under the sensor. Face the path. Keep clear and send s. A white flash means saved. The wheels can start right away. If saving fails, the robot stays still. Try s again.
- The old move is canceled. The Pico keeps your colors when power is off. You can run on battery alone. To send c, you need a computer.

> Check the program first. In Camera and gate, c closes the gate and s stops the test. Use Colors or Full maze to teach colors.

## My competition checklist

On the day  /  Read this before switching on

### Pack before you leave

- Bring the robot, charged battery, kits, three color samples, signs, this guide and a USB data cable. Bring a laptop for practice if allowed.
- Before you travel, have an adult check power, wiring, camera training and gate travel. Practice using the power switch with the robot on its stand.

### At the practice table

- Test the signs and gate (page 4). Then load Full maze again. The camera test cannot drive the robot.
- Check the colors (page 7). Look for MPU READY, COLOR SENSOR READY and VICTIM CAMERA READY. A robot can drive even if the camera fails.
- Practice on battery power alone. Check one turn. Try blue followed by flat black paper, with space behind the robot. Try a sign with the gate empty.

### At the start line

- Ask the official when to switch on and what to do if you get stuck. Keep the robot off. Check the kit count. The code expects eight at each restart. Follow the event limit.
- Place the robot on the white start tile facing the course. Check the camera faces left. Remove the USB cable. Wait for permission.
- Switch on once and move your hands away. Sensor checks start right away, even without USB. Keep the robot still while it checks the gyro. With saved colors, it drives as soon as the checks finish.
- Watch from outside the maze. At the finish, ask the official before you switch off. The robot does not know when the round ends.

> There is no separate Go button. Clear the path before switching on. During a round, ask the official before touching the robot or using a laptop.

## What if I get stuck?

Quick help  /  Ask the official before touching the robot

### Yellow lights or no movement

- The robot stops and tries again if it cannot read the floor. After three good readings, it checks the floor again. If you sent c, wait for the color menu. You do not have to send c again.
- If the sensor failed while backing up, the robot waits for five white readings before it turns. Keep clear. It can move again on its own.
- If yellow stays on, ask for help. At practice, check the battery and read Serial Monitor. MPU NOT READY means the turn sensor needs help. COLOR SENSOR FAULT means the floor sensor needs help.

### No camera flashes or missing kits

- In Full maze, put one sign on the left wall at practice. Aim for 10 cm from the left sensor. Put a wall about 30 cm ahead. Show a blank wall for three clear views between signs.
- If you send c during a rescue, the flashing can stop early. The gate finishes a sweep it has started and skips any drops left for that sign. Count the real kits. Recalibration keeps the count in memory.
- If you see VICTIM CAMERA UNAVAILABLE, the gate will not run in Full maze. Try the test on page 4. Load Full maze again afterward.

### Stopping and restarting

- If the gate sticks, never push it with your fingers. Switch off when safe. Ask for help. Switch off before lifting the robot.
- Each restart sets the count back to eight. Check the real kits. Restart only with permission, then follow page 8.

> If you see smoke or smell burning, step away and tell an official right away. Leave wiring and battery repairs to an adult.

## Read the RGB lights

In Colors and Full maze, look at which lights are on. Only Full maze uses the first light for signs.

| Lights | Meaning | What happens |
|---|---|---|
| **Green** | Ready to drive | Keep the path clear. The robot may already be moving. |
| **Purple** | Getting ready or turning | Keep still at startup. Purple also shows while you teach colors and on turns. |
| **White** | Colors saved | A quick white flash means the save worked. The wheels may already be moving. |
| **Blue** | Blue tile | Two blue readings start a five-second pause. Then the robot checks the floor and walls again. Three white readings let it stop for blue again. |
| **Red strip** | Black tile | It stops at the first black reading. A second black reading makes it back up. It backs up for at least half a second and needs five white readings to turn around. It can spot black again right away. |
| **Yellow** | Waiting for help or a new reading | Stand clear. The robot can start moving again when the problem clears. See page 9. |
| **First light** | Five red flashes mean a sign | Only the first light flashes. The rest go dark. In Full maze, PHI gets two kits, PSI gets one and OMEGA gets none. |

## For grown-ups and teachers

[Wiring diagram](docs/pico-maze-wiring.png) · [Power and wiring](docs/wiring.md) · [Camera model](docs/victim-vision.md) · [Gate test](docs/vision-test.md) · [Course tests](docs/testing.md) · [Troubleshooting](docs/operation.md)

## Code and build notes

| Sketch | Purpose |
| --- | --- |
| [final_maze/final_maze.ino](final_maze/final_maze.ino) | Combined maze navigation, victim vision, and MG90 dispenser firmware |
| [tillcolor/tillcolor.ino](tillcolor/tillcolor.ino) | Autonomous maze navigation and interactive color calibration |
| [maze_navigation/maze_navigation.ino](maze_navigation/maze_navigation.ino) | Navigation only with MPU6050 and front/left ultrasonic sensors |
| [movment/movment.ino](movment/movment.ino) | Repeating forward, reverse, left, and right motor test |
| [vision_test.ino](vision_test/vision_test.ino) | Camera and gate test |

1. In Arduino IDE Preferences, add the Arduino-Pico package index to **Additional Boards Manager URLs**. [Arduino-Pico installation guide](https://github.com/earlephilhower/arduino-pico/blob/master/docs/install.rst)

   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
2. In Boards Manager, install **Raspberry Pi Pico/RP2040/RP2350** by Earle F. Philhower, III. Select **Raspberry Pi Pico** under Tools > Board.
3. In Library Manager, install **MPU6050_light** and **Adafruit TCS34725**. Accept any requested dependencies. The Arduino-Pico core supplies Wire and EEPROM. Install **Adafruit NeoPixel** for the maze navigation, tile-color, and final maze sketches. Install **Seeed Arduino SSCMA 1.0.3** for the final maze and camera test sketches. The motor test only needs the board core.

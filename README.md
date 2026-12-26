# Pico Maze Robot | Grade 5

[Download the student PDF](docs/MAZE-Grade-5.pdf?raw=true)

**Competition day** [Recalibrate during a run](#teach-the-floor-sensor) · [RGB lights](#read-the-rgb-lights) · [Start the run](#my-competition-checklist) · [Quick help](#what-if-i-get-stuck)

In the PDF, print pages 7–10 for the practice table and competition. Page 6 is the wiring map. Page 10 is the RGB light guide.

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

- 1. Start with Wheels. Download the file to your computer.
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

- Keep the floor sensor at its usual height above each sample. If it already knows the colors, send c during the three-second countdown to teach it again.
- Send one letter at a time. Use w on white, b on blue and k on black. Wait for a reply each time. Send p to check.
- Put white under the sensor. Send s to save and start. On a flat course, blue means wait five seconds. Black means back away. Use black paper, never a real drop.

> If the colors are mixed up, check the light and try again with the sensor at the same height.

## Try the camera and gate

Load Camera and gate. The wheels stay still. Start with an empty gate. Send one command at a time in Serial Monitor.

### Read the signs first

- Send ? for help. Look for VICTIM CAMERA READY. This means the Pico can talk to the camera.
- Send v to see what the camera finds. Show one sign at a time. Check its number below. The gate stays still.
- If the numbers are wrong, stop. Ask an adult to check the picture model on the camera. The Pico file does not teach it the signs.

### Check the empty gate

- Send c to close it. Send o to open it. Send c again. If the gate gets stuck, switch off power and tell your helper.
- Send 1 for one opening. Wait for it to close. Send 2 for two openings. These tests also work without a camera.

### Match a sign to a kit count

- Send a to try one sign. The camera must see the same sign twice with a score of at least 80% each time. Send a again for the next sign.
- 0   Φ   PHI = 2 kits      1   Ψ   PSI = 1 kit      2   Ω   OMEGA = 0 kits

> In this test, s stops the test and closes the gate if in use. In Colors, s saves and starts.

## Run a rescue mission

First try the kit gate on the stand. Then let your robot try a short maze with a helper.

### Try one real kit

- Stay in Camera and gate. Switch off power to load one kit. Turn it on and send 1. Did just one kit fall out?
- The Pico counts gate moves, even when empty. It starts at eight after a restart. Send r to reset the test count to eight. Always check the real kits yourself.

### Load Full maze

- Use the last file above. Start with the gate empty. Keep the robot still on white while it starts. The gate may move at startup.
- Put a sign on the left wall about 10 cm from the left sensor. Put a wall ahead, about 30 cm away. Both wall sensors need a clear view.
- Watch for five red flashes. Then count the gate openings. Show a blank wall for three clear camera views before the next sign.
- When the empty test works, switch off power. Ask your helper to load the kits. Try a short run on the floor.

> The full maze program checks for signs only when the left wall is 12.5 cm away or closer.

## Teach the floor sensor

Colors and Full maze  /  Start here if the robot mixes up tiles

### 1   Get ready at the practice table

- Put the robot on a stand with its wheels up and gate empty. Use the same light and sensor height as on the floor.
- Use a USB data cable. In Arduino IDE, pick the Pico port. Open Tools > Serial Monitor. Choose 115200. Type one letter and press Enter.

### 2   Recalibrate during a run

- Send c or C while driving, turning, backing up or waiting on blue. You can also send it during the startup countdown. If the color menu is already open, go to step 3.
- Wait for COLOR CALIBRATION - ROBOT STOPPED. Check the wheels and gate have stopped. A camera check or gate move may finish first. If the lights stay yellow, see page 9.

### 3   Take three readings

- w   Put white under the sensor. Send w. Wait for the reply.
- b   Switch to blue. Send b. Wait for the reply.
- k   Switch to black. Send k. Wait for the reply.
- p   Send p to check. Look for “Calculated color thresholds”. If the check fails, fix shadows, send r and repeat step 3.

### 4   Save and start again

- Put white back under the sensor. Face the path. Keep clear and send s. A white flash means saved. The wheels can start after three seconds. If saving fails, the robot stays still. Try s again.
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
- Switch on once and move your hands away. Sensor checks start right away, even without USB. Keep the robot still while it learns which way it faces. With saved colors, it drives after the checks and a three-second countdown.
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
| **Purple** | Getting ready or turning | Keep still at startup. Purple also shows while you teach colors, during the countdown and on turns. |
| **White** | Colors saved | A quick white flash means the save worked. The three-second countdown has started. |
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
3. In Library Manager, install **MPU6050_light** and **Adafruit TCS34725**. Accept any requested dependencies. The Arduino-Pico core supplies Wire and EEPROM. Install **Adafruit NeoPixel** for the maze navigation, tile-color, and final maze sketches. Install **Seeed Arduino SSCMA** for the final maze and camera test sketches. The motor test only needs the board core.

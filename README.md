# Pico Maze Robot | Grade 5

[Download the student PDF](docs/MAZE-Grade-5.pdf?raw=true)

**Competition day** [Teach the colors](#teach-the-floor-sensor) · [Start the run](#my-competition-checklist) · [Quick help](#what-if-i-get-stuck)

In the PDF, print pages 7–9 for the practice table and competition. Page 6 is the wiring map.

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

Practice table  /  Before the round

### 1   Set up the real program

- Use Full maze (04-final_maze.uf2). Page 2 shows how to load it. Leave the gate empty. Put the wheels on a stand. Keep the color sensor as far above each sample as it sits above the floor.
- Open Arduino IDE. Pick the Pico port, then Tools > Serial Monitor. Set the speed to 115200. Type one letter in the box and press Enter.

### 2   Start a color check

- Keep the robot still. It checks its gyro each time it starts. Wait for the color prompt. If you see “Using saved tile thresholds”, send c during the three-second countdown. If you miss it, send c while the wheels are still up. Wait for the wheels to stop.

### 3   Show one color at a time

- w   Put white under the sensor. Send w. Wait for the reading.
- b   Swap in blue. Send b. Wait for the reading.
- k   Swap in black. Send k. Wait for the reading.
- p   Send p. Look for “Calculated color thresholds”. If it fails, check for shadows, send r and repeat all three colors.

### 4   Save and test

- Put white back. Keep hands clear. Send s and look for “CALIBRATION SAVED TO PICO FLASH”. The wheels can start in three seconds. If you see “SAVE FAILED”, keep the robot on the stand and try s again.
- After saving, switch off and unplug USB. Try a battery start on the stand. If the wheels run on their own, the Pico remembered your colors.

> The Pico remembers the colors after power is off. Test again if the light or sensor height changes.

## My competition checklist

On the day  /  Read this before switching on

### Pack before you leave

- Bring the robot, charged battery, kits, three color samples, signs, this guide and a USB data cable. Bring a laptop for practice if allowed.
- Before you travel, have an adult check power, wiring, camera training and gate travel. Practice using the power switch with the robot on its stand.

### At the practice table

- Test the signs and gate (page 4). Then load Full maze again. The camera test cannot drive the robot.
- Check the colors (page 7). Look for MPU READY, COLOR SENSOR READY and VICTIM CAMERA READY. A robot can drive even if the camera fails.
- Try a short run on battery power alone. Check one turn, a blue stop and a black retreat. Use a flat black sample. Test a sign with an empty gate.

### At the start line

- Ask the official when to switch on and what to do if you get stuck. Keep the robot off. Check the kit count. The code expects eight at each restart. Follow the event limit.
- Place the robot on the white start tile facing the course. Check the camera faces left. Remove the USB cable. Wait for permission.
- Switch on once. Move your hands away. Keep the robot still. Without USB it can wait about eight seconds before checking the sensors. Purple means wait. After the checks and a three-second countdown, it drives by itself.
- Watch from outside the maze. At the finish, ask the official before you switch off. The robot does not know when the round ends.

> There is no separate Go button in this program. Green can also show at power-up. Keep clear as soon as you switch on.

## What if I get stuck?

Quick help  /  Keep this page beside the course

### What should I see?

- Blue tile: wait about five seconds. Black tile: the robot should back away. Purple during a turn is normal.
- Five red flashes on the first light mean a sign was found. Watch the gate after the flashes. PHI gets two kits, PSI gets one and OMEGA gets none.

### The robot stays still

- During a round, ask the official before touching it. At the practice table, check the switch and battery. Make sure Full maze is loaded.
- If the robot asks for colors, it needs Serial Monitor. Use page 7. If the lights stay red or you see MPU NOT READY or COLOR SENSOR FAILED, turn it off and ask for help.

### The camera or gate misses a sign

- At practice, face the camera toward one clear sign on the left. The left sensor should read about 10 cm. Keep a wall in front about 30 cm away. Show a blank wall between signs.
- If the gate sticks, cut power when safe. Never push it with your fingers. Use page 4 at the practice table. If you see VICTIM CAMERA UNAVAILABLE, the gate will not work in Full maze. Load Full maze again after testing.

### Stop or restart

- When allowed, switch off before lifting the robot. Count the kits still inside. A restart resets the count to eight even if the gate is empty.
- Restart only with permission. Put the robot where the official says, then repeat the start steps on page 8.

> If you see smoke or smell burning, step away and alert an official right away. Leave battery and wiring repairs to an adult.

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

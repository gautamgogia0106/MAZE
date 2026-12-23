# Pico Maze Robot | Grade 5

[Download the student PDF](docs/MAZE-Grade-5.pdf?raw=true)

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

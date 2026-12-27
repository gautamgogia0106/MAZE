# Victim vision and kit dispenser

Check the camera, strip and optional servo against the [Stage 4 wiring diagram](pico-maze-wiring.svg) and [pin table](wiring.md#signal-connections-for-stage-4).

This firmware implements the identification signal in sections 4.2 and 5.6 of the [2026 RoboCupJunior Rescue Maze final rules](https://rescue.rcj.cloud/events/2026/Rules/RCJRescueMaze2026-final.pdf). It uses a left-facing OV5647, the Grove Vision AI V2 for onboard inference, and a dedicated red identification pixel visible to the referee.

## Connections

See the [complete Pico wiring diagram](wiring.md) for power distribution and the other sensors.

| Device | Pico connection |
| --- | --- |
| Grove SDA | GP8, physical pin 11 |
| Grove SCL | GP9, physical pin 12 |
| Grove GND | Common ground |
| WS2812B data input | GP15, physical pin 20, directly to strip DIN |
| MG90 signal | GP14, physical pin 19 |
| MG90 power | Robot PCB 5 V if within the servo's rated range, with shared Pico ground |

Connect the OV5647 ribbon to the Grove module with power disconnected and check the ribbon orientation against [Seeed's camera guide](https://wiki.seeedstudio.com/Grove-vision-ai-v2-camera-supported/). On this robot the Grove 5 V wire shares Pico VSYS (pin 39) with the regulated PCB supply. Grove GND connects to common ground. Leave Grove USB-C unplugged during robot operation. Verify that both I²C lines idle at 3.3 V before connecting them. Use an I²C level shifter if your adapter pulls them to 5 V. The Grove uses address `0x62` on `Wire` (I²C0), with SDA on GP8 and SCL on GP9. Keep this pair separate from the MPU6050 on GP6/GP7 and the TCS34725 on GP10/GP11. Power the servo from the PCB 5 V rail if rated for it, and check that the rail can supply the current for the loaded gate. Keep its power lead off the Pico's 3V3 output and verify that the servo accepts a 3.3 V control signal.

## WS2812B status and identification

Connect the strip’s 5 V pad to the robot PCB’s regulated 5 V output. Connect strip GND to the PCB ground shared with the Pico. Connect GP15 directly to DIN with a short wire. See the [PCB-powered wiring diagram](wiring.md#ws2812b-wiring-from-the-robot-pcb).

Install **Adafruit NeoPixel** in Arduino IDE. Set `STRIP_PIXEL_COUNT` to the number of pixels you are driving (default eight, minimum two). `STRIP_BRIGHTNESS` sets the brightness (default 48 of 255). Use a short strip segment if you only need a status indicator.

| Robot state | Pixel 0 (first after DIN) | Pixels 1 onward |
| --- | --- | --- |
| Normal navigation | Off | Green |
| Power-up and MPU6050 calibration | Off | Purple |
| Gyro turn and settling period | Off | Purple |
| Color calibration | Off | Purple, briefly white when saved |
| Black tile detected | Off | Red before and during retreat |
| Sensor or navigation recovery | Off | Yellow |
| Blue tile stop | Off | Solid blue for five seconds, then green |
| Confirmed victim | Red, 500 ms on and 500 ms off for five cycles | Off until the robot finishes the victim action, then green |

Label or physically separate the first pixel so the referee can identify it as the dedicated victim indicator. Confirm visibility and the proposed mounting with your referee before a run. The remaining pixels show only status.

## Train and deploy the detector

1. Mount the camera facing the left wall and frame markers at the rulebook height with the robot at its normal wall-following distance. Keep the camera's field of view below the wall top.
2. Collect images with the installed OV5647. Train an SSCMA-compatible **object detection** model with the three letter classes below, in the exact numerical order. Include rotated letters and varied lighting. Use blank walls, unrelated symbols, and cognitive rings as negative examples with no victim boxes. Hold out images from different walls and lighting for validation.
3. Deploy the model over USB using [Seeed's custom model guide](https://wiki.seeedstudio.com/grove_vision_ai_v2_sscma/). Verify the actual numerical class IDs, bounding boxes, and 0–100 confidence scores in the preview before enabling the firmware. A stock camera demo model uses a different class map.
4. Install **Seeed Arduino SSCMA** in Arduino IDE and accept its dependencies, including ArduinoJson if prompted. Flash the [camera-enabled Stage 4 UF2](../firmware/04-final_maze.uf2?raw=true), or compile and upload [`final_maze.ino`](../final_maze/final_maze.ino) for the Pico. Inference runs onboard during navigation.

| Class ID | Label | Kits requested |
| ---: | --- | ---: |
| 0 | PHI (Φ), harmed | 2 |
| 1 | PSI (Ψ), stable | 1 |
| 2 | OMEGA (Ω), unharmed | 0 |

This firmware identifies the three letter victims. Use a three-class model and verify the numeric IDs on the Grove module before loading kits.

## Verify the signal and dispenser

Complete the [navigation and corner tests](testing.md#2-maze-navigation-only) with Stage 2 first. The Stage 4 download enables both victim vision and the dispenser.

- Core 0 handles driving, sonar, the dispenser and the gyro and color sensor on Wire1. Core 1 runs the Grove camera on Wire (GP8 and GP9). No rewiring is needed. Camera startup runs in the background and retries if the module is unavailable.
- Start with the wheels raised and the gate empty. At a close left wall the first scan runs during navigation. Look for `VICTIM TARGET` and `SCORE`. A score above 72% stops the robot for a second scan after at least 120 ms. Both scans must agree and exceed 72%, and the wall must still be close. Stage 4 rejects first results older than 500 ms and cancels confirmation after 2.2 seconds. The separate bench sketch still requires 80%. The dedicated first pixel flashes red for five cycles while all status pixels are dark.
- The default 12.5 cm limit is a side-wall range gate. Measure the actual distance to the target at the point the robot stops. A side-wall reading alone cannot prove the robot is within 15 cm of an off-axis target. Tune the mount and reduce the limit if needed. Check braking distance, rotating the actual 2026 markers and including cognitive rings and unrelated symbols. If the motor driver coasts when both inputs go low, confirm that the chassis is fully stationary before the first flash and increase the settling time if needed.
- The current camera covers the left wall during the main navigation loop. Three successful frames with **no reported letter boxes** rearm the signal after a victim. The latch suppresses continuous sightings. It cannot recognize a previously seen victim after leaving and revisiting the wall.
- For the MG90, test the gate unloaded first. Adjust `KIT_CLOSED_ANGLE`, `KIT_RELEASE_ANGLE`, and `KIT_SERVO_SETTLE_MS` to match your mechanism. The starter values are placeholders. Test with one kit before filling the magazine. Reboot to reset the count after testing. Mount the chute toward the left wall and verify each kit lands entirely within 15 cm of the target. Load the number declared in `KITS_LOADED_AT_START` (eight or fewer). The remaining count tracks commanded drops and resets on a Pico reboot. It does not sense jams or empty slots.
- An unavailable Grove module leaves navigation available and the identification LED off. Check Serial Monitor for `VICTIM CAMERA READY` and use the Serial Monitor for bench tests. Hardware timing, model accuracy, and kit placement need on-robot checks. The existing serial-based startup still needs a physical competition start control under section 4.2.

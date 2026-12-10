# Victim vision and kit dispenser

This firmware implements the identification signal in sections 4.2 and 5.6 of the [2026 RoboCupJunior Rescue Maze final rules](https://rescue.rcj.cloud/events/2026/Rules/RCJRescueMaze2026-final.pdf). It uses a left-facing OV5647, the Grove Vision AI V2 for onboard inference, and a dedicated red identification pixel visible to the referee.

## Connections

See the [complete Pico wiring diagram](wiring.md) for power distribution and the other sensors.

| Device | Pico connection |
| --- | --- |
| Grove SDA | GP6, physical pin 9 |
| Grove SCL | GP7, physical pin 10 |
| Grove GND | Common ground |
| WS2812B data input | GP15, physical pin 20 → 5 V-powered 74AHCT125 → 330 Ω resistor → strip DIN |
| MG90 signal | GP14, physical pin 19 |
| MG90 power | Regulated supply suitable for your servo, with the servo and Pico grounds connected |

Connect the OV5647 ribbon to the Grove module with power disconnected and check the ribbon orientation against [Seeed's camera guide](https://wiki.seeedstudio.com/Grove-vision-ai-v2-camera-supported/). For bring-up, power the Grove board through its USB-C supply and connect SDA, SCL and ground to the Pico. Verify that both I²C lines idle at 3.3 V before connecting them. Use an I²C level shifter if your adapter pulls them to 5 V. The Grove uses I²C1 on address 0x62. The MPU6050 and TCS34725 remain on I²C0. Power the servo from a suitable regulated supply with enough current for the loaded gate. Keep its power lead off the Pico's 3V3 output and verify that the servo accepts a 3.3 V control signal.

## WS2812B status and identification

Connect the strip’s 5 V pad to a regulated 5 V supply sized for the number of pixels, and join strip ground, level shifter ground, and Pico ground. For the 74AHCT125 channel, connect its active-low enable to ground, its input to GP15, and its output to the 330 Ω resistor near the strip DIN. Add a 500–1000 µF capacitor rated for at least 6.3 V between strip 5 V and ground. Observe capacitor polarity and use the input end of the strip. The Pico GPIO drives data only. [WS2812B wiring reference](https://learn.adafruit.com/adafruit-neopixel-uberguide/basic-connections)

For a strip revision that accepts 3.3 V data at 5 V, connect GP15 directly to DIN with a short data wire. The 330 Ω series resistor is optional for this connection. See the [direct data option](wiring.md#ws2812b-data).

Install **Adafruit NeoPixel** in Arduino IDE. Set `STRIP_PIXEL_COUNT` to the number of pixels you are driving (default eight, minimum two). `STRIP_BRIGHTNESS` sets the brightness (default 48 of 255). Use a short strip segment if you only need a status indicator.

| Robot state | Pixel 0 (first after DIN) | Pixels 1 onward |
| --- | --- | --- |
| Power-up and normal navigation | Off | Green |
| Color calibration, including the start countdown | Off | Purple |
| Blue tile stop | Off | Solid blue for five seconds, then green |
| Confirmed victim | Red, 500 ms on and 500 ms off for five cycles | Off until the robot finishes the victim action, then green |

Label or physically separate the first pixel so the referee can identify it as the dedicated victim indicator. Confirm visibility and the proposed mounting with your referee before a run. The remaining pixels show only status.

## Train and deploy the detector

1. Mount the camera facing the left wall and frame markers at the rulebook height with the robot at its normal wall-following distance. Keep the camera's field of view below the wall top.
2. Collect images with the installed OV5647. Train an SSCMA-compatible **object detection** model with the six classes below, in the exact numerical order. Label each valid ring target by the sum of all five ring values, including adjacent rings of the same color. Include all official marker types, rotations, valid ring combinations, and varied lighting. Use blank walls, unrelated symbols, and invalid ring sums as negative examples. Hold out images from different walls and lighting for validation.
3. Deploy the model over USB using [Seeed's custom model guide](https://wiki.seeedstudio.com/grove_vision_ai_v2_sscma/). Verify the actual numerical class IDs, bounding boxes, and 0–100 confidence scores in the preview before enabling the firmware. A stock camera demo model uses a different class map.
4. Install **Seeed Arduino SSCMA** in Arduino IDE and accept its dependencies, including ArduinoJson if prompted. Set `VICTIM_VISION_ENABLED` to `true` in [`final_maze.ino`](../final_maze/final_maze.ino), then verify and upload the sketch as usual. Inference runs onboard during navigation.

| Class ID | Label | Kits requested |
| ---: | --- | ---: |
| 0 | PHI (Φ), harmed | 2 |
| 1 | PSI (Ψ), stable | 1 |
| 2 | OMEGA (Ω), unharmed | 0 |
| 3 | RING SUM 2, harmed | 2 |
| 4 | RING SUM 1, stable | 1 |
| 5 | RING SUM 0, unharmed | 0 |

Ring values from black through blue are −2, −1, 0, +1 and +2 respectively for black, red, yellow, green and blue. The Pico consumes the trained detector's class ID. Model weights are hardware-dependent and must be trained and deployed before use.

## Verify the signal and dispenser

- Start with the wheels raised and the dispenser disabled. With a valid close left-wall reading, the robot stops for inference. Two consecutive results must agree at 80% confidence or higher, with a fresh close-range reading before signaling. The dedicated first pixel flashes red for five cycles while all status pixels are dark.
- The default 12.5 cm limit is a side-wall range gate. Measure the actual distance to the target at the point the robot stops. A side-wall reading alone cannot prove the robot is within 15 cm of an off-axis target. Tune the mount and reduce the limit if needed. Check braking distance, rotating the actual 2026 markers and including invalid rings and unrelated symbols. If the motor driver coasts when both inputs go low, confirm that the chassis is fully stationary before the first flash and increase the settling time if needed.
- The current camera covers the left wall during the main navigation loop. Three successful frames with **no reported boxes** rearm the signal after a victim. The latch suppresses continuous sightings. It cannot recognize a previously seen victim after leaving and revisiting the wall.
- For the MG90, test the gate unloaded first. Adjust `KIT_CLOSED_ANGLE`, `KIT_RELEASE_ANGLE`, and `KIT_SERVO_SETTLE_MS` to match your mechanism. The starter values are placeholders. Set `KIT_DISPENSER_ENABLED` to `true` only once one release-and-close sweep reliably drops one kit. Mount the chute toward the left wall and verify each kit lands entirely within 15 cm of the target. Load the number declared in `KITS_LOADED_AT_START` (eight or fewer). The remaining count tracks commanded drops and resets on a Pico reboot. It does not sense jams or empty slots.
- An unavailable Grove module leaves navigation available and the identification LED off. Check startup for `VICTIM CAMERA READY` and use the Serial Monitor for bench tests. Hardware timing, model accuracy, and kit placement need on-robot checks. The existing serial-based startup still needs a physical competition start control under section 4.2.

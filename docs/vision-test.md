# Grove Vision and MG90 bench test

This separate [Pico sketch](../vision_test/vision_test.ino) holds GP0–GP3 low. It needs no sonar, gyro, RGB strip or tile sensor. The servo moves to 0° at startup, even without a camera. Keep the gate empty and fingers clear before powering on. Automatic dispensing starts off.

1. **Prepare the bench.** Switch power off, raise the wheels and empty the gate. Use the [Stage 4 wiring](wiring.md) for Grove Vision (GP8 SDA, GP9 SCL, common ground) and MG90 (GP14 signal, rated external supply, common ground). Check USB power isolation before connecting the PC. Keep fingers clear of the gate.
2. **Install the test.** Hold BOOTSEL while plugging the Pico into USB. Copy [vision_test.uf2](../firmware/vision_test.uf2?raw=true) to RPI-RP2. This replaces navigation on the Pico. To build from source, use Raspberry Pi Pico (RP2040), Seeed Arduino SSCMA and its dependencies. The Arduino-Pico core supplies Servo and Wire.
3. **Check communication.** Open Serial Monitor at 115200 baud. Send one lowercase command at a time. Send `?` to repeat startup status. If you see `VICTIM CAMERA UNAVAILABLE`, check power, ground, GP8/GP9 and address 0x62, then reboot with Grove powered. Manual gate commands work independently.
4. **Check the model.** Send `v`. Hold one symbol in view and check the numeric ID and confidence. Labels are assigned by the Pico, so verify the [deployed model](victim-vision.md) against the actual symbols. A blank wall should give NOTHING (ID 3). Use the four-class image classifier. Inference errors stop scanning. Send `s` to stop.
5. **Check travel unloaded.** Send `c` to close, then `o` to hold open and `c` to close again. Stop power if the mechanism binds. Adjust CLOSED (0°), OPEN (70°) and MOVE_MS (400 ms) in the sketch if needed. Recompile after edits. Send `1` and then `2`, waiting for each sequence to finish. Check that each sweep goes from 0° to 70° and back to 0°.
6. **Check dispensing.** With power off, load one kit. Restart, send `1` and verify exactly one kit drops. Check two kits separately. The estimate starts at eight on every boot and counts commanded releases even when empty. Manual open/close does not affect the estimate. No sensor detects jams.
7. **Test both together.** Start empty. Send `a` for each row below. The same highest-scoring supported ID must reach at least 73% in two consecutive frames. The sketch disarms after one identification, including OMEGA. There is no wall-distance check. Remove the marker before rearming.

| Marker | Expected ID | Serial label | Release cycles |
| --- | --- | --- | --- |
| Ω | 2 | OMEGA | 0 |
| Blank wall | 3 | NOTHING | 0 (stays armed) |
| Ψ | 1 | PSI | 1 |
| Φ | 0 | PHI | 2 |

## Serial commands

| Send | Action |
| --- | --- |
| `?` | Print help, camera initialization status and estimated kits |
| `v` | Stream detections without dispensing |
| `a` | Arm one automatic identification and dispensing test |
| `s` | Stop scanning, cancel remaining sweeps and close an attached gate |
| `o` / `c` | Hold open / close and cancel |
| `1` / `2` | Command one / two complete sweeps if stock allows |
| `r` | Reset estimated stock to eight while idle |

A camera request can delay serial commands. Keep the power switch accessible. After testing, restore [04-final_maze.uf2](../firmware/04-final_maze.uf2?raw=true) for navigation. Any custom servo angles must also be applied to the final sketch and rebuilt.

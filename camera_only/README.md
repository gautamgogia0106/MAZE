# Grove Vision AI V2 camera-only test

1. Leave the servo and motors disconnected. Use the existing camera connection with SDA on GP8 and SCL on GP9. Keep SenseCraft disconnected.
2. Flash [camera_only.uf2](../firmware/camera_only.uf2?raw=true) to the Pico. This replaces the active Pico program and leaves the Grove model in place.
3. Open Serial Monitor at 115200 baud. Watch ten calls with a blank background, then hold PHI, PSI and OMEGA still in turn. Record the status, time, target and score.
4. To return to driving, flash [Final Maze](../firmware/04-final_maze.uf2?raw=true).

The sketch uses one core and the standard Seeed SSCMA invoke function. It waits 200 ms after each call. The installed library defaults to 400 kHz and separate 1-second waits for acknowledgement and event. This differs from the custom 10-second test. Status 3 alone cannot tell which reply failed or whether the Grove returned an error.

A successful call with no classes is different from target 3 (NOTHING). Expected IDs are 0 PHI, 1 PSI, 2 OMEGA and 3 NOTHING. If initialization fails, restart after checking connections. The sketch never reconnects automatically.

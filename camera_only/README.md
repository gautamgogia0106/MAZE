# Grove Vision AI V2 camera-only test

1. Leave the servo and motors disconnected. Use the existing camera connection with SDA on GP8 and SCL on GP9. Keep SenseCraft disconnected.
2. Flash [camera_only.uf2](../firmware/camera_only.uf2?raw=true) to the Pico. This replaces the active Pico program and leaves the Grove model in place.
3. Open Serial Monitor at 115200 baud. Watch ten calls with a blank background, then hold PHI, PSI and OMEGA still in turn. Record the status, time, target and score.
4. To return to driving, flash [Final Maze](../firmware/04-final_maze.uf2?raw=true).

The sketch uses one core and the standard Seeed SSCMA invoke function. It waits 200 ms after each call. The installed library defaults to 400 kHz and separate 1-second waits for acknowledgement and event. This differs from the custom 10-second test. Status 3 alone cannot tell which reply failed or whether the Grove returned an error.

A successful call with no classes is different from target 3 (NOTHING). Expected IDs are 0 PHI, 1 PSI, 2 OMEGA and 3 NOTHING. If initialization fails, restart after checking connections. The sketch never reconnects automatically.

## Repeated-result test

Use the included UF2 or build with Seeed Arduino SSCMA 1.0.3. This version formats the last two INVOKE arguments as !filter and filter. Calling AI.invoke(1, true, false) sends AT+INVOKE=1,0,1. The [Seeed protocol](https://github.com/Seeed-Studio/SSCMA-Micro/blob/main/docs/protocol/at-protocol-en_US.md) defines this as one scan, repeated results allowed, results only. Check the argument mapping again if changing library versions.

With power off, remove any UART leads and restore GP8 to Grove SDA and GP9 to Grove SCL. Keep common ground and the existing supply. Look for I2C results only 1,0,1 in Serial Monitor. Hold the same sign still for 20 calls. Check for repeated status 0 and TARGET lines. Then remove it and check for repeated target 3. Record both the success counter and any empty results.

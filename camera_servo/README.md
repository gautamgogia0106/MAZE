# Camera and servo only

**Automatic on power-up.** Disconnect the servo linkage for the first 180-degree travel test. Empty the gate, keep fingers clear and remove signs before switching on. This replaces navigation on the Pico. GP0 through GP3 stay low. No floor sensor, gyro, sonar or RGB strip is needed.

1. Use the existing Grove wiring on GP8 (SDA) and GP9 (SCL) and the gate servo on GP14. See [power and wiring](../docs/victim-vision.md#connections).
2. Flash [camera_servo.uf2](../firmware/camera_servo.uf2?raw=true) to the Pico. Install the four-class image classifier on the Grove with PHI = 0, PSI = 1, OMEGA = 2 and NOTHING = 3. The YOLO26 detector supplies boxes and cannot drive this sketch.
3. Open Serial Monitor at 115200 baud. Send `?` for status. Show one sign at a time. Core 1 scans continuously. Core 0 acts on one fresh classification at 73% or higher.
4. PHI (0) opens twice, PSI (1) opens once and OMEGA (2) stays closed. Each opening goes from 0 to 180 degrees and back to 0, waiting 800 ms at each position (2.4 seconds per kit). The program counts up to eight commanded releases per boot. It cannot sense a jam or an empty gate.
5. Remove the sign until READY FOR NEXT SIGN appears after three consecutive NOTHING readings at 55% or higher. Keep the sign out of view while refilling with power off. Restart after refilling.
6. Send `s` to pause and close or `a` to resume. Commands can wait for a scan or gate cycle to finish. For manual control use the [bench test](../docs/vision-test.md).

This program does not check wall distance. Flash [Final Maze](../firmware/04-final_maze.uf2?raw=true) again to drive.

## Camera troubleshooting

The Pico uses 400 kHz I2C and waits 100 ms after each scan. The command reply and classification share a 10-second deadline. After five consecutive failures the Pico restarts its I2C connection and checks the Grove ID and name again. This does not power-cycle the Grove. If reconnection fails, the Pico retries every two seconds.

Keep the gate empty. Show PSI and hold it still. Expect one cycle and WAITING FOR SIGN REMOVAL. Remove PSI and watch REARM go from 1/3 to 3/3. A different class, an empty result, a failed scan or a NOTHING score below 55% resets the count. Show PSI again after READY FOR NEXT SIGN to check that it cycles again.

If the gate cycles again while the same sign stays visible, pause with s and check for three false NOTHING readings. Raw replies are disabled. Errors still show the status number. Build with ArduinoJson 7 and Seeed Arduino SSCMA.

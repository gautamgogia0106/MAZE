# Camera and servo only

**Automatic on power-up.** Empty the gate, keep fingers clear and remove signs before switching on. This replaces navigation on the Pico. GP0 through GP3 stay low. No floor sensor, gyro, sonar or RGB strip is needed.

1. Use the existing Grove wiring on GP8 (SDA) and GP9 (SCL) and the gate servo on GP14. See [power and wiring](../docs/victim-vision.md#connections).
2. Flash [camera_servo.uf2](../firmware/camera_servo.uf2?raw=true) to the Pico. The Grove needs the three-class detection model already installed.
3. Open Serial Monitor at 115200 baud. Send `?` for status. Show one sign at a time. The two best readings in a row must agree and each must reach 73%.
4. PHI (0) opens twice, PSI (1) opens once and OMEGA (2) stays closed. Each opening goes from 0 to 70 degrees and back to 0. The program counts up to eight commanded releases per boot. It cannot sense a jam or an empty gate.
5. Remove the sign until READY FOR NEXT SIGN appears after three clear frames. Keep the sign out of view while refilling with power off. Restart after refilling.
6. Send `s` to pause and close or `a` to resume. Commands can wait for a scan or gate cycle to finish. For manual control use the [bench test](../docs/vision-test.md).

This program does not check wall distance. Flash [Final Maze](../firmware/04-final_maze.uf2?raw=true) again to drive.

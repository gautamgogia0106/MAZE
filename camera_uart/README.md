# Grove Vision AI V2 UART comparison

Power off before rewiring. Move the two UART signal leads from GP8 and GP9 to GP4 and GP5 as shown below. Keep the existing regulated power and common ground. Leave the Grove USB-C unplugged. Use 3.3 V logic only. Leave motors and servo disconnected.

| Pico | Grove Vision AI V2 XIAO header |
| --- | --- |
| GP4, physical 6, UART1 TX | Module RX, XIAO D6 position |
| GP5, physical 7, UART1 RX | Module TX, XIAO D7 position |
| GND | GND |

The D6 and D7 positions use the XIAO host perspective. The four-pin Grove socket is I2C. See [Seeed UART guide](https://wiki.seeedstudio.com/grove_vision_ai_v2_at/) and [header mapping](https://github.com/Mark-MDO47/expts_grove_vision_ai_v2/blob/master/_README_Hardware.md).

Flash [camera_uart.uf2](../firmware/camera_uart.uf2?raw=true) to the Pico. Open the Pico USB Serial Monitor at 115200. Serial2 communicates with the Grove at 921600. Leave the model unchanged. Look for the camera name and ID, then compare 20 calls with the I2C test. Status 0 means the call succeeded. Check TARGET and SCORE separately. If initialization fails, check the header and restart the Pico after the Grove boots.

The same Seeed invoke function and timeout limits apply. UART tests the communication path. A timeout alone does not identify the cause. Before restoring any I2C sketch, power off and restore GP8 to SDA and GP9 to SCL.

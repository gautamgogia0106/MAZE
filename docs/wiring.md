# Pico maze robot wiring diagram

This diagram matches the Raspberry Pi Pico (RP2040) pin assignments in [final_maze.ino](../final_maze/final_maze.ino). Pico header pins are physical positions on the 40-pin board. The USB connector is at the top when viewing the component side.

## Signal connections

```mermaid
flowchart LR
    PICO["Raspberry Pi Pico"]
    DRIVER["Dual H-bridge<br/>Two PWM-capable inputs per motor"]
    LM["Left DC motor"]
    RM["Right DC motor"]
    FRONT["Front ultrasonic sensor"]
    LEFT["Left ultrasonic sensor"]
    FSHIFT["Front echo level conversion"]
    LSHIFT["Left echo level conversion"]
    IMU["MPU6050<br/>Rigidly mounted"]
    COLOR["TCS34725<br/>Faces floor"]
    VISION["Grove Vision AI V2<br/>I2C address 0x62"]
    CAM["OV5647 camera<br/>Faces left wall"]
    SERVO["MG90 servo<br/>Kit dispenser"]
    BUFFER["74AHCT125 channel 1"]
    R330["330 ohm near DIN"]
    STRIP["5 V WS2812B strip<br/>Data input end"]

    PICO -->|"GP0 p1 and GP1 p2 → L1 and L2"| DRIVER
    PICO -->|"GP2 p4 and GP3 p5 → R1 and R2"| DRIVER
    DRIVER -->|"Left output pair"| LM
    DRIVER -->|"Right output pair"| RM
    PICO -->|"GP16 p21 → TRIG"| FRONT
    FRONT -->|"ECHO"| FSHIFT -->|"GP17 p22"| PICO
    PICO -->|"GP20 p26 → TRIG"| LEFT
    LEFT -->|"ECHO"| LSHIFT -->|"GP21 p27"| PICO
    PICO ---|"Wire: SDA GP8 p11, SCL GP9 p12"| IMU
    PICO ---|"Same Wire bus"| COLOR
    PICO ---|"Wire1: SDA GP6 p9, SCL GP7 p10"| VISION
    CAM ---|"CSI ribbon"| VISION
    PICO -->|"GP14 p19 → signal"| SERVO
    PICO -->|"GP15 p20 → 1A"| BUFFER
    BUFFER -->|"1Y"| R330 -->|"DIN"| STRIP
```

| Device | Device pin | Pico GPIO | Pico physical pin |
| --- | --- | --- | ---: |
| Motor driver | Left input 1 | GP0 | 1 |
| Motor driver | Left input 2 | GP1 | 2 |
| Motor driver | Right input 1 | GP2 | 4 |
| Motor driver | Right input 2 | GP3 | 5 |
| Grove Vision AI V2 | SDA | GP6 | 9 |
| Grove Vision AI V2 | SCL | GP7 | 10 |
| MPU6050 and TCS34725 | SDA on both boards | GP8 | 11 |
| MPU6050 and TCS34725 | SCL on both boards | GP9 | 12 |
| MG90 | Signal | GP14 | 19 |
| 74AHCT125 for WS2812B | 1A input | GP15 | 20 |
| Front ultrasonic | TRIG | GP16 | 21 |
| Front ultrasonic | ECHO after any required level conversion | GP17 | 22 |
| Left ultrasonic | TRIG | GP20 | 26 |
| Left ultrasonic | ECHO after any required level conversion | GP21 | 27 |

[Official Pico pinout](https://pip-assets.raspberrypi.com/categories/610-raspberry-pi-pico/documents/RP-008309-DS-1-Pico-R3-A4-Pinout.pdf)

## Power and common ground

```mermaid
flowchart TD
    USB["Pico USB supply"] --> Pico["Raspberry Pi Pico"]
    GVUSB["Grove USB-C 5 V supply"] --> Grove["Grove Vision AI V2"] --> Cam["OV5647 via CSI"]
    Five["Regulated 5 V accessory supply"] --> Strip["WS2812B +5 V"]
    Five --> Buffer["74AHCT125 VCC pin 14"]
    Accessory["Sensor supply per module rating"] --> Ultra["Front and left ultrasonic VCC"]
    ServoRail["Regulated MG90 supply<br/>Voltage per servo label"] --> Servo["MG90 power"]
    MotorRail["Motor supply<br/>Voltage per driver and motors"] --> Driver["H-bridge motor supply input"]
    LogicRail["Driver logic supply<br/>Use voltage per driver datasheet"] --> Driver
    Pico -->|"3V3 OUT pin 36 if both breakouts support it"| Sensors["MPU6050 and TCS34725 power"]
    Pico ---|"GND, e.g. pin 38"| Ground["Common ground"]
    Grove ---|"Grove GND"| Ground
    Five ---|"0 V"| Ground
    Strip ---|"GND"| Ground
    Buffer ---|"GND pin 7"| Ground
    Accessory ---|"0 V"| Ground
    Ultra ---|"Both GND pins"| Ground
    ServoRail ---|"0 V"| Ground
    Servo ---|"MG90 ground"| Ground
    MotorRail ---|"0 V"| Ground
    LogicRail ---|"0 V"| Ground
    Driver ---|"Driver ground"| Ground
    Sensors ---|"Both GND pins"| Ground
```

- **Pico and Grove.** The diagram shows USB power for each device. A regulated USB power source can be used on the robot. When powering the Grove by USB-C, connect SDA, SCL, and GND on the Grove connector and leave its VCC wire open. Confirm both I²C buses idle at 3.3 V on the Pico side. If an adapter uses 5 V pull-ups, use a bidirectional I²C level shifter or a 3.3 V-compatible arrangement. With power off, fit the OV5647 ribbon to the Grove board's CSI socket in the orientation shown by Seeed. [Grove setup](https://wiki.seeedstudio.com/grove_vision_ai_v2/) · [Camera and ribbon orientation](https://wiki.seeedstudio.com/Grove-vision-ai-v2-camera-supported/)
- **Power distribution.** Supply the strip, motors and servo from appropriate regulators or drivers with enough current for startup and stall loads. Run motor and servo return wires back to the power distribution ground to limit voltage drops in the Pico and sensor ground wiring. Keep high-current loads off the Pico 3V3 output. Connect grounds together and keep the positive rails isolated unless they are intentionally the same supply. If using battery power through Pico VSYS instead of USB, follow Raspberry Pi's power and input isolation guidance before plugging in USB. [Pico datasheet](https://pip-assets.raspberrypi.com/categories/610-raspberry-pi-pico/documents/RP-008307-DS-2-pico-datasheet.pdf)
- **MPU6050 and TCS34725.** GP8 and GP9 are shared. Use Pico 3V3 OUT only if your particular breakouts accept 3.3 V at the chosen power terminals and their total current is within the Pico's available budget. Match the breakout's VIN or 3V3 pin to its datasheet. Confirm pull-ups on the Pico side go to 3.3 V.
- **MG90 servo.** Connect its signal to GP14, power to its own regulated servo supply, and ground to the common ground. Check the connector pinout, voltage rating, and 3.3 V signal compatibility for your exact unit. Typical lead colors are orange or yellow for signal, red for power, and brown or black for ground. Verify against the label before powering. [TowerPro MG90S reference](https://towerpro.com.tw/product/mg90s-3/)
- **Motor driver.** Use the driver terminal labels to identify the two direction/PWM inputs for each channel and the two motor outputs per side. Set any enable or standby pins to their required run state according to the driver datasheet. The firmware expects two PWM-capable inputs per motor. A driver that instead requires separate PWM and direction inputs needs a different mapping and corresponding firmware. Confirm the four Pico control inputs accept 3.3 V logic.
- **Ultrasonic supply and TRIG.** Follow the module rating. Standard 5 V HC-SR04-type sensors use a 5 V supply and may return 5 V on ECHO. Check that your module accepts 3.3 V TRIG, or add level shifting on TRIG as well. [Ultrasonic pinout reference](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors/pinouts)

## Level conversion details

### Ultrasonic ECHO

Build one divider per 5 V ECHO output. Two 10 kΩ resistors give about 2.5 V at the Pico input from a 5 V ECHO. Use a direct connection only for an ECHO signal confirmed to be 3.3 V compatible.

```text
Module ECHO ── 10 kΩ ──┬── Pico input: GP17 for front or GP21 for left
                       └── 10 kΩ ── common GND
```

[HC-SR04 divider example](https://learn.adafruit.com/distance-measurement-ultrasound-hcsr04?view=all)

### WS2812B data

**Direct data option.** If your strip revision accepts 3.3 V data at its actual 5 V supply voltage, bypass the buffer shown above. Connect **GP15 (physical pin 20) → strip DIN**. With a short data wire, the series resistor is optional. If you add one to reduce signal ringing, place a 330 Ω resistor near DIN. Connect the strip to regulated 5 V and common ground as shown. At 5 V, Worldsemi specifies a 3.15 V input-high minimum for WS2812B-V5/W, whereas older WS2812B devices specify 3.5 V. The listing alone may not identify the revision. Test the actual strip with the motors and servo running before relying on direct data wiring. This option applies only to the strip data line. Keep any required protection on 5 V ultrasonic ECHO outputs. [Worldsemi V5/W datasheet](https://www.world-semi.com/web/userfiles/productfile/WS2812B_V5WDatasheet_V6.1_EN.pdf#page=3) · [Earlier WS2812B datasheet](https://cdn.sparkfun.com/assets/e/6/1/f/4/WS2812B-LED-datasheet.pdf#page=4)

**Buffered data option.** For the 14-pin SN74AHCT125, use the following connections. Match any breakout's printed channel labels to the chip pins.

| Buffer pin | Connection |
| --- | --- |
| 1 (1OE) | Common GND, enabling channel 1 |
| 2 (1A) | Pico GP15, physical pin 20 |
| 3 (1Y) | 330 Ω resistor in series to strip DIN, close to DIN |
| 7 (GND) | Common GND |
| 14 (VCC) | Regulated 5 V |
| 4, 10, 13 (unused OE) | 5 V to disable channels 2–4 |
| 5, 9, 12 (unused inputs) | GND |
| 6, 8, 11 (unused outputs) | Leave open |

Connect a 100 nF bypass capacitor from buffer VCC to GND close to the chip. Connect a 500–1000 µF capacitor rated for at least 6.3 V across strip power and ground near the first pixel, respecting polarity. Use the strip end marked DIN and set `STRIP_PIXEL_COUNT` to your installed count. Pixel 0 is the red victim-identification light, and pixels 1 onward show robot status. [Buffer datasheet](https://www.ti.com/lit/ds/symlink/sn74ahct125.pdf) · [WS2812B wiring reference](https://learn.adafruit.com/adafruit-neopixel-uberguide/basic-connections)

## First power-up

1. With power off, check polarity and continuity from each module ground back to the common ground. Check that the positive power rails are isolated as intended.
2. Test the power rails before attaching the Pico signal leads. Verify the ultrasonic ECHO and I²C interface voltages at the Pico side. Confirm proper voltage at both the WS2812B strip and its buffer.
3. With the wheels raised and the kit gate unloaded, verify both motors using the [motor test sketch](../movment/movment.ino). Then use the [victim vision guide](victim-vision.md) to verify the strip, camera and servo before running the robot.

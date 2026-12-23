# Pico maze robot wiring diagram

This diagram matches the Raspberry Pi Pico (RP2040) pin assignments in [final_maze.ino](../final_maze/final_maze.ino). Pico header pins are physical positions on the 40-pin board. The USB connector is at the top when viewing the component side.

![Labeled Pico maze wiring diagram showing PCB 5 V power and GP15 directly to WS2812B DIN](pico-maze-wiring.svg)

[Open the zoomable SVG](pico-maze-wiring.svg) · [Download the 4800 × 3750 PNG](pico-maze-wiring.png)

> Stages 3 and 4 (`tillcolor` and `final_maze`) use **GP6/GP7** (physical pins **9/10**) for the MPU6050, **GP10/GP11** (**14/15**) for the TCS34725, and **GP8/GP9** (**11/12**) for Grove Vision in Stage 4. In each pair, SDA comes first. Stage 2 uses the same GP6/GP7 connection for the MPU6050.

## Signal connections for Stage 4

Keep all three SDA/SCL pairs separate. The sketch switches `Wire1` to GP10/GP11 for each TCS34725 read and restores GP6/GP7 for the MPU6050. Grove Vision stays on `Wire` at GP8/GP9. The default build drives eight strip pixels and enables the GP14 dispenser.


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
    STRIP["5 V WS2812B strip<br/>Data input end"]

    PICO -->|"GP0 p1 and GP1 p2 → L1 and L2"| DRIVER
    PICO -->|"GP2 p4 and GP3 p5 → R1 and R2"| DRIVER
    DRIVER -->|"Left output pair"| LM
    DRIVER -->|"Right output pair"| RM
    PICO -->|"GP16 p21 → TRIG"| FRONT
    FRONT -->|"ECHO"| FSHIFT -->|"GP17 p22"| PICO
    PICO -->|"GP20 p26 → TRIG"| LEFT
    LEFT -->|"ECHO"| LSHIFT -->|"GP21 p27"| PICO
    PICO ---|"Wire1: SDA GP6 p9, SCL GP7 p10"| IMU
    PICO ---|"Wire1: SDA GP10 p14, SCL GP11 p15"| COLOR
    PICO ---|"Wire: SDA GP8 p11, SCL GP9 p12"| VISION
    CAM ---|"CSI ribbon"| VISION
    PICO -->|"GP14 p19 → signal"| SERVO
    PICO -->|"GP15 p20 directly to DIN"| STRIP
```

| Device | Device pin | Pico GPIO | Pico physical pin |
| --- | --- | --- | ---: |
| Motor driver | Left input 1 | GP0 | 1 |
| Motor driver | Left input 2 | GP1 | 2 |
| Motor driver | Right input 1 | GP2 | 4 |
| Motor driver | Right input 2 | GP3 | 5 |
| Grove Vision AI V2 | SDA | GP8 | 11 |
| Grove Vision AI V2 | SCL | GP9 | 12 |
| MPU6050 | SDA | GP6 | 9 |
| TCS34725 | SDA | GP10 | 14 |
| MPU6050 | SCL | GP7 | 10 |
| TCS34725 | SCL | GP11 | 15 |
| MG90 | Signal | GP14 | 19 |
| WS2812B strip | DIN, direct connection | GP15 | 20 |
| Front ultrasonic | TRIG | GP16 | 21 |
| Front ultrasonic | ECHO after any required level conversion | GP17 | 22 |
| Left ultrasonic | TRIG | GP20 | 26 |
| Left ultrasonic | ECHO after any required level conversion | GP21 | 27 |

[Official Pico pinout](https://pip-assets.raspberrypi.com/categories/610-raspberry-pi-pico/documents/RP-008309-DS-1-Pico-R3-A4-Pinout.pdf)

## Power and common ground

Use a Pico GND pin such as physical pin 38 for the common signal ground. Return motor and servo supply currents directly to PCB ground.

The robot PCB's regulated 5 V rail is the shared source for the build. Feed 5 V only into terminals rated for it. Use a regulated 3.3 V branch derived from the same PCB rail for any 3.3 V-only breakout. Pico GPIO and the Pico side of all I²C connections use 3.3 V logic.

```mermaid
flowchart TD
    PCB["Robot PCB regulated 5 V rail"]
    PCB -->|"Regulated 5 V"| Joint["Shared connection at Pico VSYS, pin 39"]
    Joint --> Pico["Raspberry Pi Pico"]
    Joint -->|"5 V wire"| Grove["Grove Vision AI V2"]
    Grove -->|"CSI ribbon"| Cam["OV5647"]
    PCB -->|"5 V pad"| Strip["WS2812B"]
    PCB -->|"5 V VCC if rated"| Ultra["Front and left ultrasonic sensors"]
    PCB -->|"5 V VIN if rated"| Sensors["MPU6050 and TCS34725"]
    PCB --> Reg["3.3 V regulation when needed"]
    Reg -->|"For 3.3 V-only supply pins"| Sensors
    PCB -->|"5 V if servo is rated for it"| Servo["MG90"]
    PCB -->|"5 V on each compatible supply input"| Driver["H-bridge"]
    Driver --> Motors["Left and right DC motors"]
    PCB ---|"PCB GND"| Ground["Common ground to Pico, Grove, strip, servo, driver and sensors"]
```

- **Pico and Grove.** The robot PCB feeds regulated 5 V to Pico VSYS (physical pin 39). Keep VBUS (pin 40) separate. Disconnect the battery supply before using Pico USB unless the power inputs are properly isolated as shown in the Pico datasheet. The Grove Vision 5 V wire shares the connection at VSYS pin 39. Both devices use the PCB supply. VSYS itself does not regulate the voltage to 5 V. Grove GND returns to common ground. Leave Grove USB-C unplugged while wired this way. Fit the OV5647 ribbon with power off. [Pico datasheet](https://pip-assets.raspberrypi.com/categories/610-raspberry-pi-pico/documents/RP-008307-DS-2-pico-datasheet.pdf) · [Grove setup](https://wiki.seeedstudio.com/grove_vision_ai_v2/) · [Camera and ribbon orientation](https://wiki.seeedstudio.com/Grove-vision-ai-v2-camera-supported/)
- **Power distribution.** Size the PCB regulator for the combined loads, including motor and servo startup and stall current. Return motor and servo ground wires to the PCB power ground so their current does not flow through the Pico or sensor ground wiring.
- **I²C wiring.** Keep the three SDA/SCL pairs separate. The firmware switches `Wire1` between GP6/GP7 for the MPU6050 (`0x68` or `0x69`) and GP10/GP11 for the TCS34725 (`0x29`). Grove Vision (`0x62`) uses `Wire` on GP8/GP9. Each pair needs pull-ups to 3.3 V on the Pico side and a shared ground. Power each breakout through an input rated for the supplied voltage.
- **MG90 servo.** Connect signal to GP14, ground to PCB ground, and power to PCB 5 V if that voltage is in your servo's operating range. Check the connector pinout and 3.3 V control-signal compatibility for your exact unit. [TowerPro MG90S reference](https://towerpro.com.tw/product/mg90s-3/)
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

### WS2812B wiring from the robot PCB

| Strip pad | Connection |
| --- | --- |
| 5V | Regulated 5 V output on the robot PCB |
| GND | PCB ground, shared with Pico GND |
| DIN | Pico GP15 (physical pin 20), directly |

Use a short wire to the input end marked DIN. This build uses a direct data connection without a series resistor or level shifter. It relies on the installed strip accepting 3.3 V data while powered at 5 V. Verify that the strip stays stable when the motors start and the MG90 moves. Set `STRIP_PIXEL_COUNT` to the number of connected pixels. Pixel 0 is the dedicated red victim indicator. Pixels 1 onward show robot status. [Worldsemi V5/W input specifications](https://www.world-semi.com/web/userfiles/productfile/WS2812B_V5WDatasheet_V6.1_EN.pdf#page=3)

## First power-up

Aim the front ultrasonic sensor straight ahead and the left sensor square to the wall. Keep both sensor faces clear of the chassis and wiring. Measure the 8 cm front cutoff from the face of the front sensor during the [navigation test](testing.md#2-maze-navigation-only).

1. With power off, check polarity and continuity from each module ground back to the common ground. Check that each load is connected to its intended PCB power branch.
2. Test the power rails before attaching the Pico signal leads. Verify the ultrasonic ECHO and I²C interface voltages at the Pico side. Confirm 5 V at the WS2812B strip from the PCB.
3. With the wheels raised and the kit gate unloaded, verify both motors using the [motor test sketch](../movment/movment.ino). Then use the [victim vision guide](victim-vision.md) to verify the strip, camera and servo before running the robot.

# BB-8 Robot & Wireless Remote

A BB-8-inspired robot and handheld wireless remote built from custom embedded hardware. A single universal PCB was designed for both devices, with separate STM32 firmware and direct Bluetooth Low Energy (BLE) communication.

![BB-8 robot and remote controller](BB8-Robot-and-Remote-Source/images/robot-and-remote.jpg)

*Assembled robot and remote PCBs during powered testing.*

**Developed by:** Hayden Collier and Chinmay Korapati  
**University of Illinois Urbana-Champaign** | ECE 395: Advanced Digital Projects Laboratory | Fall 2026

[Read the full project report (PDF)](BB8-Robot-and-Remote-Source/documentation/Final-Report.pdf)

## System architecture

![End-to-end system diagram](BB8-Robot-and-Remote-Source/images/system-diagram.png)

The remote samples a two-axis analog joystick and transmits its X/Y readings over BLE. The robot decodes the commands, calculates independent motor speeds and directions using hybrid arcade steering, and drives two geared DC motors through an H-bridge. Normal operation does not require a computer or smartphone.

| | Wireless remote | Robot |
| --- | --- | --- |
| MCU | STM32WB1MMCH6TR | STM32WB1MMCH6TR |
| BLE role | Central / GATT client | Peripheral / GATT server (`BB8_ROB`) |
| Primary interface | 12-bit ADC, two joystick axes | TIM2 PWM and direction GPIO |
| Firmware | [BB8_REMOTE](BB8-Robot-and-Remote-Source/firmware/BB8_REMOTE) | [BB8_Robot](BB8-Robot-and-Remote-Source/firmware/BB8_Robot) |

## Hardware design

One of the main design requirements was to create **one universal two-layer PCB that could be used for both the robot and the remote controller**, rather than designing and manufacturing two separate boards. We incorporated the circuitry needed for both applications into a single schematic and PCB layout, then selectively populated the components depending on the board's role.

- **Both boards:** STM32WB wireless microcontroller, USB-C battery charging, 3.3 V buck-boost regulation and SWD programming interface.
- **Remote controller:** Two-axis analog joystick connected to the STM32 ADC inputs; the motor-driver circuitry is not needed.
- **Robot:** STSPIN240 dual H-bridge motor driver and connections for two DC gearmotors, controlled through PWM and GPIO signals.

This approach reduced manufacturing complexity, simplified component selection and allowed both devices to use the same PCB layout. The final PCB design worked perfectly for both the robot and the remote after assembly and bring-up. Both boards communicated wirelessly, the remote transmitted joystick inputs, and the robot independently controlled both motors.

| Component | Function |
| --- | --- |
| STM32WB1MMCH6TR | Arm Cortex-M4 application core, Cortex-M0+ wireless core, integrated BLE radio and antenna |
| STSPIN240 | Dual H-bridge brushed DC motor driver |
| STBB1-APUR | 3.3 V buck-boost logic supply |
| STBC08PMR | Single-cell lithium battery CC/CV charger |
| USB4105-GF-A | USB-C charging input |
| Pololu 100:1 Micro Metal Gearmotor HP 6V (×2) | Differential drivetrain |
| COM-09032 | Two-axis analog joystick |

| Top copper and component layout | Bottom copper and ground plane |
| --- | --- |
| ![PCB top](BB8-Robot-and-Remote-Source/hardware/pcb-top.png) | ![PCB bottom](BB8-Robot-and-Remote-Source/hardware/pcb-bottom.png) |

The PCB includes a bottom-layer ground plane with an RF antenna keepout. Assembly used stencil-applied solder paste, reflow soldering, hand soldering and hot-air rework.

**Circuit diagrams:** [STM32](BB8-Robot-and-Remote-Source/hardware/stm32-schematic.png) · [Battery charger](BB8-Robot-and-Remote-Source/hardware/charger-schematic.png) · [Voltage regulator](BB8-Robot-and-Remote-Source/hardware/regulator-schematic.png) · [Motor driver](BB8-Robot-and-Remote-Source/hardware/motor-driver-schematic.png) · [Joystick](BB8-Robot-and-Remote-Source/hardware/joystick-schematic.png) · [Power architecture](BB8-Robot-and-Remote-Source/images/power-diagram.png)

## Embedded firmware

### Remote controller

- ADC1 samples joystick X and Y on PA4 and PA5 with 12-bit resolution (0–4095).
- Joystick data is transmitted nominally every 50 ms (20 updates/s).
- The remote scans for the robot, discovers its GATT characteristic and uses Write Without Response to stream commands.
- Each message contains two unsigned 16-bit readings in little-endian order, for a four-byte payload (80 bytes/s nominal payload throughput).

| Byte 0 | Byte 1 | Byte 2 | Byte 3 |
| --- | --- | --- | --- |
| X low | X high | Y low | Y high |

Key files: [main.c](BB8-Robot-and-Remote-Source/firmware/BB8_REMOTE/Core/Src/main.c) · [BLE client](BB8-Robot-and-Remote-Source/firmware/BB8_REMOTE/STM32_WPAN/App/p2p_client_app.c) · [CubeMX configuration](BB8-Robot-and-Remote-Source/firmware/BB8_REMOTE/BB8_REMOTE.ioc) · [Firmware flowchart](BB8-Robot-and-Remote-Source/images/remote-firmware-flow.png)

### Robot controller

The robot accepts four-byte joystick packets, reconstructs the two axes, applies input filtering and mixes the commands into differential motor outputs:

```text
Motor A = Y + X
Motor B = Y - X
```

Both commands are normalized together when either exceeds the permitted range, preserving the steering ratio.

| Control feature | Implementation |
| --- | --- |
| Joystick dead zone | 7% on each axis |
| Axis suppression | Smaller axis suppressed below approximately 20% of dominant axis |
| PWM frequency | 20 kHz, TIM2 at 32 MHz, ARR = 1599 |
| Maximum PWM duty cycle | 80% |
| Acceleration limiting | 150 command counts per 10 ms update |
| Communication timeout | Motor outputs cleared and driver disabled after 250 ms without a valid packet |
| Direction reversal protection | At least 30 ms of zero PWM before changing direction |

Key files: [main.c](BB8-Robot-and-Remote-Source/firmware/BB8_Robot/Core/Src/main.c) · [BLE server](BB8-Robot-and-Remote-Source/firmware/BB8_Robot/STM32_WPAN/App/p2p_server_app.c) · [CubeMX configuration](BB8-Robot-and-Remote-Source/firmware/BB8_Robot/BB8_Robot.ioc) · [Firmware flowchart](BB8-Robot-and-Remote-Source/images/robot-firmware-flow.png)

### Pin assignments

| STM32 pin | Remote | Robot |
| --- | --- | --- |
| PA0 | — | TIM2_CH1 / Motor A PWM |
| PA1 | — | TIM2_CH2 / Motor B PWM |
| PA2 | — | Motor A direction |
| PA3 | — | Motor B direction |
| PA4 | ADC1_IN9 / Joystick X | — |
| PA5 | ADC1_IN10 / Joystick Y | — |
| PA7 | — | Motor driver standby/reset |
| PA13 / PA14 | SWDIO / SWCLK | SWDIO / SWCLK |
| NRST | Hardware reset | Hardware reset |

## Mechanical design and validation

![Robot chassis inside the spherical enclosure](BB8-Robot-and-Remote-Source/images/internal-chassis.jpg)

The 3D-printed chassis evolved from a rectangular design to a circular geometry to fit the spherical enclosure. Two rubber drive wheels and caster supports were used to support the drivetrain.

### Testing results

The electrical system operated successfully on both custom PCBs. We demonstrated wireless joystick control, independent motor operation and battery-powered driving of the chassis outside the spherical housing without a computer or external power supply.

When we tested the chassis inside the spherical housing, it rolled over onto itself instead of maintaining a stable upright orientation as the ball rotated. Although the electronics and wireless control worked as intended, the internal chassis needed better weight distribution for stable spherical movement.

### Future improvements

The primary mechanical improvement would be to redesign the chassis with more weight concentrated toward the bottom. Mounting the battery and heavier components lower, and adding low-mounted ballast if necessary, would lower the center of gravity and help the internal drivetrain remain upright while the outer sphere rotates. The revised design would need to be tested inside the sphere to verify stability and traction during acceleration, turning and direction changes.

Other possible extensions include IMU-based gesture control and a magnetically coupled moving BB-8 head. These features were not implemented in the final prototype.

## Credits and licensing

Developed by Hayden Collier and Chinmay Korapati. Included STM32-generated source retains its original copyright and license notices. Consult the corresponding STM32CubeWB package for third-party license terms. No new project-wide license has been assigned.

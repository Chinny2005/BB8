# BB-8 Robot & Wireless Remote

A custom embedded systems project featuring a BB-8-inspired spherical robot and handheld wireless joystick controller. Both devices use the same custom PCB design, populated for their respective roles, with independent STM32 firmware and direct Bluetooth Low Energy (BLE) communication.

![BB-8 robot and remote controller](images/robot-and-remote.jpg)

*Assembled robot and remote PCBs during powered testing.*

**Developed by:** Hayden Collier and Chinmay Korapati  
**University of Illinois Urbana-Champaign** | ECE 395: Advanced Digital Projects Laboratory | Fall 2026

[Read the full project report (PDF)](documentation/Final-Report.pdf)

## System architecture

![End-to-end system diagram](images/system-diagram.png)

The remote samples a two-axis analog joystick and transmits its X/Y readings over BLE. The robot decodes the commands, calculates independent motor speeds and directions using hybrid arcade steering, and drives two geared DC motors through an H-bridge. Normal operation does not require a computer or smartphone.

| | Wireless remote | Robot |
| --- | --- | --- |
| MCU | STM32WB1MMCH6TR | STM32WB1MMCH6TR |
| BLE role | Central / GATT client | Peripheral / GATT server (`BB8_ROB`) |
| Primary interface | 12-bit ADC, two joystick axes | TIM2 PWM and direction GPIO |
| Firmware | [BB8_REMOTE](firmware/BB8_REMOTE) | [BB8_Robot](firmware/BB8_Robot) |

## Hardware design

A universal two-layer PCB reduces manufacturing and assembly complexity by sharing the microcontroller, charging circuitry, and power regulation between the two devices. The robot population includes the motor-driver circuit, while the remote population includes the analog joystick.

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
| ![PCB top](hardware/pcb-top.png) | ![PCB bottom](hardware/pcb-bottom.png) |

The PCB includes a bottom-layer ground plane with an RF antenna keepout. Assembly used stencil-applied solder paste, reflow soldering, hand soldering and hot-air rework.

**Circuit diagrams:** [STM32](hardware/stm32-schematic.png) · [Battery charger](hardware/charger-schematic.png) · [Voltage regulator](hardware/regulator-schematic.png) · [Motor driver](hardware/motor-driver-schematic.png) · [Joystick](hardware/joystick-schematic.png) · [Power architecture](images/power-diagram.png)

## Embedded firmware

### Remote controller

- ADC1 samples joystick X and Y on PA4 and PA5 with 12-bit resolution (0–4095).
- Joystick data is transmitted nominally every 50 ms (20 updates/s).
- The remote scans for the robot, discovers its GATT characteristic and uses Write Without Response to stream commands.
- Each message contains two unsigned 16-bit readings in little-endian order, for a four-byte payload (80 bytes/s nominal payload throughput).

| Byte 0 | Byte 1 | Byte 2 | Byte 3 |
| --- | --- | --- | --- |
| X low | X high | Y low | Y high |

Key files: [main.c](firmware/BB8_REMOTE/Core/Src/main.c) · [BLE client](firmware/BB8_REMOTE/STM32_WPAN/App/p2p_client_app.c) · [CubeMX configuration](firmware/BB8_REMOTE/BB8_REMOTE.ioc) · [Firmware flowchart](images/remote-firmware-flow.png)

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

Key files: [main.c](firmware/BB8_Robot/Core/Src/main.c) · [BLE server](firmware/BB8_Robot/STM32_WPAN/App/p2p_server_app.c) · [CubeMX configuration](firmware/BB8_Robot/BB8_Robot.ioc) · [Firmware flowchart](images/robot-firmware-flow.png)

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

![Robot chassis inside the spherical enclosure](images/internal-chassis.jpg)

The 3D-printed chassis evolved from a rectangular design to a circular geometry to fit the spherical enclosure. Two rubber drive wheels and caster supports provide the drivetrain and stability.

The team successfully demonstrated wireless communication between the custom boards, independent motor control, and battery-powered driving of the caster-supported chassis without a laptop or bench supply. The spherical housing was fabricated; the report does not establish successful rolling performance inside the closed sphere. IMU-based gesture control and a magnetically coupled moving head remain future extensions.

## Build and development

Tools: STM32CubeIDE, STM32CubeMX, embedded C, KiCad, ST-LINK/SWD, oscilloscope, multimeter and nRF Connect.

The firmware folders contain the original CubeMX `.ioc` configurations and application C source/header files only. Generated HAL/CMSIS drivers, middleware libraries, utilities, startup/linker files, IDE metadata and build outputs are not included.

1. Clone or download the repository.
2. Open each `.ioc` file in STM32CubeMX or STM32CubeIDE with the compatible STM32CubeWB firmware package and generate a complete project in a separate directory.
3. Copy the archived application files from `Core/Inc`, `Core/Src`, `STM32_WPAN/App` and `STM32_WPAN/Target` into the corresponding generated directories. Preserve the archived originals; code regeneration may overwrite custom BLE changes.
4. Ensure the target has the compatible STM32WB wireless stack installed, then build and flash the corresponding board with ST-LINK/SWD.
5. Verify motor behavior with the drivetrain safely supported before operating it.

This is a source-only archive, not a directly importable or independently verified build.

## Repository structure

```text
firmware/
  BB8_REMOTE/       Remote .ioc and application source
  BB8_Robot/        Robot .ioc and application source
hardware/          Schematic and PCB layout images
images/            Project photographs and system diagrams
documentation/     Full final project report
README.md
.gitignore
```

Editable KiCad source and mechanical CAD/STL files are not included in this version. Hardware images and photographs are extracted from the final report.

## Credits and licensing

Developed by Hayden Collier and Chinmay Korapati. Included STM32-generated source retains its original copyright and license notices. Consult the corresponding STM32CubeWB package for third-party license terms. No new project-wide license has been assigned.

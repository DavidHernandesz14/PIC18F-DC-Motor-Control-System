
# PIC18F Interrupt-Driven DC Motor Control System

![Microcontroller](https://img.shields.io/badge/MCU-PIC18F4321-blue)
![Language](https://img.shields.io/badge/Language-Embedded_C-orange)
![IDE](https://img.shields.io/badge/IDE-MPLAB_X-red)
![Compiler](https://img.shields.io/badge/Compiler-XC8-green)
![PWM](https://img.shields.io/badge/PWM-1_kHz-purple)
![ADC](https://img.shields.io/badge/ADC-10_Bit-yellow)
![Interrupts](https://img.shields.io/badge/Interrupts-Dual_Priority-blueviolet)
![Control](https://img.shields.io/badge/Control-DC_Motor-darkgreen)

## Overview

An interrupt-driven embedded DC motor control system implemented
using the PIC18F4321 microcontroller and Embedded C.

The system integrates analog-to-digital conversion, PWM generation,
periodic timer interrupts, prioritized interrupt handling, and LCD
interfacing to provide adjustable motor speed and timing control.

Two potentiometers determine the maximum motor duty cycle and the
interval between speed adjustments. The controller automatically
ramps the PWM duty cycle upward and downward.

A dedicated high-priority external interrupt provides a latched
emergency shutdown mechanism that overrides normal motor operation.

Developed as the ECE 3301 final examination project at
California State Polytechnic University, Pomona.

---

## Key Features

- Adjustable motor speed command using a 10-bit ADC.
- Configurable speed adjustment interval from 0 to 10,230 ms.
- Hardware PWM generation using CCP2 and Timer2.
- Automatic acceleration and deceleration profiles.
- Periodic Timer0 interrupts at nominal 10 ms intervals.
- Dual-priority interrupt architecture.
- High-priority emergency motor shutdown.
- LCD display of speed command, delay, and emergency status.
- Green PWM status LED and red emergency stop LED.
- Integer-based arithmetic without floating-point calculations.

---

## Hardware and Development Platform

| Component | Specification |
|---|---|
| Microcontroller | Microchip PIC18F4321 |
| Programming language | Embedded C |
| Development environment | MPLAB X IDE |
| Compiler | Microchip XC8 |
| Oscillator | 1 MHz internal |
| Analog inputs | AN0 and AN1 |
| ADC resolution | 10 bits |
| PWM peripheral | CCP2 |
| PWM output | RC1 |
| PWM frequency | 1 kHz nominal |
| Timing peripheral | Timer0 |
| PWM time base | Timer2 |
| Timer0 interval | 10 ms nominal |
| Speed command | 0-1023 |
| PWM command range | 0-1000 |
| Adjustable delay | 0-10,230 ms |
| Interrupt priorities | High and low |
| Emergency stop input | INT0 / RB0 |
| Emergency indicator | RB1 |
| Display | 16x2 character LCD |
| LCD interface | 8-bit parallel |

---

## System Architecture

```mermaid
flowchart TD
    P1["Delay Potentiometer — AN0"]
    P2["Speed Potentiometer — AN1"]

    P1 --> ADC["10-bit ADC"]
    P2 --> ADC

    ADC --> LOW["Low-Priority ISR"]
    T0["Timer0 — 10 ms"] --> LOW

    LOW --> CTRL["PWM Ramp and Timing Control"]
    CTRL --> PWM["CCP2 PWM"]
    T2["Timer2 — PWM Time Base"] --> PWM

    PWM --> MOTOR["DC Motor Interface"]
    PWM --> GREEN["Green PWM LED"]

    STOP["Emergency Stop Button — INT0"]
    STOP --> HIGH["High-Priority ISR"]
    HIGH -->|"Shutdown Override"| PWM
    HIGH --> RED["Red Emergency LED"]

    LOW --> LCD["16x2 LCD"]
    HIGH --> LCD
```

The foreground program handles ADC conversion requests and LCD
updates, while interrupt service routines manage ADC results,
periodic motor control, and emergency shutdown.

---

## Hardware Pin Configuration

| Peripheral | PIC18F4321 Connection |
|---|---|
| Delay potentiometer | RA0 / AN0 |
| Speed potentiometer | RA1 / AN1 |
| LCD data bus | RD0-RD7 |
| LCD Register Select | RE0 |
| LCD Read/Write | RE1 |
| LCD Enable | RE2 |
| Emergency stop pushbutton | RB0 / INT0 |
| Emergency stop LED | RB1 |
| PWM motor control signal | RC1 / CCP2 |
| Green PWM LED | CCP2 PWM signal |

The potentiometers are connected between +5 V and ground,
with their wipers connected to the respective analog inputs.

The motor requires an appropriate external driver stage.
The PWM signal is a control signal, not a direct motor power supply.

---

## Analog-to-Digital Conversion

The ADC alternates between two analog channels.

| Channel | Function | Digital Range |
|---|---|---|
| AN0 | Speed adjustment delay | 0-1023 |
| AN1 | Maximum speed command | 0-1023 |

The ADC is configured for left-justified results.

The complete 10-bit conversion value is reconstructed using:

```c
ADC_value = ((unsigned int)ADRESH << 2)
          | ((ADRESL >> 6) & 0x03);
```

The ADC interrupt stores the converted value and selects
the next analog input channel.

The main program initiates subsequent conversions.

### Delay Calculation

The delay command is measured in 10 ms timer intervals:

    Delay (ms) = ADC value x 10

| ADC Value | Configured Delay |
|---:|---:|
| 0 | 0 ms |
| 100 | 1,000 ms |
| 250 | 2,500 ms |
| 512 | 5,120 ms |
| 1023 | 10,230 ms |

A zero delay selects the fastest available update rate,
which is one PWM adjustment per Timer0 interrupt.

---

## Timer0 Configuration

Timer0 operates as a 16-bit timer using the internal
instruction clock without a prescaler.

| Parameter | Value |
|---|---|
| Oscillator frequency | 1 MHz |
| Instruction clock | 250 kHz |
| Timer tick | 4 microseconds |
| Timer preload | 0xF63C |
| Decimal preload | 63,036 |
| Counts before overflow | 2,500 |

The nominal timer interval is:

    (65,536 - 63,036) x 4 us = 10 ms

The timer registers are reloaded after each overflow:

```c
TMR0H = 0xF6;
TMR0L = 0x3C;
```

The actual interrupt-to-interrupt interval may include
additional interrupt handling and register reload overhead.

---

## PWM Motor Control

The CCP2 peripheral generates the hardware PWM signal,
using Timer2 as its timing reference.

### PWM Configuration

| Parameter | Value |
|---|---|
| CCP peripheral | CCP2 |
| PWM output pin | RC1 |
| PR2 | 249 |
| Timer2 prescaler | 1:1 |
| PWM period | 1 ms |
| PWM frequency | 1 kHz |
| Duty-cycle command | 0-1000 |

The nominal PWM frequency is calculated using:

    F_PWM = F_OSC / [4 x (PR2 + 1) x Prescaler]

    F_PWM = 1,000,000 / [4 x 250 x 1]

    F_PWM = 1,000 Hz

### Speed Scaling

The 10-bit speed command is scaled to the configured
PWM period range using integer arithmetic.

```c
maxPWM = (unsigned int)(
    ((unsigned long)speed * 1000UL) / 1023UL
);
```

Multiplication is performed before division to preserve
integer precision.

The wider arithmetic type prevents intermediate overflow.

| Speed Command | PWM Value | Nominal Duty Cycle |
|---:|---:|---:|
| 0 | 0 | 0% |
| 256 | 250 | 25% |
| 512 | 500 | 50% |
| 768 | 750 | 75% |
| 1023 | 1000 | 100% |

These values describe the PWM command rather than measured
motor rotational speed.

The design does not implement closed-loop RPM feedback.

---

## Automatic Acceleration and Deceleration

The motor controller automatically adjusts the PWM value
between zero and the selected maximum.

The duty-cycle command increases or decreases in increments
of five according to the configured timing interval.

```mermaid
flowchart TD
    A["Initial PWM = 0"] --> B["Increase PWM by 5"]
    B --> C{"Maximum reached?"}
    C -->|No| B
    C -->|Yes| D["Reverse Ramp Direction"]
    D --> E["Decrease PWM by 5"]
    E --> F{"PWM reached zero?"}
    F -->|No| E
    F -->|Yes| G["Hold at Zero"]
    G --> H{"50 adjustment events?"}
    H -->|No| G
    H -->|Yes| B
```

The ramping logic includes:

- Increasing PWM toward the selected maximum.
- Reversing the duty-cycle ramp at the upper limit.
- Decreasing PWM toward zero.
- Holding the output at zero before restarting.
- Clamping the internal PWM value when the speed limit decreases.

The zero-output hold counter reaches 50 before the upward
ramp resumes. Its timing depends on the selected adjustment
interval rather than being a fixed 500 ms delay.

The ramp direction changes the PWM adjustment direction,
not the physical direction of motor rotation.

### PWM Register Update

```c
CCPR2L = (unsigned char)(pwmValue >> 2);
CCP2CONbits.DC2B = pwmValue & 0x03;
```

The PWM command is divided between the upper eight duty-cycle
bits and the lower two duty-cycle bits.

---

## Interrupt Priority Architecture

The PIC18F4321 interrupt priority system separates emergency
events from routine peripheral processing.

| Interrupt Source | Priority | Function |
|---|---|---|
| INT0 | High | Emergency shutdown |
| ADC | Low | Analog conversion processing |
| Timer0 | Low | Periodic PWM adjustment |

```mermaid
flowchart TD
    A["Interrupt Sources"] --> B["High Priority — INT0"]
    A --> C["Low Priority — ADC and Timer0"]

    B --> D["Latch Emergency Stop"]
    D --> E["Set PWM Registers to Zero"]
    E --> F["Activate Red LED"]

    C --> G["Process ADC Results"]
    C --> H["Reload Timer0"]
    H --> I{"Emergency Stop Active?"}
    I -->|No| J["Update Motor PWM"]
    I -->|Yes| K["Skip PWM Update"]
```

The high-priority interrupt can preempt routine
low-priority interrupt processing.

Shared application variables are declared volatile
because they are accessed by both interrupt routines
and the foreground program.

---

## Emergency Shutdown

The external INT0 interrupt is configured for falling-edge
detection.

When the emergency stop input is triggered, the high-priority
interrupt routine:

1. Clears the INT0 interrupt flag.
2. Sets the emergency stop status.
3. Clears both PWM duty-cycle registers.
4. Activates the red emergency indicator LED.

```c
emergencyStop = 1;

CCPR2L = 0;
CCP2CONbits.DC2B = 0;

RED_LED = 1;
```

Subsequent Timer0 motor updates are gated by the
emergency stop status.

The original program does not include a software restart
command. Normal operation is intended to resume after a
microcontroller reset.

This is an academic firmware-based shutdown demonstration,
not a certified industrial emergency stop system.

---

## LCD User Interface

The system uses an eight-bit parallel LiquidCrystal
implementation to drive a 16x2 character LCD.

Normal operation example:

    Delay: 2500 ms
    Speed: 768

Emergency shutdown example:

    Delay: 2500 ms
    EMERGENCY STOP

The foreground loop includes a 100 ms delay between updates.

The displayed speed value represents the ADC-derived speed
command, not measured RPM or instantaneous ramp duty cycle.

---

## Hardware Demonstration

[Watch the DC Motor Control System Demonstration](./Motor_Control_Demo.mp4)

The original project demonstration video is included
alongside the retained source code.

---

## Functional Verification

| Test | Expected Behavior |
|---|---|
| Adjust AN0 | Change the PWM adjustment interval |
| Adjust AN1 | Change the maximum PWM duty cycle |
| Minimum delay | Update PWM every nominal 10 ms |
| Maximum delay | Adjustment interval of approximately 10.23 s |
| Minimum speed | Zero PWM output |
| Maximum speed | Allow full-scale PWM command |
| Automatic ramp | Increase and decrease duty cycle |
| INT0 activation | Clear PWM registers and illuminate red LED |
| Emergency state | Display emergency stop message |
| Microcontroller reset | Reinitialize the controller |

The table describes expected behavior derived from the
original requirements and retained C implementation.

No new physical hardware measurements or compilation
tests have been performed for this documentation.

---

## Implementation Considerations

The retained academic implementation demonstrates prioritized
interrupt handling and firmware-controlled motor shutdown.

For a production-oriented design, additional engineering
considerations would include:

- Atomic access to shared multi-byte variables.
- Protection against interrupt preemption during PWM updates.
- Independent hardware motor shutdown circuitry.
- Motor driver and inductive load protection.
- Closed-loop speed feedback.
- Fault detection and controlled restart logic.

These are possible improvements, not features claimed
by the original implementation.

---

## Repository Structure

    PIC18F-DC-Motor-Control-System/
    |
    |-- README.md
    |-- motor_controller.c
    |-- config.h
    |-- LiquidCrystal.c
    |-- LiquidCrystal.h
    `-- Motor_Control_Demo.mp4

| File | Description |
|---|---|
| [motor_controller.c](./motor_controller.c) | ADC, PWM, timers, interrupt handling, and motor control |
| [config.h](./config.h) | PIC18F4321 configuration bits |
| [LiquidCrystal.c](./LiquidCrystal.c) | LCD library implementation |
| [LiquidCrystal.h](./LiquidCrystal.h) | LCD library declarations and definitions |
| [Motor_Control_Demo.mp4](./Motor_Control_Demo.mp4) | Original hardware demonstration video |

The original source files are preserved without
functional modifications.

---

## Build and Run

### Requirements

- PIC18F4321 microcontroller
- MPLAB X IDE
- Microchip XC8 compiler
- Compatible PIC programmer
- 16x2 character LCD
- Two potentiometers
- DC motor and appropriate driver circuitry
- Pushbutton, LEDs, and supporting components

### Project Setup

1. Create a PIC18F4321 standalone project in MPLAB X.
2. Select the XC8 compiler.
3. Add motor_controller.c and LiquidCrystal.c.
4. Include config.h and LiquidCrystal.h.
5. Configure the appropriate programming tool.
6. Build and program the microcontroller.
7. Connect the hardware according to the documented interfaces.
8. Adjust the speed and delay potentiometers.
9. Verify PWM operation and the emergency shutdown response.

---

## Engineering Skills Demonstrated

- Embedded C firmware development
- Microcontroller peripheral configuration
- Interrupt-driven programming
- Prioritized interrupt service routines
- Analog-to-digital conversion
- Hardware PWM generation
- Timer calculations and periodic scheduling
- DC motor control
- Automatic duty-cycle ramping
- Integer arithmetic and numerical scaling
- LCD library integration
- Firmware-based protective shutdown
- Hardware interfacing and system integration

---

## Academic Context

| Category | Information |
|---|---|
| University | Cal Poly Pomona |
| Course | ECE 3301 |
| Assessment | Final Examination |
| Project | Interrupt-Driven DC Motor Control System |
| Development platform | PIC18F4321 |
| Developer | David Hernandez |

This project represents the integration of embedded systems
concepts developed throughout the ECE 3301 laboratory series.

## Related Projects

[View PIC18F Embedded Systems Portfolio](https://github.com/DavidHernandez14/PIC18F-Embedded-Systems)

[View Artix-7 FPGA Digital Design Portfolio](https://github.com/DavidHernandez14/Artix7-FPGA-Digital-Design)

## Acknowledgments

Developed as part of ECE 3301 coursework at
California State Polytechnic University, Pomona.

Credit is given to the course instructor for project
requirements, instructional materials, and supporting
library resources.

This repository documents the original academic
implementation for engineering portfolio purposes.

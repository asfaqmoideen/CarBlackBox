# Car Black Box

![Platform](https://img.shields.io/badge/Platform-PIC16F877A-blue)
![Board](https://img.shields.io/badge/Board-PICGenios-brightgreen)
![Toolchain](<https://img.shields.io/badge/Toolchain-MPLAB%20X%20%7C%20XC8-orange>)

A firmware-based automotive event logger developed for the **PICGenios development board** using a Microchip PIC16F877A microcontroller.

The system continuously displays the vehicle time, operating state, and simulated vehicle speed on a 16x2 character LCD. It also records gear changes and collision events, with a timestamp and speed, to external EEPROM.

---

## Features

- Real-time dashboard display on a 16x2 LCD
- Vehicle speed measurement using ADC channel 0
- Speed represented on the dashboard as a value from `00` to `99`
- Gear selection from neutral through first to reverse gear
- Collision event detection and automatic return to neutral
- Timestamped event logging using a DS1307 real-time clock
- Circular storage of up to 10 events in external EEPROM
- Password-protected menu with three login attempts
- Runtime password change workflow
- RTC time, log viewing, log clearing, and log download menu options
- Timer0 interrupt handling for login and screen timeouts

---

## System Overview

```text
Speed Input (ADC0)
       |
       v
PIC16F877A ---- 16x2 Character LCD
       |
       +---------- DS1307 RTC (I2C)
       |
       +---------- External EEPROM (I2C)
       |
       +---------- 6-Button Digital Keypad
```

---

## Hardware

| Component         | Interface / Connection   |
| ----------------- | ------------------------ |
| Microcontroller   | PIC16F877A               |
| Development board | PICGenios                |
| Clock frequency   | 20 MHz                   |
| Character LCD     | 16x2 CLCD                |
| Keypad            | 6 switches on PORTB      |
| Speed input       | ADC channel 0            |
| Real-time clock   | DS1307 over I2C          |
| Event storage     | External EEPROM over I2C |
| I2C frequency     | 100 kHz                  |

### PIC Pin Mapping

| Signal               | PIC Pins / Registers |
| -------------------- | -------------------- |
| CLCD data (4-bit)    | `RD4-RD7`          |
| CLCD register select | `RE2`              |
| CLCD enable          | `RE1`              |
| Digital keypad       | `RB0-RB5`          |
| ADC speed input      | `AN0 / RA0`        |
| I2C serial clock     | `SCL / RC3`        |
| I2C serial data      | `SDA / RC4`        |

> Pin connections marked above are based on the firmware definitions and should be verified against your specific PICGenios board configuration.

---

## Operating Modes

### Dashboard

The dashboard displays:

```text
  TIME   EV  SP
HH:MM:SS  GN  42
```

- `TIME`: DS1307 current time
- `EV`: Current event or gear position
- `SP`: Speed in two digits

### Gear and Event Controls

| Key       | Dashboard action                                  |
| --------- | ------------------------------------------------- |
| SW1       | Increase gear position                            |
| SW2       | Decrease gear position                            |
| SW3       | Record collision event and return gear to neutral |
| SW4 / SW5 | Open the password login screen                    |

Gear values are:

| Code   | Meaning      |
| ------ | ------------ |
| `GN` | Neutral      |
| `G1` | First gear   |
| `G2` | Second gear  |
| `G3` | Third gear   |
| `G4` | Fourth gear  |
| `GR` | Reverse gear |
| `C ` | Collision    |

---

## Login and Menu

The default password is `1010`.

- Press **SW4** for binary digit `0`.
- Press **SW5** for binary digit `1`.
- The password entry times out after approximately 5 seconds.
- Three incorrect attempts activate a 20-second lockout.

After successful login, use SW4/SW5 to move through the menu and SW6 to select an item.

| Menu item       | Function                            |
| --------------- | ----------------------------------- |
| View log        | Scroll through stored event records |
| Clear log       | Reserved menu entry                 |
| Download log    | Reserved menu entry                 |
| Set Time        | Reserved menu entry                 |
| Change Password | Change the runtime password         |

Returning from a secondary screen to the dashboard is supported by SW1 or SW2.

---

## Event Log Format

The firmware uses 10 bytes per event plus a null terminator in the EEPROM buffer.

```text
HHMMSSEVSP
```

| Field |       Length | Description                 |
| ----- | -----------: | --------------------------- |
| Time  | 6 characters | `HHMMSS`                  |
| Event | 2 characters | Gear or collision code      |
| Speed | 2 characters | Speed from `00` to `99` |

Example:

```text
123045G212
```

This represents `12:30:45`, second gear (`G2`), and speed `12`.

The EEPROM storage is circular:

- Maximum retained events: **10**
- After the tenth event, the next event overwrites address `0`
- `log_count` tracks the current number of events available for viewing

---

## Software Structure

| File                                          | Purpose                                               |
| --------------------------------------------- | ----------------------------------------------------- |
| `main.c`                                    | Application initialization and main state machine     |
| `cbb.c` / `cbb.h`                         | Dashboard, login, menu, password, and event functions |
| `adc.c` / `adc.h`                         | ADC speed acquisition                                 |
| `clcd.c` / `clcd.h`                       | 16x2 character LCD driver                             |
| `digital_keypad.c` / `digital_keypad.h`   | Debounced keypad handling                             |
| `ds1307.c` / `ds1307.h`                   | DS1307 RTC interface                                  |
| `external_eeprom.c` / `external_eeprom.h` | External EEPROM read/write operations                 |
| `i2c.c` / `i2c.h`                         | PIC MSSP I2C master routines                          |
| `timers.c` / `timers.h`                   | Timer0 initialization                                 |
| `isr.c`                                     | Timer0 interrupt service routine                      |

---

## Development Environment

- MPLAB X IDE
- Microchip XC8 compiler
- PIC16F877A device support
- PIC16Fxxx_DFP 1.8.167
- Windows build environment

The MPLAB X project configuration targets:

- Language toolchain: **XC8 3.10**
- Device: **PIC16F877A**
- Configuration: **default**
- Optimization level: **-O0**

---

## Build Instructions

### Using MPLAB X IDE

1. Open MPLAB X IDE.
2. Select **File > Open Project**.
3. Open the `CarBlackBox.X` project folder.
4. Confirm that PIC16F877A and XC8 3.10 are selected in project properties.
5. Connect a compatible programmer or debugger.
6. Select **Clean and Build Project**.
7. Select **Make and Program Device**.

### Using the Project Makefile

Open an MPLAB X/MSYS or Windows environment with XC8 available and run:

```bash
make clean
make
```

The generated firmware files are written to:

```text
dist/default/production/
build/default/production/
```

The loadable firmware is typically:

```text
dist/default/production/CarBlackBox.X.production.hex
```

---

## Running on the PICGenios Board

1. Program the PIC16F877A with the generated `.hex` file.
2. Ensure the PICGenios power supply and 20 MHz clock are configured correctly.
3. Connect the potentiometer or speed-input signal to ADC channel 0.
4. Verify the CLCD, keypad, DS1307, and external EEPROM connections.
5. Reset the board.
6. The dashboard appears automatically.
7. Use SW1/SW2 for gear changes and SW3 for a collision event.

---

## Implementation Status

The core dashboard, keypad navigation, password login, password change, RTC display, event logging, and log viewing are implemented.

The following menu entries are currently placeholders and require additional implementation:

- Clear log
- Download log
- Set Time

The password changed through the menu is maintained in firmware RAM and will return to the default `1010` after reset.

---

## Troubleshooting

| Symptom                  | Possible check                                                         |
| ------------------------ | ---------------------------------------------------------------------- |
| LCD is blank             | 20 MHz clock, supply voltage, LCD enable, and RD4-RD7/RE1/RE2 wiring   |
| Keypad does not respond  | RB0-RB5 wiring, keypad pull configuration, and switch debouncing       |
| Incorrect speed          | ADC channel 0 input, reference voltage, and potentiometer/signal range |
| Incorrect or frozen time | DS1307 I2C address, SDA/SCL wiring, and RTC battery                    |
| Logs are missing         | EEPROM I2C address, SDA/SCL wiring, and EEPROM write timing            |
| Login is blocked         | Wait for the 20-second lockout timer or reset the board                |

---

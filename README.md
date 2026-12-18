# STM32-Based 4-Way Smart Traffic Signal Controller

**An intelligent traffic management system using STM32F103C8T6 with emergency vehicle priority, automated signal control, Night Mode and real-time I2C LCD monitoring.**

![STM32](https://img.shields.io/badge/Controller-STM32F103C8T6-blue)
![Language](https://img.shields.io/badge/Language-Arduino%20C%2B%2B-orange)
![Display](https://img.shields.io/badge/Display-I2C%20LCD-green)
![License](https://img.shields.io/badge/License-MIT-yellow)

---

## 1. Project Overview

The STM32-Based 4-Way Smart Traffic Signal Controller is an embedded systems project designed to manage traffic at a four-way road intersection.

The system uses an STM32F103C8T6 (Blue Pill) microcontroller to control four traffic signals. Push buttons are used to simulate emergency vehicle requests from different roads.

When an emergency request is detected, the controller gives priority to the requested road while maintaining safe signal transitions. A 16x2 I2C LCD displays the current operating mode and system information.

The project also includes a Night Mode and an emergency request queue.

## 2. Objectives

- Develop a four-way traffic signal controller using STM32.
- Provide emergency priority through push-button inputs.
- Maintain safe traffic signal sequencing.
- Implement a queue for multiple emergency requests.
- Display real-time system information using an I2C LCD.
- Develop a non-blocking control system using millis().

## 3. Key Features

1. **Four-Way Traffic Management:** Controls four independent road signals.
2. **Exclusive Green Operation:** Only one road receives a green signal at a time.
3. **Emergency Priority:** Push buttons generate emergency requests.
4. **Fast Emergency Transition:** Uses yellow and all-red safety intervals.
5. **Green Extension:** Extends the green duration when the active road requests additional time.
6. **FIFO Emergency Queue:** Stores multiple emergency requests in arrival order.
7. **Early Emergency Clear:** Allows the active emergency request to be cleared.
8. **Night Mode:** Activates blinking yellow signals when any two buttons are held together.
9. **I2C LCD Dashboard:** Displays the current mode, active road and queue information.

*Feature implementation and testing status should be updated after verifying the final firmware and hardware.*

## 4. System Architecture

```mermaid
flowchart TD
    A[Four Push Buttons] --> B[STM32F103C8T6]
    B --> C[Four Traffic Signal Modules]
    B --> D[Blue Emergency LED]
    B --> E[I2C Communication]
    E --> F[16x2 LCD Display]
    B --> G[Serial Monitor]
    H[Power Supply] --> B
```

## 5. Hardware Components

| Component | Specification | Quantity |
|---|---|---:|
| Microcontroller | STM32F103C8T6 Blue Pill | 1 |
| Traffic Signal Module | 4-wire DC module | 4 |
| Push Buttons | Momentary push buttons | 4 |
| Blue LED | Emergency indicator | 1 |
| Resistors | 220–330 Ohm | As required |
| LCD | 16x2 I2C with PCF8574 | 1 |
| Breadboard | Standard | 1 |
| Jumper Wires | Connecting wires | As required |

## 6. Pin Configuration

### Traffic Signal Connections

| Road | Red LED | Yellow LED | Green LED | Push Button |
|---|---|---|---|---|
| North (R1) | PA0 | PA1 | PA2 | PB12 |
| East (R2) | PA3 | PA4 | PA5 | PB13 |
| South (R3) | PA6 | PA7 | PB0 | PB14 |
| West (R4) | PB1 | PB10 | PB11 | PB8 |

### Additional Connections

| Component | STM32 Pin |
|---|---|
| Blue Emergency LED | PA8 |
| LCD SDA | PB7 |
| LCD SCL | PB6 |
| LCD VCC | 5V |
| LCD GND | GND |

**Important Hardware Notes:**

- Push buttons use INPUT_PULLUP configuration.
- Button inputs are active LOW.
- Verify PB8 versus PB15 on the physical board.
- Ensure common ground between connected circuits.
- Check the I2C voltage levels before connecting the LCD to STM32.
- Use suitable driver stages if the traffic signal modules exceed safe GPIO current limits.

## 7. Operating Modes

### Normal Mode

The controller follows a clockwise sequence:

**North → East → South → West → Repeat**

| Parameter | Duration |
|---|---:|
| Green | 5 seconds |
| Yellow | 2 seconds |
| All Red | 1.5 seconds |
| One Road Cycle | 8.5 seconds |
| Complete Four-Road Cycle | 34 seconds |

Only one road receives green at a time. The remaining three roads stay red.

### Emergency Mode

When a push button is pressed:

1. The controller detects the emergency request.
2. The current road transitions through yellow.
3. All roads turn red for the safety interval.
4. The requested road receives green.
5. The blue emergency LED starts blinking.
6. Additional emergency requests are stored in a FIFO queue.

| Operation | Duration |
|---|---:|
| Fast Yellow | 0.7 seconds |
| All Red | 0.4 seconds |
| Emergency Green | 8 seconds |
| Blue LED Blink | 200 ms interval |

### Night Mode

- Hold any two push buttons together for 1.5 seconds.
- All four yellow LEDs blink at 500 ms intervals.
- Tap any one button to exit Night Mode.

### Emergency Queue

Multiple emergency requests are stored in First-In-First-Out (FIFO) order.

The LCD is designed to display queue information such as Q:1 and Q:2.

## 8. Finite State Machine

The controller is designed around six operating states.

1. STARTUP
2. NORMAL_GREEN
3. NORMAL_YELLOW
4. ALL_RED
5. EMERGENCY_GREEN
6. NIGHT_MODE

```mermaid
stateDiagram-v2
    [*] --> STARTUP
    STARTUP --> NORMAL_GREEN
    NORMAL_GREEN --> NORMAL_YELLOW
    NORMAL_YELLOW --> ALL_RED
    ALL_RED --> NORMAL_GREEN
    ALL_RED --> EMERGENCY_GREEN
    EMERGENCY_GREEN --> ALL_RED
    EMERGENCY_GREEN --> NORMAL_GREEN
    NORMAL_GREEN --> NIGHT_MODE
    NIGHT_MODE --> NORMAL_GREEN
```

The actual transitions depend on emergency requests, timers and Night Mode conditions.

## 9. Software Requirements

- Arduino IDE
- STM32duino Core
- STM32F103C8T6 Blue Pill board
- Built-in Wire.h library
- Serial Monitor

### STM32duino Installation

Board Manager URL:

https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json

Install the STM32 MCU based boards package using Arduino IDE Boards Manager.

### Board Configuration

| Setting | Value |
|---|---|
| Board Family | Generic STM32F1 Series |
| Board Variant | BluePill F103C8 |
| USB Support | CDC (generic Serial) |
| Serial Monitor | 115200 baud |
| LCD Interface | I2C |

## 10. Quick Start

### Step 1: Clone the Repository

```bash
git clone https://github.com/YOUR_USERNAME/stm32-smart-traffic-signal-controller.git
```

### Step 2: Open Hardware Test Firmware

Open:

`firmware/stm32_hardware_test/stm32_hardware_test.ino`

Test the individual hardware connections.

### Step 3: Upload Main Firmware

Open:

`firmware/stm32_traffic_light/stm32_traffic_light.ino`

Upload the firmware to the STM32 Blue Pill.

### Step 4: Monitor Output

Open the Arduino IDE Serial Monitor and select 115200 baud.

## 11. Repository Structure

```text
stm32-smart-traffic-signal-controller/
│
├── README.md
├── LICENSE
├── .gitignore
│
├── firmware/
│   ├── stm32_traffic_light/
│   │   └── stm32_traffic_light.ino
│   └── stm32_hardware_test/
│       └── stm32_hardware_test.ino
│
├── hardware/
│   ├── pin_connections.md
│   ├── bill_of_materials.md
│   ├── circuit_diagram.png
│   └── blue_pill_pinout_map.png
│
├── docs/
│   ├── system_working.md
│   ├── unique_features.md
│   ├── testing_guide.md
│   ├── i2c_display_guide.md
│   ├── project_report_working.md
│   ├── report_outline.md
│   ├── block_diagram.png
│   ├── fsm_state_diagram.png
│   └── flowchart.png
│
├── simulation/
│   ├── index.html
│   └── simulation_prompt.md
│
└── media/
    ├── prototype_overview.jpg
    ├── demo_normal_mode.jpg
    ├── demo_emergency_mode.jpg
    ├── demo_night_mode.jpg
    ├── serial_monitor_output.png
    └── demo.gif
```

## 12. Future Scope

- GPS-based emergency vehicle identification.
- Wireless communication between traffic junctions.
- Real-time traffic monitoring.
- Adaptive traffic timing based on vehicle density.
- Centralized traffic management dashboard.
- Mobile application integration.

## 13. Author

**Name:** Srushti Chhapre

**Department:** Electronics and Computer Engineering

**Project:** STM32-Based 4-Way Smart Traffic Signal Controller

**GitHub:** https://github.com/YOUR_USERNAME

## 14. License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for details.
# stm32-smart-traffic-signal-controller
STM32 Based 4-Way Smart Traffic Signal Controller

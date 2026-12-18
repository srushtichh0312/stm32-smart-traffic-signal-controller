

\# Hardware Pin Connections



\## 1. Microcontroller

\- Board: STM32F103C8T6 Blue Pill

\- Core: ARM Cortex-M3

\- Operating voltage: 3.3V



\## 2. Traffic Signal Connections



| Road | Red LED | Yellow LED | Green LED |

|---|---|---|---|

| North (R1) | PA0 | PA1 | PA2 |

| East (R2) | PA3 | PA4 | PA5 |

| South (R3) | PA6 | PA7 | PB0 |

| West (R4) | PB1 | PB10 | PB11 |



\## 3. Emergency Push Buttons



| Road | STM32 Pin |

|---|---|

| North | PB12 |

| East | PB13 |

| South | PB14 |

| West | PB8 |



Buttons are configured using INPUT\_PULLUP.

A button press is detected as LOW.



\## 4. Emergency Indicator

\- Blue LED: PA8

\- Connect the LED through a suitable current-limiting resistor.



\## 5. I2C LCD Display



| LCD Pin | STM32 Pin |

|---|---|

| VCC | 5V supply |

| GND | GND |

| SDA | PB7 |

| SCL | PB6 |



The LCD uses an I2C PCF8574 interface.

Common I2C addresses are 0x27 and 0x3F.



\## 6. Communication

The LCD communicates with STM32 using I2C.

The microcontroller controls the traffic LEDs using GPIO pins.

Push buttons provide emergency requests through GPIO inputs.



\## Important

Verify the actual pin connections before powering the circuit.

Check the voltage compatibility of the I2C LCD module and STM32 pins.

Use suitable driver circuits if the traffic signal module requires more current than a GPIO can safely supply.




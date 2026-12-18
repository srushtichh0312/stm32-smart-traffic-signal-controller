

\# I2C LCD Display Guide



\## Introduction

The project uses a 16x2 LCD with an I2C backpack to display traffic system information.



I2C reduces the number of microcontroller pins required for communication.



\## Connections



| I2C LCD | STM32 Blue Pill |

|---|---|

| VCC | 5V |

| GND | GND |

| SDA | PB7 |

| SCL | PB6 |



\## Working

I2C uses two communication lines:



\- SDA: Serial Data

\- SCL: Serial Clock



The STM32 acts as the I2C controller and sends display data to the LCD module.



\## Address

Common PCF8574 addresses include:

\- 0x27

\- 0x3F



The actual address should be confirmed using an I2C scanner.



\## Arduino IDE

The STM32duino core provides the Wire library.



Include:



&#x20;   #include <Wire.h>



\## Display Information

The LCD can show:

\- System initialization

\- Current road

\- Normal or emergency mode

\- Emergency queue status



\## Important

Check the LCD backpack's logic voltage. Some modules pull SDA and SCL up to 5V, which may not be safe for STM32 pins. Use a suitable I2C level shifter or 3.3V-compatible pull-ups where required.




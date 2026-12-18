

\# Project Report - Working Principle



The STM32-Based 4-Way Smart Traffic Signal Control System is developed to demonstrate an intelligent traffic signal controller with emergency priority.



The STM32F103C8T6 Blue Pill acts as the main processing unit. Four traffic signal modules represent the four roads of a junction. Each road is provided with a push button that acts as a simulated emergency request input.



During normal operation, the controller activates the traffic signals in a predefined sequence. The North, East, South and West roads receive green one after another. The remaining roads are kept red to avoid conflicting traffic movements.



When an emergency request is received, the controller identifies the corresponding road. It performs a controlled signal transition and gives green priority to the selected road. A blue LED provides a visual indication of emergency mode.



A 16x2 I2C LCD is included to display the current road and operating status. The Serial Monitor can also be used for debugging and observing system messages.



The project demonstrates GPIO interfacing, digital input handling, I2C communication, timing control and state-machine-based embedded programming.



The prototype is intended for academic demonstration and can be extended in the future with real emergency vehicle identification, GPS, wireless communication and centralized traffic monitoring.




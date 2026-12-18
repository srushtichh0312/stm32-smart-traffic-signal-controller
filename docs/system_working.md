

\# System Working



\## Introduction

The STM32-Based 4-Way Smart Traffic Signal Control System is designed to manage a four-road junction using an STM32 microcontroller. The system provides normal traffic signal sequencing and emergency priority through push-button inputs.



\## 1. Initialization

When the system is powered ON, the STM32 initializes GPIO pins, push-button inputs, the I2C interface, LCD and Serial communication.



The LCD is checked for availability and the system enters its startup sequence.



\## 2. Normal Traffic Mode

In normal mode, the controller operates four roads sequentially.



The sequence is:

North → East → South → West



During each road's green phase, the remaining roads stay red. After the green phase, the active road changes to yellow, followed by an all-red safety interval before the next road receives green.



\## 3. Emergency Mode

Each road has an individual push button. Pressing a button represents an emergency vehicle request for that road.



The controller identifies the requested road and gives it priority. The normal traffic sequence is interrupted through a controlled transition.



The system changes the active signal to yellow, then provides an all-red interval, and finally gives green to the requested road.



A blue LED blinks to indicate that emergency mode is active.



\## 4. Emergency Request Queue

If multiple emergency requests are received, the controller can maintain them in a queue and process them in order, subject to the final firmware implementation.



\## 5. I2C LCD Dashboard

The 16x2 LCD displays information such as:

\- Current traffic road

\- Operating mode

\- Emergency request status

\- Queue information



\## 6. Night Mode

The proposed night mode uses a combination of push-button inputs to activate a blinking yellow indication for all roads.



\## 7. Controller Operation

The system uses a state-machine approach and millis()-based timing to manage signal transitions without blocking the main program loop.



\## Conclusion

The prototype demonstrates how a microcontroller can coordinate traffic signals and provide priority to a simulated emergency request. The system can be extended with vehicle detection, wireless communication and real-time monitoring in future versions.




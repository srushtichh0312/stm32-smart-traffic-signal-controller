

\# Testing Guide



\## 1. Power Supply Test

\- Check the STM32 board supply.

\- Verify common GND connections.

\- Check the voltage ratings of all modules.



\## 2. GPIO Test

\- Test each red, yellow and green output individually.

\- Confirm that each output controls the correct road and colour.



\## 3. Push Button Test

\- Press each emergency button separately.

\- Verify that the correct road request is detected.

\- Check that button inputs remain stable when released.



\## 4. Normal Mode Test

\- Observe the North, East, South and West sequence.

\- Confirm that only one road receives green at a time.

\- Confirm that other roads remain red.



\## 5. Emergency Mode Test

\- Press each road's emergency button.

\- Verify the transition to emergency priority.

\- Check the blue LED indication.



\## 6. LCD Test

\- Check the LCD startup message.

\- Verify that road and mode information are displayed.

\- Check the I2C address if the LCD is not detected.



\## 7. Night Mode Test

\- Test the button combination used to activate night mode.

\- Verify the blinking yellow indication.

\- Test the exit operation.



\## 8. Serial Monitor Test

\- Open Serial Monitor at 115200 baud.

\- Observe system initialization and status messages.



\## Safety

Perform initial testing on a low-voltage prototype.

Do not connect the prototype directly to real traffic infrastructure.

Record actual results instead of assuming that a test has passed.




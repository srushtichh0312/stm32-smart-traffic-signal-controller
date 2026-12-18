

\# Traffic Signal Simulation Prompt



Create a browser-based interactive simulation for an STM32-based four-way smart traffic signal controller.



\## Junction Layout

\- Show a four-way road intersection.

\- North, East, South and West roads.

\- Each road must have red, yellow and green traffic lights.

\- Display four emergency push buttons, one for each road.



\## Normal Mode

\- Simulate the sequence North, East, South and West.

\- Only one road should show green at a time.

\- Other roads must remain red.

\- Show yellow and all-red transition intervals.



\## Emergency Mode

\- Each button represents an emergency request for its road.

\- Pressing a button should trigger a safe transition.

\- The selected road receives green priority.

\- Show a blinking blue emergency indicator.



\## LCD Dashboard

Display:

\- Current road

\- Current mode

\- Emergency request

\- Queue count



\## Night Mode

\- Add a control for night mode.

\- Show blinking yellow lights for all roads.



\## Design

\- Clean dashboard layout.

\- Realistic road intersection.

\- Clear labels.

\- Responsive desktop and mobile layout.

\- Add a reset button.



This is a visual software simulation of the proposed embedded system. Clearly distinguish simulation behaviour from actual hardware implementation.




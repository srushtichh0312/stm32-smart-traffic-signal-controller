/*
 * ============================================================================
 * Project: STM32-Based Smart Traffic Signal Control System
 *          4-Way Intersection (Indian Method 1: Ek-Ek Road System) + 16x2 LCD
 * Board:   STM32F103C8T6 (Blue Pill)
 * IDE:     Arduino IDE with STM32duino Core (NO external LCD library needed!)
 * ============================================================================
 * Features Included:
 *   1. Normal Mode (Indian Method 1): Clockwise single-road cycle
 *                                     R1(N) -> R2(E) -> R3(S) -> R4(W)
 *                                     Only 1 road Green at a time; 3 roads Red.
 *   2. Emergency Priority Mode      : Press any road button -> ONLY that road
 *                                     turns Green (all 3 other roads stay Red)
 *                                     so right-turn collisions are prevented!
 *                                     Blue LED blinks fast during emergency.
 *   3. 16x2 I2C LCD Dashboard       : Auto-detects 0x27/0x3F on PB6/PB7,
 *                                     shows live countdown, active road & queue.
 *   4. Multi-Emergency FIFO Queue   : Another road's button pressed during
 *                                     emergency is queued (Q:1) & served next.
 *   5. Early Emergency Clear        : Tap active emergency road button again
 *                                     (after 1s) to resume normal mode early.
 *   6. Night Mode (Zero Accidents!) : Hold ANY 2 buttons together for 1.5s ->
 *                                     All 4 Yellow blink. Tap ANY 1 button
 *                                     once -> Instant Normal Mode!
 * ============================================================================
 * Pinout Summary:
 *   Road 1 / North (R, Y, G) : PA0, PA1, PA2   | Button 1 : PB12 (INPUT_PULLUP)
 *   Road 2 / East  (R, Y, G) : PA3, PA4, PA5   | Button 2 : PB13 (INPUT_PULLUP)
 *   Road 3 / South (R, Y, G) : PA6, PA7, PB0   | Button 3 : PB14 (INPUT_PULLUP)
 *   Road 4 / West  (R, Y, G) : PB1, PB10, PB11 | Button 4 : PB8  (INPUT_PULLUP)
 *   Blue Emergency LED       : PA8 (via 220-330 Ohm resistor to GND)
 *   16x2 I2C LCD             : VCC->5V, GND->GND, SDA->PB7, SCL->PB6
 * ============================================================================
 */

#include <Wire.h>
#include <string.h>

// ============================================================================
// MODE OPTION:
//   false = Indian Method 1 (Ek-Ek Road Exclusive: ONLY pressed road Green,
//           other 3 roads strictly Red -> prevents right-turn collisions)
//   true  = Opposite Pair Green Corridor (N+S or E+W Green together)
// ============================================================================
#define GREEN_CORRIDOR_MODE false

// --- Direction Constants ---
enum Direction {
  DIR_NORTH = 0,  // Road 1
  DIR_EAST  = 1,  // Road 2
  DIR_SOUTH = 2,  // Road 3
  DIR_WEST  = 3,  // Road 4
  NUM_DIRS  = 4
};

const char* DIR_NAMES[NUM_DIRS] = {
  "Road 1 (North)",
  "Road 2 (East)",
  "Road 3 (South)",
  "Road 4 (West)"
};

const char* DIR_SHORT[NUM_DIRS] = { "R1(N)", "R2(E)", "R3(S)", "R4(W)" };

// --- Pin Mapping Arrays ---
const uint8_t RED_PINS[NUM_DIRS]    = { PA0, PA3, PA6, PB1  };
const uint8_t YELLOW_PINS[NUM_DIRS] = { PA1, PA4, PA7, PB10 };
const uint8_t GREEN_PINS[NUM_DIRS]  = { PA2, PA5, PB0, PB11 };
const uint8_t BUTTON_PINS[NUM_DIRS] = { PB12, PB13, PB14, PB8 };
const uint8_t BLUE_LED_PIN          = PA8;

// --- Normal Mode Timing Constants (ms) ---
const unsigned long NORMAL_GREEN_TIME    = 5000;  // 5.0 s normal green
const unsigned long NORMAL_YELLOW_TIME   = 2000;  // 2.0 s normal yellow
const unsigned long NORMAL_ALL_RED_TIME  = 1500;  // 1.5 s normal all-red

// --- Fast Emergency Transition Timings (Total switch = 1.1 s) ---
const unsigned long EMERGENCY_YELLOW_TIME  = 700;   // 0.7 s fast yellow
const unsigned long EMERGENCY_ALL_RED_TIME = 400;   // 0.4 s fast all-red
const unsigned long EMERGENCY_GREEN_TIME   = 8000;  // 8.0 s emergency green
const unsigned long EARLY_CLEAR_GRACE_TIME = 1000;  // 1.0 s double-tap guard

// --- Blink, Debounce & Hold Timings (ms) ---
const unsigned long BLUE_BLINK_INTERVAL  = 200;   // 200 ms Blue LED blink
const unsigned long NIGHT_BLINK_INTERVAL = 500;   // 500 ms All-Yellow blink
const unsigned long DEBOUNCE_DELAY       = 30;    // 30 ms responsive button debounce
const unsigned long NIGHT_MODE_HOLD_TIME = 1500;  // 1.5 s hold (ANY 2 buttons) for Night Mode
const unsigned long TELEMETRY_INTERVAL   = 500;   // 0.5 s LCD & Serial refresh

// --- Traffic Controller States ---
enum SystemState {
  STATE_NORMAL_GREEN,
  STATE_NORMAL_YELLOW,
  STATE_ALL_RED,
  STATE_EMERGENCY_GREEN,
  STATE_EMERGENCY_YELLOW,
  STATE_NIGHT_MODE
};

SystemState currentState     = STATE_NORMAL_GREEN;
int activeDir                = DIR_NORTH;
int emergencyDir             = -1;
bool emergencyPending        = false;
unsigned long stateStartTime = 0;
unsigned int emergencyCount  = 0;

// --- Multi-Emergency FIFO Queue ---
int emergencyQueue[NUM_DIRS];
int queueCount = 0;

// --- Timers ---
bool blueLedState               = false;
unsigned long lastBlueBlinkTime = 0;
bool nightYellowState           = false;
unsigned long lastNightBlink    = 0;
unsigned long lastDisplayTime   = 0;
unsigned long lastSerialTime    = 0;

// --- Button Debounce & 2-Button Night Mode Combo Tracking ---
int lastButtonReading[NUM_DIRS]          = { HIGH, HIGH, HIGH, HIGH };
int stableButtonState[NUM_DIRS]          = { HIGH, HIGH, HIGH, HIGH };
unsigned long lastDebounceTime[NUM_DIRS] = { 0, 0, 0, 0 };
unsigned long nightComboStartTime        = 0;
bool nightComboTriggered                 = false;

// ============================================================================
// Built-in 16x2 I2C LCD Driver (PCF8574, Auto-Detect 0x27/0x3F, No Library!)
// ============================================================================
uint8_t lcdAddr = 0;
bool lcdBacklightOn = true;
char lastLcdLine1[17] = "";
char lastLcdLine2[17] = "";

void lcdWriteExpander(uint8_t data) {
  if (lcdAddr == 0) return;
  Wire.beginTransmission(lcdAddr);
  Wire.write(data | (lcdBacklightOn ? 0x08 : 0x00));  // 0x08 = Backlight ON
  Wire.endTransmission();
}

void lcdBlinkBacklight(int times) {
  if (lcdAddr == 0) return;
  for (int i = 0; i < times; i++) {
    lcdBacklightOn = false;
    lcdWriteExpander(0x00);
    delay(200);
    lcdBacklightOn = true;
    lcdWriteExpander(0x00);
    delay(200);
  }
}

void lcdPulseEnable(uint8_t data) {
  lcdWriteExpander(data | 0x04);   // EN = HIGH
  delayMicroseconds(5);
  lcdWriteExpander(data & ~0x04);  // EN = LOW
  delayMicroseconds(100);
}

void lcdWrite4Bits(uint8_t value) {
  lcdWriteExpander(value);
  lcdPulseEnable(value);
}

void lcdSend(uint8_t value, uint8_t mode) {
  lcdWrite4Bits((value & 0xF0) | mode);
  lcdWrite4Bits(((value << 4) & 0xF0) | mode);
}

void lcdCommand(uint8_t cmd) {
  lcdSend(cmd, 0x00);
  if (cmd == 0x01 || cmd == 0x02) delay(5);
}

void lcdWriteChar(uint8_t ch) {
  lcdSend(ch, 0x01);
}

void lcdInitAuto() {
  Wire.setSDA(PB7);
  Wire.setSCL(PB6);
  Wire.begin();
  Wire.setClock(100000);
  delay(100);

  // Auto-detect PCF8574 / PCF8574A LCD address (0x20-0x27 or 0x38-0x3F)
  lcdAddr = 0;
  for (uint8_t addr = 0x20; addr <= 0x3F; addr++) {
    if (addr > 0x27 && addr < 0x38) continue;
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      lcdAddr = addr;
      break;
    }
  }

  if (lcdAddr == 0) {
    Serial.println(F("[LCD] Not detected on PB6/PB7 (running LED-only mode)."));
    return;
  }

  Serial.print(F("[LCD] 16x2 I2C LCD detected at 0x"));
  Serial.println(lcdAddr, HEX);

  // Blink backlight twice to confirm I2C communication & allow LCD power-up settle
  lcdBlinkBacklight(2);

  delay(50);
  lcdWriteExpander(0x00);
  delay(50);
  lcdWrite4Bits(0x30); delay(5);
  lcdWrite4Bits(0x30); delay(5);
  lcdWrite4Bits(0x30); delayMicroseconds(150);
  lcdWrite4Bits(0x20);  // Switch to 4-bit mode

  lcdCommand(0x28);  // 2 lines, 5x8 font
  lcdCommand(0x0C);  // Display ON, cursor OFF
  lcdCommand(0x06);  // Auto-increment
  lcdCommand(0x01);  // Clear

  // Reset cached lines so the first lcdPrintLines() always writes to the screen
  lastLcdLine1[0] = '\0';
  lastLcdLine2[0] = '\0';
}

void lcdPrintLines(const char* line1, const char* line2) {
  if (lcdAddr == 0) return;

  // Skip I2C write if screen text has not changed (prevents flicker & lag)
  if (strcmp(line1, lastLcdLine1) == 0 && strcmp(line2, lastLcdLine2) == 0) {
    return;
  }
  strncpy(lastLcdLine1, line1, 16); lastLcdLine1[16] = '\0';
  strncpy(lastLcdLine2, line2, 16); lastLcdLine2[16] = '\0';

  lcdCommand(0x80);
  for (int i = 0; i < 16; i++) {
    if (line1[i] != '\0') {
      lcdWriteChar(line1[i]);
    } else {
      for (int j = i; j < 16; j++) lcdWriteChar(' ');
      break;
    }
  }

  lcdCommand(0xC0);
  for (int i = 0; i < 16; i++) {
    if (line2[i] != '\0') {
      lcdWriteChar(line2[i]);
    } else {
      for (int j = i; j < 16; j++) lcdWriteChar(' ');
      break;
    }
  }
}

// ============================================================================
// Direction & Green Corridor Helper Functions
// ============================================================================

int oppositeDir(int dir) {
  return (dir + 2) % NUM_DIRS;  // North(0)<->South(2), East(1)<->West(3)
}

bool isSameCorridor(int d1, int d2) {
  if (d1 < 0 || d2 < 0) return false;
  if (GREEN_CORRIDOR_MODE) {
    return (d1 == d2) || (d1 == oppositeDir(d2));
  }
  return (d1 == d2);
}

const char* corridorLabel(int dir) {
  if (GREEN_CORRIDOR_MODE) {
    return (dir == DIR_NORTH || dir == DIR_SOUTH) ? "N+S" : "E+W";
  }
  return DIR_SHORT[dir];
}

// ============================================================================
// LED Control Helper Functions
// ============================================================================

void setAllRed() {
  for (int i = 0; i < NUM_DIRS; i++) {
    digitalWrite(RED_PINS[i],    HIGH);
    digitalWrite(YELLOW_PINS[i], LOW);
    digitalWrite(GREEN_PINS[i],  LOW);
  }
}

void setAllYellow(bool state) {
  for (int i = 0; i < NUM_DIRS; i++) {
    digitalWrite(RED_PINS[i],    LOW);
    digitalWrite(YELLOW_PINS[i], state ? HIGH : LOW);
    digitalWrite(GREEN_PINS[i],  LOW);
  }
}

// Normal mode: Single direction Green, other 3 Red
void setDirectionGreen(int dir) {
  for (int i = 0; i < NUM_DIRS; i++) {
    bool isTarget = (i == dir);
    digitalWrite(RED_PINS[i],    isTarget ? LOW  : HIGH);
    digitalWrite(YELLOW_PINS[i], LOW);
    digitalWrite(GREEN_PINS[i],  isTarget ? HIGH : LOW);
  }
}

// Normal mode: Single direction Yellow, other 3 Red
void setDirectionYellow(int dir) {
  for (int i = 0; i < NUM_DIRS; i++) {
    bool isTarget = (i == dir);
    digitalWrite(RED_PINS[i],    isTarget ? LOW  : HIGH);
    digitalWrite(YELLOW_PINS[i], isTarget ? HIGH : LOW);
    digitalWrite(GREEN_PINS[i],  LOW);
  }
}

// Emergency mode: Opens Green Corridor (dir + oppositeDir Green, cross-roads Red)
void setEmergencyGreen(int dir) {
  for (int i = 0; i < NUM_DIRS; i++) {
    bool isTarget = isSameCorridor(i, dir);
    digitalWrite(RED_PINS[i],    isTarget ? LOW  : HIGH);
    digitalWrite(YELLOW_PINS[i], LOW);
    digitalWrite(GREEN_PINS[i],  isTarget ? HIGH : LOW);
  }
}

// Emergency mode: Corridor Yellow before clearing
void setEmergencyYellow(int dir) {
  for (int i = 0; i < NUM_DIRS; i++) {
    bool isTarget = isSameCorridor(i, dir);
    digitalWrite(RED_PINS[i],    isTarget ? LOW  : HIGH);
    digitalWrite(YELLOW_PINS[i], isTarget ? HIGH : LOW);
    digitalWrite(GREEN_PINS[i],  LOW);
  }
}

void runStartupSelfTest() {
  setAllRed();           delay(250);
  setAllYellow(true);    delay(250);
  for (int i = 0; i < NUM_DIRS; i++) {
    digitalWrite(RED_PINS[i], LOW);
    digitalWrite(YELLOW_PINS[i], LOW);
    digitalWrite(GREEN_PINS[i], HIGH);
  }
  delay(250);
  setAllRed();
  digitalWrite(BLUE_LED_PIN, HIGH);
  delay(250);
  digitalWrite(BLUE_LED_PIN, LOW);
}

// ============================================================================
// Multi-Emergency FIFO Queue Functions
// ============================================================================

void clearEmergencyQueue() {
  queueCount = 0;
}

void enqueueEmergency(int dir) {
  if (isSameCorridor(dir, emergencyDir)) return;

  for (int i = 0; i < queueCount; i++) {
    if (isSameCorridor(emergencyQueue[i], dir)) return;
  }

  if (queueCount < NUM_DIRS) {
    emergencyQueue[queueCount++] = dir;
    Serial.print(F("[QUEUE] Added Road -> "));
    Serial.print(corridorLabel(dir));
    Serial.print(F(" (Queued: "));
    Serial.print(queueCount);
    Serial.println(F(")"));
  }
}

int dequeueEmergency() {
  if (queueCount == 0) return -1;
  int nextDir = emergencyQueue[0];
  for (int i = 1; i < queueCount; i++) {
    emergencyQueue[i - 1] = emergencyQueue[i];
  }
  queueCount--;
  return nextDir;
}

// ============================================================================
// Night Mode Enter / Exit
// ============================================================================

void enterNightMode(unsigned long now) {
  emergencyPending = false;
  emergencyDir     = -1;
  clearEmergencyQueue();
  blueLedState     = false;
  digitalWrite(BLUE_LED_PIN, LOW);

  currentState     = STATE_NIGHT_MODE;
  nightYellowState = true;
  lastNightBlink   = now;
  setAllYellow(true);

  lcdPrintLines("   NIGHT MODE   ", "TAP BTN TO EXIT ");
  Serial.println(F("[MODE] NIGHT MODE ON (Press ANY button to exit)"));
}

void exitNightMode(unsigned long now) {
  emergencyPending = false;
  emergencyDir     = -1;
  clearEmergencyQueue();
  blueLedState     = false;
  digitalWrite(BLUE_LED_PIN, LOW);

  activeDir      = DIR_NORTH;
  currentState   = STATE_NORMAL_GREEN;
  stateStartTime = now;
  lastDisplayTime = 0;  // Force immediate LCD refresh
  setDirectionGreen(activeDir);

  Serial.println(F("[MODE] NIGHT MODE OFF -> Normal Mode Resumed"));
}

// ============================================================================
// Instant Press Handler (Emergency Priority / Queue / Early Clear)
// ============================================================================

void handleEmergencyShortPress(int reqDir, unsigned long now) {
  lastDisplayTime = 0;  // Force immediate LCD refresh on button press

  // 1. Early Emergency Clear: Tap active emergency road button again after 1s
  if (currentState == STATE_EMERGENCY_GREEN && isSameCorridor(reqDir, activeDir)) {
    if (now - stateStartTime >= EARLY_CLEAR_GRACE_TIME) {
      Serial.print(F("[EMERGENCY] Early Clear -> "));
      Serial.println(corridorLabel(activeDir));
      currentState   = STATE_EMERGENCY_YELLOW;
      stateStartTime = now;
      setEmergencyYellow(activeDir);
    }
    return;
  }

  // 2. Multi-Emergency Queue: If an emergency is already active/pending
  if (emergencyPending) {
    enqueueEmergency(reqDir);
    return;
  }

  // 3. Start New Emergency Priority!
  emergencyPending  = true;
  emergencyDir      = reqDir;
  emergencyCount++;
  blueLedState      = true;
  lastBlueBlinkTime = now;
  digitalWrite(BLUE_LED_PIN, HIGH);

  Serial.print(F("[EMERGENCY #"));
  Serial.print(emergencyCount);
  Serial.print(F("] Requested by "));
  Serial.print(DIR_NAMES[reqDir]);
  Serial.print(F(" -> Priority Road: "));
  Serial.println(corridorLabel(reqDir));

  if (currentState == STATE_NORMAL_GREEN) {
    if (isSameCorridor(reqDir, activeDir)) {
      // Cross-roads are ALREADY Red -> Open full corridor immediately!
      activeDir      = reqDir;
      currentState   = STATE_EMERGENCY_GREEN;
      stateStartTime = now;
      setEmergencyGreen(activeDir);
    } else {
      // Cross-road is currently Green -> Fast 0.7s Yellow -> 0.4s All-Red
      currentState   = STATE_NORMAL_YELLOW;
      stateStartTime = now;
      setDirectionYellow(activeDir);
    }
  }
}

// ============================================================================
// Button Scanner:
//   - ANY 1 Button Press            -> INSTANT Emergency Priority (Never Night Mode!)
//   - Hold ANY 2 Buttons for 1.5s   -> Night Mode ON (Only when YOU want it!)
//   - Tap ANY 1 Button in NightMode -> Instant Normal Mode
// ============================================================================

void scanButtons(unsigned long now) {
  for (int i = 0; i < NUM_DIRS; i++) {
    int reading = digitalRead(BUTTON_PINS[i]);

    if (reading != lastButtonReading[i]) {
      lastDebounceTime[i] = now;
    }
    lastButtonReading[i] = reading;

    if ((now - lastDebounceTime[i]) > DEBOUNCE_DELAY) {
      if (reading != stableButtonState[i]) {
        stableButtonState[i] = reading;

        // Trigger IMMEDIATELY on button press-down (HIGH -> LOW)
        if (stableButtonState[i] == LOW) {
          if (currentState == STATE_NIGHT_MODE) {
            nightComboTriggered = true;  // Prevent accidental re-entry until released
            exitNightMode(now);
          } else {
            handleEmergencyShortPress(i, now);
          }
        }
      }
    }
  }

  // Count how many buttons are currently pressed at the same time
  int pressedCount = 0;
  for (int i = 0; i < NUM_DIRS; i++) {
    if (stableButtonState[i] == LOW) {
      pressedCount++;
    }
  }

  // Night Mode turns ON ONLY when ANY 2 buttons are held together for 1.5s
  if (currentState != STATE_NIGHT_MODE) {
    if (pressedCount >= 2) {
      if (nightComboStartTime == 0) {
        nightComboStartTime = now;
      } else if (!nightComboTriggered && (now - nightComboStartTime >= NIGHT_MODE_HOLD_TIME)) {
        nightComboTriggered = true;
        enterNightMode(now);
      }
    } else {
      nightComboStartTime = 0;
      if (pressedCount == 0) {
        nightComboTriggered = false;
      }
    }
  } else {
    nightComboStartTime = 0;
    if (pressedCount == 0) {
      nightComboTriggered = false;
    }
  }
}

// ============================================================================
// Blue LED Blink & Live 16x2 LCD + Serial Dashboard
// ============================================================================

void updateBlueLedBlink(unsigned long now) {
  if (emergencyPending && currentState != STATE_NIGHT_MODE) {
    if (now - lastBlueBlinkTime >= BLUE_BLINK_INTERVAL) {
      lastBlueBlinkTime = now;
      blueLedState = !blueLedState;
      digitalWrite(BLUE_LED_PIN, blueLedState ? HIGH : LOW);
    }
  } else if (blueLedState) {
    blueLedState = false;
    digitalWrite(BLUE_LED_PIN, LOW);
  }
}

void updateLiveDisplay(unsigned long now) {
  if (now - lastDisplayTime < TELEMETRY_INTERVAL) return;
  lastDisplayTime = now;

  char line1[17], line2[17];
  unsigned long elapsed = now - stateStartTime;

  switch (currentState) {
    case STATE_NORMAL_GREEN: {
      unsigned long rem = (elapsed < NORMAL_GREEN_TIME) ? (NORMAL_GREEN_TIME - elapsed + 999) / 1000 : 0;
      snprintf(line1, sizeof(line1), "NORMAL  | %s", DIR_SHORT[activeDir]);
      snprintf(line2, sizeof(line2), "GREEN   | T:%02lus", rem);
      break;
    }
    case STATE_NORMAL_YELLOW: {
      if (emergencyPending) {
        snprintf(line1, sizeof(line1), "!EMERGENCY WAIT!");
        snprintf(line2, sizeof(line2), "SWITCH -> %s", corridorLabel(emergencyDir));
      } else {
        snprintf(line1, sizeof(line1), "NORMAL  | %s", DIR_SHORT[activeDir]);
        snprintf(line2, sizeof(line2), "YELLOW  | WAIT");
      }
      break;
    }
    case STATE_ALL_RED: {
      if (emergencyPending) {
        snprintf(line1, sizeof(line1), "!EMERGENCY WAIT!");
        snprintf(line2, sizeof(line2), "ALL RED -> %s", corridorLabel(emergencyDir));
      } else {
        snprintf(line1, sizeof(line1), "NORMAL  | CLEAR");
        snprintf(line2, sizeof(line2), "ALL ROADS RED");
      }
      break;
    }
    case STATE_EMERGENCY_GREEN: {
      unsigned long rem = (elapsed < EMERGENCY_GREEN_TIME) ? (EMERGENCY_GREEN_TIME - elapsed + 999) / 1000 : 0;
      snprintf(line1, sizeof(line1), GREEN_CORRIDOR_MODE ? "!CORRIDOR! Q:%d" : "!EMERGENCY! Q:%d", queueCount);
      snprintf(line2, sizeof(line2), "%s GRN  T:%02lus", corridorLabel(activeDir), rem);
      break;
    }
    case STATE_EMERGENCY_YELLOW: {
      snprintf(line1, sizeof(line1), GREEN_CORRIDOR_MODE ? "!CORRIDOR! Q:%d" : "!EMERGENCY! Q:%d", queueCount);
      snprintf(line2, sizeof(line2), "%s YEL  CLEAR", corridorLabel(activeDir));
      break;
    }
    case STATE_NIGHT_MODE: {
      snprintf(line1, sizeof(line1), "   NIGHT MODE   ");
      snprintf(line2, sizeof(line2), "TAP BTN TO EXIT ");
      break;
    }
  }

  lcdPrintLines(line1, line2);

  // Print to Serial Monitor once per second
  if (now - lastSerialTime >= 1000) {
    lastSerialTime = now;
    Serial.print(line1);
    Serial.print(F("  ||  "));
    Serial.println(line2);
  }
}

// ============================================================================
// Setup & Main Loop
// ============================================================================

void setup() {
  Serial.begin(115200);
  // Wait up to 2s for USB Serial (CDC) to connect on PC, without blocking standalone power
  unsigned long serialWaitStart = millis();
  while (!Serial && (millis() - serialWaitStart < 2000)) {
    delay(10);
  }
  Serial.println(F("\n=== STM32 4-Way Smart Traffic + Green Corridor + LCD ==="));

  for (int i = 0; i < NUM_DIRS; i++) {
    pinMode(RED_PINS[i],    OUTPUT);
    pinMode(YELLOW_PINS[i], OUTPUT);
    pinMode(GREEN_PINS[i],  OUTPUT);
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);

    int initState        = digitalRead(BUTTON_PINS[i]);
    lastButtonReading[i] = initState;
    stableButtonState[i] = initState;
    if (initState == LOW) {
      Serial.print(F("[WARNING] Button shorted on "));
      Serial.println(DIR_NAMES[i]);
    }
  }

  pinMode(BLUE_LED_PIN, OUTPUT);
  digitalWrite(BLUE_LED_PIN, LOW);

  // Run LED self-test BEFORE LCD init so power dips cannot reset the LCD
  runStartupSelfTest();

  // Initialize 16x2 I2C LCD and show startup banner
  lcdInitAuto();
  lcdPrintLines("STM32 TRAFFIC", "SYSTEM READY!");
  delay(600);

  activeDir      = DIR_NORTH;
  currentState   = STATE_NORMAL_GREEN;
  stateStartTime = millis();
  lastDisplayTime = 0;  // Force immediate LCD update on first loop()
  setDirectionGreen(activeDir);
}

void loop() {
  unsigned long now = millis();

  scanButtons(now);
  updateBlueLedBlink(now);
  updateLiveDisplay(now);

  switch (currentState) {
    case STATE_NIGHT_MODE:
      if (now - lastNightBlink >= NIGHT_BLINK_INTERVAL) {
        lastNightBlink   = now;
        nightYellowState = !nightYellowState;
        setAllYellow(nightYellowState);
      }
      break;

    case STATE_NORMAL_GREEN:
      if (now - stateStartTime >= NORMAL_GREEN_TIME) {
        currentState   = STATE_NORMAL_YELLOW;
        stateStartTime = now;
        setDirectionYellow(activeDir);
      }
      break;

    case STATE_NORMAL_YELLOW: {
      unsigned long yellowLimit = emergencyPending ? EMERGENCY_YELLOW_TIME : NORMAL_YELLOW_TIME;
      if (now - stateStartTime >= yellowLimit) {
        currentState   = STATE_ALL_RED;
        stateStartTime = now;
        setAllRed();
      }
      break;
    }

    case STATE_ALL_RED: {
      unsigned long allRedLimit = emergencyPending ? EMERGENCY_ALL_RED_TIME : NORMAL_ALL_RED_TIME;
      if (now - stateStartTime >= allRedLimit) {
        if (emergencyPending) {
          activeDir      = emergencyDir;
          currentState   = STATE_EMERGENCY_GREEN;
          stateStartTime = now;
          setEmergencyGreen(activeDir);
        } else {
          activeDir      = (activeDir + 1) % NUM_DIRS;
          currentState   = STATE_NORMAL_GREEN;
          stateStartTime = now;
          setDirectionGreen(activeDir);
        }
      }
      break;
    }

    case STATE_EMERGENCY_GREEN:
      if (now - stateStartTime >= EMERGENCY_GREEN_TIME) {
        currentState   = STATE_EMERGENCY_YELLOW;
        stateStartTime = now;
        setEmergencyYellow(activeDir);
      }
      break;

    case STATE_EMERGENCY_YELLOW: {
      unsigned long yellowLimit = (queueCount > 0) ? EMERGENCY_YELLOW_TIME : NORMAL_YELLOW_TIME;
      if (now - stateStartTime >= yellowLimit) {
        if (queueCount > 0) {
          emergencyDir     = dequeueEmergency();
          emergencyPending = true;
        } else {
          emergencyPending = false;
          emergencyDir     = -1;
          blueLedState     = false;
          digitalWrite(BLUE_LED_PIN, LOW);
        }

        currentState   = STATE_ALL_RED;
        stateStartTime = now;
        setAllRed();
      }
      break;
    }
  }
}

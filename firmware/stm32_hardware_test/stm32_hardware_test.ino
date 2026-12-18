
/*
  STM32 Blue Pill - Hardware Test
  Project: 4-Way Smart Traffic Signal Controller

  Test one output at a time before connecting
  the complete traffic signal circuit.
*/

const int testPins[] = {
  PA0, PA1, PA2,
  PA3, PA4, PA5,
  PA6, PA7, PB0,
  PB1, PB10, PB11,
  PA8
};

const int totalPins = sizeof(testPins) / sizeof(testPins[0]);

void setup() {
  Serial.begin(115200);
  Serial.println("STM32 Hardware Test Started");

  for (int i = 0; i < totalPins; i++) {
    pinMode(testPins[i], OUTPUT);
    digitalWrite(testPins[i], LOW);
  }
}

void loop() {
  for (int i = 0; i < totalPins; i++) {
    digitalWrite(testPins[i], HIGH);

    Serial.print("Testing pin index: ");
    Serial.println(i);

    delay(1000);

    digitalWrite(testPins[i], LOW);
    delay(300);
  }
}

#include <Arduino.h>

// Teste via cabo USB: mostra os valores do joystick no Monitor Serial.
// Sem Bluetooth. Ligações: VRx GPIO0, VRy GPIO1, SW GPIO6, VCC 3V3, GND GND.

const int PIN_X = 0;
const int PIN_Y = 1;
const int PIN_SW = 6;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SW, INPUT_PULLUP);
  analogReadResolution(12);
}

void loop() {
  int x = analogRead(PIN_X);
  int y = analogRead(PIN_Y);
  bool sw = digitalRead(PIN_SW) == LOW;  // LOW = apertado

  Serial.printf("X=%4d  Y=%4d  SW=%s\n", x, y, sw ? "APERTADO" : "solto");
  delay(200);
}

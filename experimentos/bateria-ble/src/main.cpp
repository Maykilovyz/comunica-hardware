#include <Arduino.h>
#include <BleGamepad.h>
#include "esp_sleep.h"
#include "driver/gpio.h"

// Roda de Palavras - ESP32-C3 Super Mini com bateria
// SW clique curto = falar | SW segurado 3 s = desliga | SW com a placa desligada = liga
// Ligue a placa com o joystick SOLTO (o centro é calibrado no boot)

const int PIN_X = 0;
const int PIN_Y = 1;
const int PIN_SW = 4;
const int PIN_VCC_JOY = 5;

const int ZONA_MORTA = 150;
const unsigned long SEGURAR_PARA_DESLIGAR_MS = 3000;

BleGamepad gamepad("Roda de Palavras", "ESP32-C3", 100);
BleGamepadConfiguration config;
int centroX, centroY;

int mapearEixo(int leitura, int centro) {
  int desvio = leitura - centro;
  if (abs(desvio) < ZONA_MORTA) return 0;
  int alcance = min(centro, 4095 - centro);
  desvio = constrain(desvio, -alcance, alcance);
  return map(desvio, -alcance, alcance, -32767, 32767);
}

void desligar() {
  while (digitalRead(PIN_SW) == LOW) delay(10);  // espera soltar
  digitalWrite(PIN_VCC_JOY, LOW);
  gpio_pullup_en((gpio_num_t)PIN_SW);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_SW, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

void setup() {
  pinMode(PIN_SW, INPUT_PULLUP);
  pinMode(PIN_VCC_JOY, OUTPUT);
  digitalWrite(PIN_VCC_JOY, HIGH);
  while (digitalRead(PIN_SW) == LOW) delay(10);  // acordou pelo botão: espera soltar
  delay(100);

  centroX = analogRead(PIN_X);
  centroY = analogRead(PIN_Y);

  config.setAxesMin(-32767);
  config.setAxesMax(32767);
  config.setButtonCount(3);
  gamepad.begin(&config);
}

void loop() {
  static unsigned long inicioAperto = 0;
  static bool apertado = false;

  bool sw = digitalRead(PIN_SW) == LOW;
  if (sw && !apertado) {
    apertado = true;
    inicioAperto = millis();
  } else if (sw && millis() - inicioAperto >= SEGURAR_PARA_DESLIGAR_MS) {
    desligar();
  } else if (!sw && apertado) {
    apertado = false;
    if (gamepad.isConnected()) {
      gamepad.press(BUTTON_3);
      delay(30);
      gamepad.release(BUTTON_3);
    }
  }

  if (gamepad.isConnected()) {
    gamepad.setAxes(mapearEixo(analogRead(PIN_X), centroX),
                    mapearEixo(analogRead(PIN_Y), centroY), 0, 0, 0, 0);
  }
  delay(20);  // ~50 leituras/seg (também serve de debounce)
}

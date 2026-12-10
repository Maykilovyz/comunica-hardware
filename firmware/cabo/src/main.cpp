#include <Arduino.h>

/*
  Roda de Palavras - Joystick via CABO USB (Web Serial)
  Versão: Super Mini ESP32-C3
  -----------------------------------------------------------
  O ESP32-C3 manda o estado do joystick pela porta serial USB.
  O site lê esses dados com o script controle_serial.js, que
  transforma tudo num "gamepad" para o código que já existe.

  Formato de cada linha (50 por segundo):
    J,<x>,<y>,<sw>
    x e y: -1000 a 1000 (0 = centro)
    sw:    1 = apertado, 0 = solto

  Ligações:
    Joystick VRx -> GPIO0
    Joystick VRy -> GPIO1
    Joystick SW  -> GPIO6 (pull-up interno)
    Joystick VCC -> GPIO5 (ou 3V3)
    Joystick GND -> GND

  IMPORTANTE: mantenha o joystick SOLTO ao ligar a placa,
  pois o centro é calibrado automaticamente no boot.
*/

const int PIN_X = 0;
const int PIN_Y = 1;
const int PIN_SW = 6;  // era GPIO4 até 2026-10-29
const int PIN_VCC_JOY = 5;  // alimenta o joystick

const int ADC_MAX = 4095;
const int ZONA_MORTA = 150;
const unsigned long INTERVALO_ENVIO_MS = 20;  // ~50 envios/seg

int centroX = ADC_MAX / 2;
int centroY = ADC_MAX / 2;

void calibrarCentro() {
  const int amostras = 32;
  long somaX = 0;
  long somaY = 0;
  for (int i = 0; i < amostras; i++) {
    somaX += analogRead(PIN_X);
    somaY += analogRead(PIN_Y);
    delay(5);
  }
  centroX = somaX / amostras;
  centroY = somaY / amostras;
}

// Converte a leitura do ADC em -1000..1000, simétrico em torno do centro.
int mapearEixo(int leituraAdc, int centro) {
  int desvio = leituraAdc - centro;
  if (abs(desvio) < ZONA_MORTA) return 0;

  int alcance = min(centro, ADC_MAX - centro);
  if (alcance <= ZONA_MORTA) return 0;  // calibração inválida: evita deriva

  desvio = constrain(desvio, -alcance, alcance);
  return map(desvio, -alcance, alcance, -1000, 1000);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SW, INPUT_PULLUP);
  pinMode(PIN_VCC_JOY, OUTPUT);
  digitalWrite(PIN_VCC_JOY, HIGH);
  delay(100);  // joystick estabiliza
  analogReadResolution(12);
  calibrarCentro();
}

void loop() {
  static unsigned long ultimoEnvio = 0;
  unsigned long agora = millis();

  if (agora - ultimoEnvio >= INTERVALO_ENVIO_MS) {
    ultimoEnvio = agora;

    int x = mapearEixo(analogRead(PIN_X), centroX);
    int y = mapearEixo(analogRead(PIN_Y), centroY);
    int sw = digitalRead(PIN_SW) == LOW ? 1 : 0;

    Serial.printf("J,%d,%d,%d\n", x, y, sw);
  }
}

#include <Arduino.h>
#include <NimBLEDevice.h>
#include "esp_sleep.h"
#include "driver/gpio.h"

// Roda de Palavras - ESP32-C3 com bateria, para usar direto no navegador (Web Bluetooth)
// Não é gamepad: o sistema operacional NÃO pareia nem trata como controle.
// SW clique = botão | SW segurado 3 s = desliga | SW com a placa desligada = liga
// Ligue a placa com o joystick SOLTO (o centro é calibrado no boot)

#define SERVICE_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define CHAR_UUID    "6e400002-b5a3-f393-e0a9-e50e24dcca9e"

const int PIN_X = 0;
const int PIN_Y = 1;
const int PIN_SW = 4;
const int PIN_VCC_JOY = 5;

const int ZONA_MORTA = 150;
const unsigned long SEGURAR_PARA_DESLIGAR_MS = 3000;

NimBLECharacteristic *caracteristica;
bool conectado = false;
int centroX, centroY;

class CallbacksServidor : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *servidor, ble_gap_conn_desc *desc) {
    conectado = true;
    // intervalo de 7,5 a 15 ms: resposta rápida
    servidor->updateConnParams(desc->conn_handle, 6, 12, 0, 200);
  }
  void onDisconnect(NimBLEServer *servidor) {
    conectado = false;
    NimBLEDevice::startAdvertising();
  }
};

int mapearEixo(int leitura, int centro) {
  int desvio = leitura - centro;
  if (abs(desvio) < ZONA_MORTA) return 0;
  int alcance = min(centro, 4095 - centro);
  desvio = constrain(desvio, -alcance, alcance);
  return map(desvio, -alcance, alcance, -1000, 1000);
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

  NimBLEDevice::init("Roda de Palavras");
  NimBLEServer *servidor = NimBLEDevice::createServer();
  servidor->setCallbacks(new CallbacksServidor());
  NimBLEService *servico = servidor->createService(SERVICE_UUID);
  caracteristica = servico->createCharacteristic(CHAR_UUID, NIMBLE_PROPERTY::NOTIFY);
  servico->start();

  NimBLEAdvertising *anuncio = NimBLEDevice::getAdvertising();
  anuncio->addServiceUUID(SERVICE_UUID);
  anuncio->setScanResponse(true);
  anuncio->start();
}

void loop() {
  static unsigned long inicioAperto = 0;
  static bool apertado = false;
  static uint8_t ultimo[5] = {0};

  bool sw = digitalRead(PIN_SW) == LOW;
  if (sw && !apertado) {
    apertado = true;
    inicioAperto = millis();
  } else if (sw && millis() - inicioAperto >= SEGURAR_PARA_DESLIGAR_MS) {
    desligar();
  } else if (!sw && apertado) {
    apertado = false;
  }

  if (conectado) {
    int16_t x = mapearEixo(analogRead(PIN_X), centroX);
    int16_t y = mapearEixo(analogRead(PIN_Y), centroY);

    // pacote de 5 bytes: x (int16), y (int16), sw (0/1). Só envia quando muda.
    uint8_t pacote[5] = {(uint8_t)(x & 0xFF), (uint8_t)(x >> 8),
                         (uint8_t)(y & 0xFF), (uint8_t)(y >> 8), (uint8_t)sw};
    if (memcmp(pacote, ultimo, 5) != 0) {
      memcpy(ultimo, pacote, 5);
      caracteristica->setValue(pacote, 5);
      caracteristica->notify();
    }
  }
  delay(10);  // ~100 leituras/seg
}

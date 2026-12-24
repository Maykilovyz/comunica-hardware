#include <Arduino.h>
#include <BleGamepad.h>

/*
  Roda de Palavras - Joystick como Gamepad Bluetooth (BLE)
  Versão: Super Mini ESP32-C3 (sem botão CONFIRMAR)
  -----------------------------------------------------------
  O ESP32-C3 aparece para o computador como um GAMEPAD Bluetooth LE
  (BLE HID). O site já tem suporte nativo a Gamepad API e cuida da
  navegação circular da roda.

  Um botão físico (o SW do próprio joystick):
    - Botão FINALIZAR (GPIO4) -> finaliza a frase / "falar" (BUTTON_3)

  Ligações (Super Mini ESP32-C3):
    Joystick VRx -> GPIO0 (ADC1)
    Joystick VRy -> GPIO1 (ADC1)
    Joystick VCC -> 3V3
    Joystick GND -> GND
    Joystick SW  -> GPIO4 (pull-up interno, liga ao GND ao pressionar)

  Pinos evitados de propósito: GPIO2, GPIO8 e GPIO9 (strapping/boot;
  o GPIO9 é o botão BOOT e o GPIO8 é o LED da placa) e GPIO20/21 (UART).

  IMPORTANTE: mantenha o joystick SOLTO (no centro) ao ligar a placa,
  pois o ponto de repouso é calibrado automaticamente no boot.
*/

BleGamepadConfiguration configuracaoGamepad;
BleGamepad gamepad("Roda de Palavras", "ESP32-C3", 100);

const int PIN_X = 0;
const int PIN_Y = 1;
const int PIN_BTN_FINALIZAR = 4;

const int ADC_MAX = 4095;          // ADC de 12 bits
const int ZONA_MORTA = 150;        // ignora ruído perto do centro
const unsigned long DEBOUNCE_BTN_MS = 50;
const unsigned long INTERVALO_ENVIO_MS = 20;  // ~50 atualizações/seg
const unsigned long DURACAO_PULSO_MS = 30;    // duração do "clique" no gamepad

// Centro de repouso do joystick (calibrado no boot).
// O ADC do ESP32-C3 tem escala diferente do ESP32 clássico, então o
// valor de repouso NÃO é necessariamente 2048.
int centroX = ADC_MAX / 2;
int centroY = ADC_MAX / 2;

unsigned long ultimaLeituraFinalizar = 0;
int estadoFinalizarAnterior = HIGH;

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

// Converte a leitura do ADC em eixo de gamepad (-32767..32767),
// simétrico em torno do centro calibrado.
int mapearEixo(int leituraAdc, int centro) {
  int desvio = leituraAdc - centro;
  if (abs(desvio) < ZONA_MORTA) return 0;

  // Usa o menor lado como alcance, para o eixo ficar simétrico
  int alcance = min(centro, ADC_MAX - centro);
  if (alcance <= ZONA_MORTA) return 0; // calibração inválida: evita deriva

  desvio = constrain(desvio, -alcance, alcance);
  return map(desvio, -alcance, alcance, -32767, 32767);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_FINALIZAR, INPUT_PULLUP);
  analogReadResolution(12);

  calibrarCentro();
  Serial.printf("Centro calibrado: X=%d Y=%d\n", centroX, centroY);

  configuracaoGamepad.setAxesMin(-32767);
  configuracaoGamepad.setAxesMax(32767);
  configuracaoGamepad.setButtonCount(3); // 1 = selecionar (livre), 2 = reservado (voltar, usado pelo site), 3 = finalizar/falar
  configuracaoGamepad.setHatSwitchCount(0);

  gamepad.begin(&configuracaoGamepad);
}

// Lê um botão com debounce e dispara um pulso (press + release) no
// botão do gamepad quando detecta a borda de descida.
void lerBotaoEDispararPulso(int pino, unsigned long &ultimaLeitura,
                            int &estadoAnterior, uint8_t botaoGamepad) {
  int estadoAtual = digitalRead(pino);
  unsigned long agora = millis();

  if (estadoAtual == LOW && estadoAnterior == HIGH &&
      (agora - ultimaLeitura) > DEBOUNCE_BTN_MS) {
    gamepad.press(botaoGamepad);
    delay(DURACAO_PULSO_MS);
    gamepad.release(botaoGamepad);
    ultimaLeitura = agora;
  }
  estadoAnterior = estadoAtual;
}

void loop() {
  static unsigned long ultimoEnvio = 0;
  unsigned long agora = millis();

  if (!gamepad.isConnected()) {
    return; // aguarda pareamento Bluetooth
  }

  if (agora - ultimoEnvio >= INTERVALO_ENVIO_MS) {
    ultimoEnvio = agora;

    int x = mapearEixo(analogRead(PIN_X), centroX);
    int y = mapearEixo(analogRead(PIN_Y), centroY);

    // setAxes: (Left X, Left Y, Right X, Right Y, Left Trigger, Right Trigger)
    gamepad.setAxes(x, y, 0, 0, 0, 0);
  }

  lerBotaoEDispararPulso(PIN_BTN_FINALIZAR, ultimaLeituraFinalizar, estadoFinalizarAnterior, BUTTON_3);
}

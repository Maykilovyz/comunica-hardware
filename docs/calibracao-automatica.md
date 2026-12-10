# Como funciona a calibração automática do joystick

> Aviso: o código abaixo é uma versão **simplificada e didática** da lógica que foi gravada na placa. Os nomes e valores (como 250 e 3 s) são exemplos. O firmware real com essa lógica ainda não está neste repositório (veja o README).

## A ideia em uma frase
O joystick tem um "meio" que não é exatamente zero. A placa descobre esse meio sozinha e o ajusta com o tempo, então o cursor não anda sozinho.

## Visão geral do fluxo

1. **Leitura:** a placa lê o analógico (VRx no GPIO0, VRy no GPIO1) como um número de 0 a 4095.
2. **Descontar o centro:** ela subtrai o "centro" guardado e converte para a escala −1000 a 1000.
3. **Zona morta:** valores pequenos (menos de 150) viram 0.
4. **Envio:** a cada 20 ms ela manda pelo cabo a linha `J,x,y,sw` (SW = clique, no GPIO6).
5. **Site:** um servidor local passa essa linha para o navegador, que a trata como um gamepad.

## As três partes da calibração

### 1) Medir o centro ao ligar (só quando estável)
```cpp
// Exemplo simplificado
int centroX, centroY;

void calibrarCentro() {
  for (int tentativa = 0; tentativa < 30; tentativa++) {
    long somaX = 0, somaY = 0;
    int minX = 4095, maxX = 0;
    for (int i = 0; i < 64; i++) {
      int x = analogRead(PIN_X);
      somaX += x; somaY += analogRead(PIN_Y);
      minX = min(minX, x); maxX = max(maxX, x);
      delay(2);
    }
    centroX = somaX / 64; centroY = somaY / 64;
    if (maxX - minX < LIMITE_ESTAVEL) return;   // leitura calma: aceita
  }
}
```
- Faz a média de 64 leituras, que reduz ruído.
- Só aceita se a leitura variou pouco (analógico parado). Se estiver sendo mexido, tenta de novo, por um tempo limite.

### 2) Zona morta
```cpp
int aplicarZonaMorta(int v) {
  return (abs(v) < ZONA_MORTA) ? 0 : v;   // ZONA_MORTA = 150
}
```
Pequenas oscilações perto do meio não movem o cursor.

### 3) Recentro automático (a parte "inteligente")
```cpp
// Chamado a cada ciclo
if (abs(x) < FAIXA_RECENTRO && abs(y) < FAIXA_RECENTRO && !sw) {  // perto do meio, sem clique
  if (parado_ha_ms() > 3000) {            // quieto por ~3 s
    centroX += (leituraX - centroX) / 16; // anda um pouquinho para lá
    centroY += (leituraY - centroY) / 16;
  }
} else {
  reiniciarContadorDeParado();            // empurrou: zera
}
```
- **Só corrige perto do meio** (`FAIXA_RECENTRO`, valor pequeno). Empurrar para um lado ou segurar inclinado fica fora dessa faixa e nunca vira centro.
- **Devagar** (divide por 16): o centro não "pula", então o usuário não sente.
- **Nunca durante o clique.**

## Por que isso resolve o drift
- Antes: o centro era medido **uma vez**. Se saísse errado ou o analógico mudasse, o erro ficava para sempre.
- Agora: o centro nasce certo (leitura estável) e se mantém certo (recentro lento).

## Resultado medido
- Solto: `J,0,0,0` em todas as leituras, inclusive após 3 reinícios.
- Antes da correção: `J,-1000,784` (centro errado) e `J,0,218` a `J,0,249` (desvio pequeno).

## Limites
- Segurar levemente inclinado e muito parado por vários segundos pode ser tomado como centro; por isso a faixa de correção é pequena.
- O teste de "segurar 3 s" em cada direção foi feito com toques curtos, não segurando de fato.

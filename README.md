# Roda de Palavras: controle de joystick

Controle físico de joystick, feito com um ESP32-C3 Super Mini, para navegar no site **Roda de Palavras** (projeto Comunica), uma ferramenta de comunicação alternativa pensada para pessoas com paralisia cerebral.

O controle lê um joystick analógico e manda a posição e o clique para o computador pelo **cabo USB**. No navegador, um script transforma esses dados num "gamepad" virtual, então o site trata o controle como um controle de videogame comum.

> **Aviso: versão antiga do firmware.** Os arquivos deste repositório são versões de desenvolvimento. O firmware que está gravado hoje na placa tem duas melhorias que ainda **não** estão aqui:
>
> - **Autocentro:** o centro é medido só depois que a leitura estabiliza, e desvios pequenos são recentrados sozinhos após 3 s com o joystick solto (a lógica está explicada em [docs/calibracao-automatica.md](docs/calibracao-automatica.md)).
> - **Servidor local:** o site atual lê a placa por um pequeno servidor em Python (`servidor_controle.py`), não direto pelo Web Serial.
>
> Neste repositório o pino do clique (SW) já foi atualizado para o **GPIO6**, igual à placa. O firmware atual completo fica no computador do autor e será publicado depois.

O site Roda de Palavras em si não faz parte deste repositório: aqui está só o código do controle.

## Estrutura

| Pasta | O que tem |
|---|---|
| `firmware/cabo/` | Firmware principal (cabo USB). Manda `J,x,y,sw` a 115200 baud. |
| `firmware/teste-serial/` | Firmware de teste: mostra os valores crus do joystick no Monitor Serial. |
| `site/controle_serial.js` | Script que lê a porta serial (Web Serial) e simula um gamepad no navegador. |
| `site/teste_controle_cabo.html` | Página para testar o controle sem o site. |
| `docs/` | Explicação da calibração automática, com imagens do antes e depois do drift. |
| `experimentos/` | Tentativas com Bluetooth (gamepad BLE, Web Bluetooth e versão com bateria e desligamento). Foram abandonadas no Linux/Edge e ainda usam o **pino antigo** (SW no GPIO4). |

## Componentes

- ESP32-C3 Super Mini (com placa de expansão para bateria Li-ion, opcional)
- Joystick analógico genérico de 5 pinos (VRx, VRy, SW, VCC, GND)
- Cabo USB-C
- Carcaça impressa em PLA

## Ligações

| Joystick | ESP32-C3 | Observação |
|---|---|---|
| VRx | GPIO0 | ADC1 |
| VRy | GPIO1 | ADC1 |
| SW | GPIO6 | pull-up interno; liga ao GND quando apertado |
| VCC | GPIO5 | o pino alimenta o joystick (pode ser 3V3) |
| GND | GND | |

Pontos de atenção:

- No ESP32-C3, os eixos só podem usar **GPIO0 a GPIO4** (são os pinos com ADC).
- Evite **GPIO2, GPIO8 e GPIO9** (pinos de boot; o GPIO9 é o botão BOOT e o GPIO8 é o LED) e **GPIO20/21** (UART).
- O joystick é alimentado com **3,3 V**. Não ligue o VCC do joystick em 5 V, porque a leitura passaria do limite do ADC.

## Protocolo

A placa manda 50 linhas por segundo:

```
J,<x>,<y>,<sw>
```

- `x` e `y`: de -1000 a 1000 (0 = centro)
- `sw`: 1 = apertado, 0 = solto

Exemplo: joystick empurrado todo para a direita e sem clique: `J,1000,0,0`.

## Como gravar (PlatformIO)

1. Instale o VS Code com a extensão **PlatformIO IDE**.
2. Abra a pasta `firmware/cabo/` no VS Code.
3. Ligue a placa pelo cabo USB. No Linux, o usuário precisa estar no grupo `dialout`:
   ```bash
   sudo usermod -aG dialout $USER   # depois saia e entre de novo na sessão
   ```
4. Clique em **Upload** (seta na barra de baixo) ou rode:
   ```bash
   pio run -t upload
   ```
5. Para conferir, abra o Monitor Serial (115200 baud). Com o joystick solto deve aparecer `J,0,0,0`.

Antes de gravar, feche qualquer programa que esteja usando a porta (Monitor Serial, servidor do site ou aba do navegador conectada), senão o upload falha com "porta ocupada".

## Calibração

- **Ligue a placa com o joystick solto.** O centro é medido no boot (média de 32 leituras).
- Uma **zona morta** de 150 (numa escala de 0 a 4095) ignora o ruído perto do centro.
- A versão gravada hoje na placa também recentra sozinha (autocentro). Detalhes e resultados medidos em [docs/calibracao-automatica.md](docs/calibracao-automatica.md).

## Testar no navegador

1. Grave o firmware e deixe a placa ligada no cabo.
2. Abra `site/teste_controle_cabo.html` no **Chrome ou Edge** (Web Serial só funciona nesses navegadores, em `https://`, `localhost` ou arquivo local).
3. Clique em **Conectar controle (USB)** e escolha a porta da placa (no Linux, `ttyACM0`).
4. Mexa o joystick: a bolinha acompanha, e o clique acende os botões 10 e 11.

Para usar num site, inclua o script e um botão com o id `btnConectarControle`:

```html
<button id="btnConectarControle">Conectar controle</button>
<script src="controle_serial.js"></script>
```

Depois disso, `navigator.getGamepads()` passa a devolver o controle.

## Limitações conhecidas

- Bluetooth ainda está em desenvolvimento; a versão que funciona é a de cabo.
- A navegação do site com o controle ainda está sendo aperfeiçoada.
- Testes com usuários aguardam aprovação do comitê de ética.

# Comunica Hardware

Desenvolvimento do hardware do **Comunica**, um app de Comunicação Alternativa e Aumentativa (CAA) para pessoas com paralisia cerebral e outras deficiências motoras. Aqui ficam o controle de joystick, o Comunica light, que roda em um console portátil, e o software que conversa com eles.

**[Ver o controle em 3D](https://maykilovyz.github.io/comunica-hardware/controle-3d/)** · **[Abrir a interface](https://maykilovyz.github.io/comunica-hardware/)**

[![Controle do Comunica em vista explodida: carcaça, bateria, placa de expansão, ESP32-C3 e as peças do joystick](docs/controle-aberto.png)](https://maykilovyz.github.io/comunica-hardware/controle-3d/)

## Hardware

| Pasta | O que é | Situação |
|---|---|---|
| [`controle/`](controle/) | Joystick USB com ESP32-C3: firmware, ligações, calibração e testes | funcionando pelo cabo |
| [`controle-3d/`](controle-3d/) | Visualizador 3D do controle, com vista explodida e ficha das peças | pronto |
| [`historico/light-raspberry/docs/`](historico/light-raspberry/docs/HARDWARE.md) | Estudo do mini computador: placas, componentes e simulações | guardado |

## Software que roda com ele

| Pasta | O que é | Situação |
|---|---|---|
| [`app-light/`](app-light/) | **Comunica light, o principal:** roda sozinho no console portátil SF3000, com versão adulta e infantil | funcionando no console |
| [`app-com-controle/`](app-com-controle/) | App completo com o joystick integrado, em servidor local | funcionando |
| [`interface/`](interface/) | Protótipo da nova interface, com perfis Sênior e Júnior | em desenvolvimento |
| [`historico/light-raspberry/`](historico/light-raspberry/) | A versão light para Raspberry Pi, com voz offline | guardada, pode ser retomada |
| [`historico/primeira-versao/`](historico/primeira-versao/) | A primeira versão da roda de palavras (24/09/2026) | só consulta |

## Por onde começar

1. Monte o joystick e grave o firmware, seguindo [`controle/`](controle/).
2. Ligue a placa no USB, com o joystick solto, e rode:

   ```sh
   cd app-com-controle
   python3 servidor_controle.py
   ```

3. Abra http://localhost:8000 no Edge ou no Chrome.

**No console SF3000**, o Comunica roda sozinho, sem computador. Veja o [manual de uso](app-light/docs/MANUAL.md) e [como instalar](app-light/README.md#instalar-no-cartão).

Sem o controle, dá para ver a interface pelo link acima ou rodando `python3 -m http.server 8000` dentro de `interface/`.

## Créditos

O Comunica nasceu no [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), de **claradeaquinno, Felipe Braga e Tayssa Beatriz**. O app, as figuras e a identidade visual vêm de lá. As pastas `app-com-controle/` e `historico/` são cópias desse app com as adaptações descritas no README de cada uma.

A nova interface, o controle e o visualizador 3D são de [Mayke Wendrell](https://github.com/Maykilovyz).

## Direitos de uso

**Este projeto é público para consulta, mas não é de código aberto.** O que é meu aqui (`controle/`, `controle-3d/`, o código de `interface/` e de `app-light/` e as adaptações que fiz nas outras pastas) tem [todos os direitos reservados](LICENSE). Para copiar, fabricar ou usar em outro projeto, [fale comigo](https://github.com/Maykilovyz) antes.

**O que é de outras pessoas continua sendo delas:**

- O app original em `app-com-controle/` e `historico/`, e as figuras e a identidade visual do Comunica (inclusive em `interface/img/` e em `app-light/`), são da equipe do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA). Para reutilizar, fale com ela.
- Em `app-light/`, os símbolos são do Google e da Microsoft, e as letras têm licença própria. A lista está no [README da pasta](app-light/README.md#direitos-de-uso).
- O MediaPipe, em `app-com-controle/mediapipe/`, é do Google e segue a licença própria dele.

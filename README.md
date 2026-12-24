# Comunica Hardware

O **Comunica** ajuda pessoas com paralisia cerebral e outras deficiências motoras a se comunicar. A pessoa escolhe palavras com um joystick, monta uma frase, e o aparelho fala em voz alta. O nome técnico disso é Comunicação Aumentativa e Alternativa (CAA).

Este repositório reúne os **aparelhos** do projeto e os **programas** que rodam neles.

![Comunica light: à esquerda, a versão adulta, com fundo escuro e letra grande; à direita, a infantil, com figuras 3D e o mascote Guri](app-light/docs/imagens/capa.png)

## Comece por aqui

| Quero… | Abra |
|---|---|
| saber o que já foi feito, por quê e o que falta | [Andamento do projeto](docs/ANDAMENTO.md) |
| entender uma palavra técnica | [Glossário](docs/GLOSSARIO.md) |
| usar o Comunica light ou ajudar alguém a usar | [Manual de uso](app-light/docs/MANUAL.md) |
| abrir as páginas que funcionam no navegador | [Páginas no ar](#páginas-no-ar) |

## Páginas no ar

Funcionam no computador e no celular, sem instalar nada.

| Página | O que é |
|---|---|
| [Protótipo da interface](https://maykilovyz.github.io/comunica-hardware/) | A nova interface, para experimentar |
| [Controle em 3D](https://maykilovyz.github.io/comunica-hardware/controle-3d/) | As peças do joystick, por dentro |
| [App com controle](https://maykilovyz.github.io/comunica-hardware/app-com-controle/) | O app completo. Para usar o joystick, abra no Chrome ou no Edge do computador e clique em **Conectar controle (USB)** |
| [Light do Raspberry Pi](https://maykilovyz.github.io/comunica-hardware/historico/light-raspberry/) | Versão guardada |
| [Primeira roda de palavras](https://maykilovyz.github.io/comunica-hardware/historico/primeira-versao/) | Versão guardada, de 24/09/2026 |

O Comunica light não abre no navegador, porque é um programa do console. Veja as telas no [manual](app-light/docs/MANUAL.md).

## Os dois aparelhos

O projeto tem dois aparelhos, e um não depende do outro.

### 1. Comunica light, o principal

Um console portátil SF3000 que liga direto no Comunica. Não precisa de computador nem de internet para usar.

- **Situação:** funcionando no console, com o visual aprovado.
- **Feito com:** um programa em C, no padrão libretro, e vozes gravadas antes.
- **Pasta:** [`app-light/`](app-light/)

A versão 0.4.0 no console, em 24/12/2026:

| Ao ligar | Meu Guri, na última fase |
|---|---|
| ![Console SF3000 sobre o teclado de um notebook, com a abertura do Comunica: o logo e o mascote Guri de coroa e capa](app-light/docs/imagens/console-abertura.jpg) | ![Console SF3000 com a tela Meu Guri: Guri Supremo, fase 10 de 10, 21 frases e 50 desafios](app-light/docs/imagens/console-meu-guri.jpg) |

### 2. Controle de joystick

Um joystick montado para o projeto, que controla o app Comunica em um computador. Só precisa de internet para as sugestões do Gemini e o rastreamento ocular.

- **Situação:** funcionando pelo cabo USB. O Bluetooth está em desenvolvimento.
- **Feito com:** placa ESP32-C3 com firmware em C++, servidor em Python e site em JavaScript.
- **Pastas:** [`controle/`](controle/), [`controle-3d/`](controle-3d/) e [`app-com-controle/`](app-com-controle/)

[![Controle em vista explodida: carcaça, bateria, placa de expansão, ESP32-C3 e as peças do joystick](docs/controle-aberto.png)](https://maykilovyz.github.io/comunica-hardware/controle-3d/)

### Como as partes se ligam

```mermaid
flowchart TB
  subgraph light["Comunica light"]
    direction TB
    A1["Joystick do console"] --> A2["Programa em C"] --> A3["Tela e voz gravada"]
  end
  subgraph pc["Controle de joystick"]
    direction TB
    B1["Joystick"] --> B2["Placa ESP32-C3"] -->|cabo USB| B3["Servidor em Python"] --> B4["Site no navegador"]
  end
```

- **No Comunica light**, tudo acontece dentro do console: o programa lê o joystick, desenha a tela e toca as falas gravadas.
- **No controle de joystick**, a placa lê o movimento e manda pelo cabo USB. No computador, o servidor repassa para o site, que mostra as palavras e fala a frase.

## Pastas

| Pasta | O que tem |
|---|---|
| [`app-light/`](app-light/) | O Comunica light, com versão adulta e infantil. **Funcionando no console** |
| [`controle/`](controle/) | O joystick com ESP32-C3: firmware, ligações, calibração e testes. **Funcionando pelo cabo** |
| [`controle-3d/`](controle-3d/) | Modelo 3D do controle, com vista explodida e ficha das peças. **Pronto** |
| [`app-com-controle/`](app-com-controle/) | App completo no computador, com o joystick integrado. **Funcionando** |
| [`interface/`](interface/) | Protótipo de uma nova interface para o app, com perfis Sênior e Júnior. **Em desenvolvimento** |
| [`historico/`](historico/) | O light do Raspberry Pi e a primeira roda de palavras. **Guardado** |
| [`docs/`](docs/) | Andamento do projeto e glossário |
| [`site/`](site/) | O que monta as [páginas no ar](#páginas-no-ar) |

## Como acompanhar o desenvolvimento

- **O resumo de cada etapa** está no [Andamento](docs/ANDAMENTO.md), em linguagem simples e com o detalhe técnico logo abaixo.
- **O que mudou em cada versão** está nos CHANGELOGs do [Comunica light](app-light/CHANGELOG.md) e da [interface](interface/CHANGELOG.md).
- **Cada alteração, uma por uma,** está na [lista de commits](https://github.com/Maykilovyz/comunica-hardware/commits/main). A primeira palavra diz o tipo:

  | Começa com | Quer dizer |
  |---|---|
  | `feat` | função nova |
  | `fix` | correção de erro |
  | `style` | mudança só de aparência |
  | `refactor` | reorganização, sem mudar o que o programa faz |
  | `test` | testes |
  | `docs` | documentação |
  | `chore` | manutenção do projeto |

- **Dúvida, sugestão ou erro?** Abra uma [issue](https://github.com/Maykilovyz/comunica-hardware/issues), que é uma conversa pública dentro do repositório.

## Experimentar no computador

**App com o controle.** Funciona com ou sem o joystick ligado. Se for usar, ligue no USB com ele solto:

```sh
cd app-com-controle
python3 servidor_controle.py
```

Abra http://localhost:8000 no Edge ou no Chrome. Para montar o joystick e gravar o firmware, siga [`controle/`](controle/).

**Protótipo da interface.** Abra o [link](https://maykilovyz.github.io/comunica-hardware/) ou rode `python3 -m http.server 8000` dentro de `interface/`.

**Comunica light.** Veja [como instalar no cartão](app-light/README.md#instalar-no-cartão) ou [como simular no computador](app-light/README.md#experimentar-no-computador).

## Créditos

O Comunica nasceu no [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), de **claradeaquinno, Felipe Braga e Tayssa Beatriz**. O app, as figuras e a identidade visual vêm de lá. As pastas `app-com-controle/` e `historico/` são cópias desse app com as adaptações descritas no README de cada uma.

O Comunica light, a nova interface, o controle e o visualizador 3D são de [Mayke Wendrell](https://github.com/Maykilovyz).

## Direitos de uso

**Este projeto é público para consulta, mas não é de código aberto.** O que é meu aqui (`controle/`, `controle-3d/`, o código de `interface/` e de `app-light/` e as adaptações que fiz nas outras pastas) tem [todos os direitos reservados](LICENSE). Para copiar, fabricar ou usar em outro projeto, [fale comigo](https://github.com/Maykilovyz) antes.

**O que é de outras pessoas continua sendo delas:**

- O app original em `app-com-controle/` e `historico/`, e as figuras e a identidade visual do Comunica (inclusive em `interface/img/` e em `app-light/`), são da equipe do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA). Para reutilizar, fale com ela.
- Em `app-light/`, os símbolos são do Google e da Microsoft, e as letras têm licença própria. A lista está no [README da pasta](app-light/README.md#direitos-de-uso).
- O MediaPipe, em `app-com-controle/mediapipe/`, é do Google e segue a licença própria dele.

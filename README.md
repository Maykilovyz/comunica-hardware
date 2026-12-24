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
| ver o controle por dentro, em 3D | [Visualizador 3D](https://maykilovyz.github.io/comunica-hardware/controle-3d/) |
| experimentar a nova interface no navegador | [Protótipo da interface](https://maykilovyz.github.io/comunica-hardware/) |

## Os dois aparelhos

O projeto tem dois aparelhos, e um não depende do outro.

| | Comunica light (o principal) | Controle de joystick |
|---|---|---|
| **O que é** | Um console portátil SF3000 que liga direto no Comunica | Um joystick montado para o projeto, ligado a um computador |
| **Precisa de computador?** | Não | Sim |
| **Precisa de internet?** | Não | Só para as sugestões do Gemini e o rastreamento ocular |
| **Feito com** | Programa em C, no padrão libretro | Placa ESP32-C3 com firmware em C++, servidor em Python e site em JavaScript |
| **Situação** | Funcionando no console, com o visual aprovado | Funcionando pelo cabo USB |
| **Pastas** | [`app-light/`](app-light/) | [`controle/`](controle/), [`controle-3d/`](controle-3d/) e [`app-com-controle/`](app-com-controle/) |

[![Controle em vista explodida: carcaça, bateria, placa de expansão, ESP32-C3 e as peças do joystick](docs/controle-aberto.png)](https://maykilovyz.github.io/comunica-hardware/controle-3d/)

### Como as partes se ligam

```mermaid
flowchart TB
  subgraph light["Comunica light: tudo dentro do console SF3000"]
    direction LR
    A1["Joystick do console"] --> A2["Programa em C<br/>app-light"] --> A3["Tela e voz gravada"]
  end
  subgraph pc["Controle de joystick: ligado ao computador"]
    direction LR
    B1["Joystick"] --> B2["Placa ESP32-C3<br/>controle"] -->|cabo USB| B3["Servidor em Python<br/>app-com-controle"] --> B4["Site no navegador<br/>app-com-controle"]
  end
  light ~~~ pc
```

- **No Comunica light**, o programa lê o joystick do próprio console, desenha a tela e toca as falas gravadas.
- **No controle de joystick**, a placa lê o movimento e manda pelo cabo. O servidor repassa para o site, que mostra as palavras e fala a frase.

## Pastas

| Pasta | O que tem | Situação |
|---|---|---|
| [`app-light/`](app-light/) | Comunica light, o programa do console SF3000, com versão adulta e infantil | funcionando no console |
| [`controle/`](controle/) | Joystick USB com ESP32-C3: firmware, ligações, calibração e testes | funcionando pelo cabo |
| [`controle-3d/`](controle-3d/) | Modelo 3D do controle, com vista explodida e ficha das peças | pronto |
| [`app-com-controle/`](app-com-controle/) | App completo no computador, com o joystick integrado | funcionando |
| [`interface/`](interface/) | Protótipo de uma nova interface para o app, com perfis Sênior e Júnior | em desenvolvimento |
| [`historico/`](historico/) | Versões guardadas: o light do Raspberry Pi e a primeira roda de palavras | guardado |
| [`docs/`](docs/) | Andamento do projeto e glossário | atualizado a cada entrega |

## Como acompanhar o desenvolvimento

- **O resumo de cada etapa** está no [Andamento](docs/ANDAMENTO.md), em linguagem simples e com o detalhe técnico ao lado.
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

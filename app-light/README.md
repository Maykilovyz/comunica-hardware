# Comunica light

A versão leve e principal do Comunica: um programa reescrito em C para o console portátil Data Frog SF3000. O console liga, abre só o Comunica, e a pessoa monta frases com o joystick e um botão. Não usa navegador nem internet.

![Versão adulta, com fundo escuro e letra grande, ao lado da versão infantil, com figuras 3D e o mascote Guri](docs/imagens/capa.png)

- **Situação:** versão 0.4.0 funcionando no console, aprovada em 24/12/2026.
- **Medido no aparelho (versão 0.2.0):** abre sozinho 5 segundos depois de ligar e roda na velocidade certa (300 quadros em 5,03 s), com todos os botões respondendo.
- **Feito com:** C, no padrão [libretro](../docs/GLOSSARIO.md#o-console-e-o-comunica-light), para processador MIPS. Vozes geradas com o Piper.
- **Precisa de:** um console SF3000 e um cartão de memória. O computador só é usado para instalar, e o [controle de joystick](../controle/) não faz parte deste aparelho.

| Quero… | Leia |
|---|---|
| usar o Comunica ou ajudar alguém a usar | [Manual de uso](docs/MANUAL.md) |
| entender as cores, os símbolos e a acessibilidade | [Guia de design](docs/DESIGN.md) |
| saber como o programa funciona por dentro | [Como funciona](docs/COMO-FUNCIONA.md) |
| compilar, testar ou trocar palavras em outro computador | [Preparar o computador](docs/PREPARAR-O-COMPUTADOR.md) |
| ver por que ele é assim, com os números comparados | [Estudo de esforço](docs/ESTUDO-ESFORCO.md) |
| ver o que mudou em cada versão | [CHANGELOG](CHANGELOG.md) |
| entender uma palavra técnica | [Glossário](../docs/GLOSSARIO.md) |

## Funcionando no console

Fotos da versão infantil 0.4.0 no SF3000, em 24/12/2026.

| Ao ligar | Meu Guri, na última fase |
|---|---|
| ![Console SF3000 sobre o teclado de um notebook, com a abertura do Comunica: o logo e o mascote Guri de coroa e capa](docs/imagens/console-abertura.jpg) | ![Console SF3000 com a tela Meu Guri: Guri Supremo, fase 10 de 10, 21 frases e 50 desafios](docs/imagens/console-meu-guri.jpg) |

## O que tem

- **Duas versões, adulta e infantil**, com palavras, voz, visual e ajustes próprios. A troca fica em **Menu → Trocar versão**, e nada de uma aparece na outra.
- **Quatro jeitos de escolher palavras:** Roda de 8, Roda de 4 (sem diagonais), Prancha e Carrossel.
- **Respostas na hora e frases rápidas:** "Sim" sai com dois gestos, e as frases que a pessoa mais usa ficam a três gestos.
- **Chamar alguém** com uma campainha.
- **Voz natural, sem internet:** 19.688 falas gravadas. "Eu" + "Quero" + "Banheiro" sai como "Eu quero ir ao banheiro."
- **Frase grande na tela** enquanto fala, para quem ouve também ler. Empurrar o joystick repete.
- **Frases** prontas e guardadas, **Escrever** letra por letra com sugestões, **Desafio** e, no infantil, o **Guri**, que cresce em 10 fases.
- **Para dificuldade motora:**
  - segurar o joystick ou o botão não repete;
  - pausa ajustável entre toques;
  - varredura automática, para usar com um botão só;
  - leitura em voz alta ao passar.

## Controles

| Controle | O que faz |
|---|---|
| Joystick esquerdo ou setas | Aponta |
| A, B, X, Y, START ou joystick direito | Confirma |

Os outros botões não fazem nada. Em consoles dessa família, o joystick direito é ligado nos mesmos contatos de A/B/X/Y, por isso ele confirma.

## Instalar no cartão

O cartão precisa ter o sistema do console, copiado do **seu** cartão original. Esse sistema é do fabricante e **não está neste repositório**.

> **Nunca use o cartão original.** Trabalhe em uma cópia. O instalador recusa cartões cheios de jogos, para evitar esse engano.

```sh
python3 ferramentas/instalar.py /run/media/$USER/NOME-DO-CARTAO
```

Ele troca 4 arquivos do sistema, guarda os originais em `comunica/original/` e relê tudo para conferir. Os jogos não são apagados, só deixam de aparecer no menu. As palavras, frases e ajustes da pessoa continuam no cartão quando você atualiza.

Para o cartão voltar a ser como antes:

```sh
python3 ferramentas/instalar.py /run/media/$USER/NOME-DO-CARTAO --desfazer
```

## Experimentar no computador

Abre uma janela com som. Setas e Enter, ou um controle USB:

```sh
~/Projetos/sf3000/.venv/bin/python testes/simulador.py            # --do-zero volta a perguntar quem vai usar
```

Antes é preciso [preparar o computador](docs/PREPARAR-O-COMPUTADOR.md) e gravar as vozes, que não ficam no repositório por serem grandes (244 MB).

## Pastas

| Pasta | O que tem |
|---|---|
| `src/` | O programa, em C |
| `dados/` | Palavras das duas versões, desenhos próprios e `recursos.bin` (letras e símbolos prontos) |
| `ferramentas/` | Gera letras, símbolos, vozes e imagens, e instala no cartão |
| `testes/` | 101 testes automáticos, medidores de esforço e de velocidade, teste do instalador e simulador |
| `docs/` | Manual, design, estudo de esforço, funcionamento e preparo do computador |

## Direitos de uso

As palavras, o logo, o Guri e a identidade visual são da equipe do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA). O programa, as ferramentas e a documentação desta pasta têm todos os direitos reservados. Veja [Direitos de uso](../README.md#direitos-de-uso) no README principal.

O que é de terceiros segue a licença de cada um. Os avisos estão em [`dados/LICENCAS.txt`](dados/LICENCAS.txt).

| Material | Origem | Licença |
|---|---|---|
| Símbolos do adulto e dos botões | [Material Symbols](https://github.com/google/material-design-icons), do Google | Apache 2.0 |
| Figuras do infantil | [Fluent Emoji](https://github.com/microsoft/fluentui-emoji), da Microsoft | MIT |
| Letra do adulto | [Atkinson Hyperlegible Next](https://github.com/googlefonts/atkinson-hyperlegible-next) | OFL |
| Letra do infantil | [Baloo 2](https://github.com/EkType/Baloo2) | OFL |
| Voz (não está no repositório) | [Piper](https://github.com/OHF-Voice/piper1-gpl), modelo `pt_BR-faber-medium` | dados da voz em CC0 |
| Dicionário (não está no repositório) | [FrequencyWords](https://github.com/hermitdave/FrequencyWords) | CC BY-SA 4.0 |

A versão light anterior, feita para o Raspberry Pi, está guardada em [`historico/light-raspberry/`](../historico/light-raspberry/). As figuras do Guri e a fala dele na abertura vêm de lá.

As notas de hardware de consoles parecidos vieram do [TreeFrogUI](https://github.com/tzubertowski/TreeFrogUI) e do [X7 Game](https://github.com/MarsInsanity/X7Game). Nenhum código deles foi copiado.

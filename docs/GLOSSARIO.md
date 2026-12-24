# Glossário

As palavras técnicas do projeto em linguagem simples. A última coluna diz onde cada uma aparece aqui.

- [Comunicação e acessibilidade](#comunicação-e-acessibilidade)
- [O console e o Comunica light](#o-console-e-o-comunica-light)
- [Voz](#voz)
- [O controle de joystick](#o-controle-de-joystick)
- [O app no computador](#o-app-no-computador)
- [GitHub e versões](#github-e-versões)

## Comunicação e acessibilidade

| Termo | O que quer dizer | No projeto |
|---|---|---|
| **CAA** | Comunicação Aumentativa e Alternativa: recursos que ajudam ou substituem a fala, como figuras, pranchas e aparelhos com voz | É o que o Comunica faz |
| **Prancha** | Grade com palavras ou figuras para a pessoa apontar | Um dos jeitos de escolher palavras |
| **Roda de palavras** | Palavras em círculo. A direção do joystick escolhe a palavra. No app original, chama-se teclado circular | Roda de 8 e Roda de 4 no light |
| **Carrossel** | Uma palavra grande por vez, que passa para os lados | Um dos jeitos de escolher palavras |
| **Varredura** | O aparelho destaca um grupo de cada vez, sozinho. A pessoa só aperta um botão na hora certa | Para quem consegue usar um botão só |
| **Acionador** | Botão grande ou sensor adaptado, usado junto com a varredura | Protótipo da interface |
| **Adulto e Infantil** | As duas versões do Comunica light | No app e no protótipo, chamam-se **Sênior** e **Júnior** |
| **Contraste (7:1, 4,5:1)** | O quanto a letra se destaca do fundo. Quanto maior o número, mais fácil de ler | Conferido nos testes |
| **Alvo de toque** | O tamanho da área que aceita o toque | 44 px ou mais no protótipo |

## O console e o Comunica light

| Termo | O que quer dizer | No projeto |
|---|---|---|
| **SF3000** | Console portátil de jogos da Data Frog, com tela, joysticks e som | O aparelho do Comunica light |
| **C** | Linguagem de programação que gera programas leves e rápidos | Linguagem do Comunica light |
| **Emulador** | Programa que imita outro aparelho | O console usa um para cada videogame. Nos testes, outro imita o processador do console |
| **libretro** | Padrão aberto que define como um emulador recebe botões e devolve imagem e som | O Comunica light segue esse padrão, e por isso o console aceita abri-lo |
| **Core** (arquivo `.so`) | Cada emulador no padrão libretro, em um arquivo só | O Comunica light é um core |
| **Compilar** | Transformar o código em um programa que o aparelho executa | Comando `make` |
| **Toolchain** | Conjunto de ferramentas que compila, no computador, um programa para outro aparelho | Gera o programa para o console |
| **MIPS** | Tipo de processador, diferente do que há em computadores comuns | O processador do console |
| **Memória (RAM)** | Espaço de trabalho do aparelho enquanto ele está ligado | O console tem 173 MB. Um celular comum tem milhares |
| **Quadro** | Cada imagem mostrada na tela. O console mostra 60 por segundo | Usado para medir a velocidade |
| **Ponto flutuante** | Conta com números quebrados | O programa evita, porque há relato de erro em consoles parecidos |
| **Raspberry Pi** | Mini computador em uma placa pequena | A versão light anterior, guardada |

## Voz

| Termo | O que quer dizer | No projeto |
|---|---|---|
| **Síntese de voz (TTS)** | Transformar texto em fala | Como as falas foram feitas |
| **Piper** | Programa livre de síntese de voz que funciona sem internet | Gerou as 16.619 falas do light |
| **Vocoder** | Ferramenta que muda o tom e o timbre de uma voz | O WORLD transformou a voz adulta em voz de criança |
| **Reconhecedor de fala** | O contrário da síntese: ouve e escreve | Conferiu se as falas gravadas dão para entender |

## O controle de joystick

| Termo | O que quer dizer | No projeto |
|---|---|---|
| **ESP32-C3** | Placa pequena e barata com um processador simples (microcontrolador) | O cérebro do controle |
| **Firmware** | O programa gravado dentro da placa | [`controle/firmware/cabo/`](../controle/firmware/cabo/) |
| **PlatformIO** | Ferramenta para compilar e gravar o firmware | Funciona dentro do VS Code |
| **GPIO** | Pinos da placa em que se ligam as peças | O joystick usa os pinos 0, 1, 5 e 6 |
| **ADC** | Parte da placa que transforma um sinal elétrico em número | Lê a posição do joystick, de 0 a 4095 |
| **Eixos VRx e VRy** | A posição do joystick para os lados e para cima ou para baixo | Viram números de −1000 a 1000 |
| **SW** | O botão que existe dentro do joystick, ao apertá-lo | Confirma a escolha |
| **Drift** | Quando o joystick solto parece estar empurrado | Corrigido em 10/12/2026 |
| **Zona morta** | Área perto do meio em que o movimento é ignorado | Evita que o ruído da leitura mexa na tela |
| **Autocentro** | A placa mede e corrige sozinha o meio do joystick | Ninguém calibra à mão |
| **Porta serial e baud** | Caminho por onde a placa manda texto pelo USB, e a velocidade dele | 115200 baud, 50 linhas por segundo |
| **Vista explodida** | Desenho com as peças afastadas, para ver a montagem | [Visualizador 3D](https://maykilovyz.github.io/comunica-hardware/controle-3d/) |

## O app no computador

| Termo | O que quer dizer | No projeto |
|---|---|---|
| **Servidor local** | Programa que entrega o site no próprio computador, sem internet | `servidor_controle.py` |
| **localhost:8000** | O endereço do servidor local no navegador | Onde o app abre |
| **Gamepad virtual** | Um controle de videogame "de mentira" que o site enxerga | Como o joystick conversa com o site |
| **Server-Sent Events** | Jeito de o servidor mandar dados para a página o tempo todo | Leva a posição do joystick |
| **Web Serial** | Função do Chrome e do Edge para ler o USB direto | Caminho reserva, sem o servidor |
| **Rastreamento ocular** | Controlar a tela com o olhar, pela câmera | Só no app com controle |

## GitHub e versões

| Termo | O que quer dizer |
|---|---|
| **Repositório** | A pasta do projeto no GitHub, com todo o histórico |
| **README** | A página de apresentação de cada pasta |
| **Commit** | Uma alteração salva, com data, autor e descrição |
| **Branch** | Uma cópia de trabalho, para mexer sem afetar a principal |
| **main** | A versão principal, a que aparece na página inicial |
| **Pull request (PR)** | Pedido para juntar uma branch na principal. Mostra tudo o que mudou |
| **Issue** | Conversa pública sobre uma dúvida, um erro ou uma ideia |
| **CHANGELOG** | Lista do que mudou em cada versão |
| **Versão 0.3.0** | O número do meio sobe quando há novidade, e o último, quando há correção. Começar com 0 indica que ainda está em desenvolvimento |
| **Protótipo** | Versão para experimentar ideias, ainda não definitiva |

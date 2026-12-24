# Andamento do projeto

O que já foi feito, por quê, e o que ainda falta. Cada etapa tem um resumo em linguagem simples e, logo abaixo, o detalhe técnico. As palavras técnicas estão explicadas no [glossário](GLOSSARIO.md).

*Atualizado em 24/12/2026.*

- [Onde o projeto está](#onde-o-projeto-está)
- [Linha do tempo](#linha-do-tempo)
- [Escolhas e motivos](#escolhas-e-motivos)
- [Números medidos](#números-medidos)
- [Decisões em aberto](#decisões-em-aberto)

## Onde o projeto está

**[Comunica light](../app-light/)**

- Hoje: a versão 0.4.0 funciona no console SF3000 e foi aprovada. Ela exige cerca de metade dos gestos da anterior para falar.
- Falta: medir a velocidade da 0.4.0 no aparelho e conferir a lista de falas do dia a dia com pessoas que usam CAA.

**[Controle de joystick](../controle/)**

- Hoje: funcionando pelo cabo USB.
- Falta: Bluetooth, para usar sem fio.

**[App com controle](../app-com-controle/)**

- Hoje: funcionando no computador.
- Falta: aperfeiçoar a navegação só com o joystick e um botão.

**[Protótipo da interface](../interface/)**

- Hoje: versão 0.13.1.
- Falta: decidir os [pontos em aberto](#decisões-em-aberto).

**[Light do Raspberry Pi](../historico/light-raspberry/)**

- Hoje: guardado. Só foi testado em computador, nunca na placa.
- Falta: nada por enquanto. Pode ser retomado.

**Testes com usuários:** aguardam a aprovação do comitê de ética.

## Linha do tempo

Da etapa mais recente para a mais antiga.

### 24/12/2026: Comunica light pede menos esforço (0.4.0)

**Em poucas palavras.** Dizer uma frase comum caiu de 12 gestos para 5 ou 6. "Sim" e "Não" são falados na hora. Uma página de frases rápidas aprende o que a pessoa mais diz. Um sininho chama quem está em outro cômodo. Entraram palavras do dia a dia que faltavam, como "Bom dia", "Não entendi" e "Pode me ajudar?".

**Detalhe técnico.** As ideias foram simuladas com 30 dias de uso antes de entrar no programa, e 97 falas foram conferidas no programa real. O desenho ficou 3,7 vezes mais rápido, porque só o que muda é refeito. São 19.688 falas gravadas, todas com o mesmo volume. O código das telas foi dividido em seis partes. Passam 101 testes automáticos.

**Registro no console.** Fotos da versão infantil no SF3000, no mesmo dia.

| Ao ligar | Meu Guri, na última fase |
|---|---|
| ![Console SF3000 sobre o teclado de um notebook, com a abertura do Comunica: o logo e o mascote Guri de coroa e capa](../app-light/docs/imagens/console-abertura.jpg) | ![Console SF3000 com a tela Meu Guri: Guri Supremo, fase 10 de 10, 21 frases e 50 desafios](../app-light/docs/imagens/console-meu-guri.jpg) |

**Ver:** [estudo de esforço](../app-light/docs/ESTUDO-ESFORCO.md) e [o que mudou](../app-light/CHANGELOG.md)

### 24/12/2026: páginas do projeto consertadas

**Em poucas palavras.** Várias páginas davam erro ou abriam com defeito. Agora o app com controle e as versões guardadas também abrem no navegador, o protótipo cabe na tela do celular, e as palavras da roda não aparecem mais partidas.

**Detalhe técnico.** O GitHub Pages passou a publicar todas as pastas que rodam no navegador, com o script `site/montar.sh`. Endereço errado mostra uma página com os links certos. O visualizador 3D mostra uma foto quando o navegador não tem WebGL ou a biblioteca não carrega.

**Ver:** [páginas no ar](../README.md#páginas-no-ar)

### 24/12/2026: visual novo do Comunica light (0.3.0)

**Em poucas palavras.** As telas ficaram mais simples e com o mesmo padrão. O adulto ganhou um visual sóbrio, e o infantil, um visual de brinquedo. A cor do cartão passou a dizer o tipo da palavra: pessoa, ação, sentimento, coisa, lugar ou conversa.

**Detalhe técnico.** Grade única para todas as telas, um conjunto de símbolos para todas as palavras e testes automáticos de contraste (7:1 no texto dos cartões), tamanho de letra e alcance do joystick.

**Ver:** [guia de design](../app-light/docs/DESIGN.md)

| Adulto | Infantil |
|---|---|
| ![Roda de palavras do adulto, com a frase "Eu quero" em cima](../app-light/docs/imagens/adulto-roda.png) | ![Roda de palavras do infantil, com figuras 3D e o Guri](../app-light/docs/imagens/infantil-roda.png) |

### 24/12/2026: versão infantil do Comunica light (0.2.0)

**Em poucas palavras.** O console passou a ter duas versões, adulta e infantil, e dá para trocar entre elas no Menu. A infantil tem voz de criança e o Guri, um mascote que cresce conforme a criança se comunica. Foi a primeira versão testada no console de verdade, e funcionou.

**Detalhe técnico.** Cada versão tem arquivos próprios de palavras, ajustes e favoritas. A voz de criança é a voz adulta com tom e timbre alterados pelo vocoder WORLD.

**Ver:** [manual de uso](../app-light/docs/MANUAL.md)

### 24/12/2026: Comunica reescrito para o console SF3000 (0.1.0)

**Em poucas palavras.** O Comunica deixou de ser um site e virou um programa do próprio console portátil. O console liga e abre só o Comunica. A pessoa usa apenas o joystick e um botão de confirmar.

**Detalhe técnico.** Escrito em C como um core libretro, compilado para o processador MIPS do console. As falas são gravadas antes, no computador, e o programa só toca as gravações. O instalador guarda os arquivos originais e sabe desfazer tudo.

**Ver:** [como funciona](../app-light/docs/COMO-FUNCIONA.md)

### 24/12/2026: estudo para deixar o app mais leve

**Em poucas palavras.** A pergunta era se valia reescrever o Comunica para rodar em um aparelho pequeno. A medição mostrou que quase todo o peso estava no navegador, e não no Comunica.

**Detalhe técnico.** O Chrome com uma página vazia já ocupava 379 MB de memória. Com o app light aberto, 436 MB.

**Ver:** [estudo de leveza](../historico/light-raspberry/docs/ESTUDO-LEVEZA.md)

### 24/12/2026: tudo em um repositório só

**Em poucas palavras.** O controle, o modelo 3D, os apps e a interface estavam em repositórios separados. Foram reunidos aqui, com o histórico de cada um.

### 10/12/2026: controle que acha o próprio centro

**Em poucas palavras.** O joystick às vezes "andava sozinho" na tela, porque o meio dele não é exatamente zero. Agora a placa mede o meio ao ligar e corrige aos poucos durante o uso. Ninguém precisa calibrar nada à mão.

**Detalhe técnico.** O firmware só aceita o centro com a leitura estável e perto do meio da escala. Depois, com o joystick solto por 3 s, ajusta devagar. A leitura em repouso passou de valores como `J,0,218` para `J,0,0,0`.

**Ver:** [calibração automática, com gráficos de antes e depois](../controle/docs/calibracao-automatica.md)

![Comparação da leitura do joystick solto antes e depois da correção do centro](../controle/docs/imagens/joystick-comparativo-drift.png)

### 05 a 07/12/2026: protótipo da nova interface

**Em poucas palavras.** Um desenho novo para o app, com três jeitos de montar a frase (carrossel, roda e prancha), pensado para quem tem toque impreciso. Foi da versão 0.1.0 à 0.13.0 em três dias.

**Detalhe técnico.** Uma página só, sem dependências. Botões com 44 px ou mais, texto com 12 px ou mais e contraste mínimo de 4,5:1. Bateria de testes com 25 fluxos completos e 2.160 telas.

**Ver:** [abrir o protótipo](https://maykilovyz.github.io/comunica-hardware/) · [CHANGELOG da interface](../interface/CHANGELOG.md)

### 01/12/2026: versão light para o Raspberry Pi

**Em poucas palavras.** Uma cópia mais leve do app, para rodar em um mini computador sem internet. Hoje está guardada, porque o console SF3000 virou o caminho principal.

**Detalhe técnico.** O projeto caiu de 77 MB para 9 MB, sem o rastreamento ocular e com imagens menores. A voz passou a ser gerada no próprio aparelho, com o Piper. O desempenho em várias placas foi simulado no computador, mas nunca medido em uma placa de verdade.

**Ver:** [light do Raspberry Pi](../historico/light-raspberry/) · [comparação de placas](../historico/light-raspberry/docs/HARDWARE.md)

### 28/10/2026: joystick integrado ao app

**Em poucas palavras.** O Comunica passou a aceitar o joystick, com uma roda de palavras em que a direção escolhe a palavra. É a base de [`app-com-controle/`](../app-com-controle/).

**Detalhe técnico.** Um script do site transforma os dados da placa em um gamepad virtual. Assim, o site trata o joystick como um controle de videogame comum.

### 18/10/2026: modelo 3D do controle

**Em poucas palavras.** Uma página em que dá para girar o controle, abrir as peças e ler a ficha de cada uma.

**Ver:** [abrir o visualizador](https://maykilovyz.github.io/comunica-hardware/controle-3d/)

### 24/09/2026: primeira roda de palavras

**Em poucas palavras.** O teclado circular apareceu no Comunica original, feito por Tayssa Beatriz. A ideia de escolher palavras em roda, usada até hoje, vem daí.

**Ver:** [primeira versão](../historico/primeira-versao/)

## Escolhas e motivos

| Escolha | Motivo |
|---|---|
| O light não usa navegador | O navegador vazio gastava uns 380 MB. O console inteiro tem 173 MB |
| Vozes gravadas antes | O processador do console não tem força para gerar voz natural na hora |
| Só o joystick e um botão | Isso basta para usar tudo. Os outros botões não fazem nada, então apertar um deles sem querer não atrapalha |
| Dois visuais com as mesmas regras | Quem aprende a versão infantil já sabe usar a adulta |
| Controle por cabo | As primeiras tentativas com Bluetooth foram abandonadas no Linux com o Edge. O Bluetooth segue em desenvolvimento |
| Um programa no computador entre a placa e o site | Se o navegador lesse o USB direto, a pessoa teria que escolher a porta toda vez |
| Vozes e sistema do console fora do repositório | As vozes somam 190 MB, e o sistema é do fabricante |
| Nomes de pessoas só no cartão | O repositório é público |

## Números medidos

**No console, com a versão 0.2.0**

| O que | Resultado |
|---|---|
| Do ligar até o Comunica light abrir | 5,4 s |
| 300 quadros (o ideal é 5 s) | 5,03 s |
| Memória livre | 162 MB de 173 MB |

**No computador, com a versão 0.4.0**

| O que | Resultado |
|---|---|
| Gestos para dizer uma fala comum | 5 a 6, contra 11 a 12 na 0.3.0 ([como foi medido](../app-light/docs/ESTUDO-ESFORCO.md)) |
| Tempo para refazer a imagem | 3,7 vezes menor que na 0.3.0 |
| Falas gravadas | 19.688 |
| Palavras que um reconhecedor de fala entendeu, em 160 frases por voz | 92% na voz adulta e 91% na infantil |
| Testes automáticos | 101 de 101, sendo 3 em um emulador do processador do console |

**No controle de joystick**

| O que | Resultado |
|---|---|
| Leituras do joystick | 50 por segundo |

## Decisões em aberto

A opinião do grupo ajuda aqui. Dá para comentar abrindo uma [issue](https://github.com/Maykilovyz/comunica-hardware/issues).

**Comunica light**

- A versão adulta deve começar com símbolos nas palavras? Hoje ela começa só com texto.
- Trocar entre adulto e infantil deve ter alguma proteção, para não acontecer sem querer?
- Quais palavras importantes ainda faltam em cada versão?

**Protótipo da interface**

- Abrir direto em Comunicar ou em uma tela Início simples?
- Quais frases rápidas vêm de fábrica?
- Como proteger as telas do cuidador?

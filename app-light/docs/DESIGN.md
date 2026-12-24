# Guia de design

Duas personalidades, um sistema só. Quem aprende a versão infantil já sabe usar a adulta.

## O que é igual nas duas

### Uma grade

A tela tem 854 × 480 pontos. Toda tela usa margem de 16, vão de 12 e uma linha de cima com 72. Abaixo ficam três linhas de 112 (palavras, coluna de botões e frases) ou quatro de 81 (frases guardadas e desafio).

### Cor com significado

A cor do cartão diz que tipo de palavra ele tem, como nas pranchas de comunicação alternativa. A pessoa procura pela cor antes de ler.

| Tipo | Cor | Exemplos |
|---|---|---|
| Pessoas | amarelo | Eu, Você, Mãe |
| Ações | verde | Quero, Brincar, Dormir |
| Sentimentos | azul | Feliz, Com dor, Com fome |
| Coisas | laranja | Água, Remédio, Dente |
| Lugares | roxo | Casa, Escola, Banheiro |
| Conversa | rosa | Sim, Não, Por favor |
| Outras palavras e botões | neutro | Agora, Hoje, Menu |

**Botão do programa é sempre neutro.** Só "Falar" e as ações principais são azuis, e a frase falada ocupa a tela com o mesmo azul.

### O escolhido

O cartão escolhido inverte as cores inteiro e ganha um anel. Como muda o claro e o escuro, e não só a cor, também funciona para quem não distingue cores.

### Fala na hora

Cartão com uma **pontinha de balão** embaixo fala assim que é confirmado. Sem a pontinha, a palavra vai para a frase.

### Lugar fixo

As palavras não trocam de lugar com o uso. Quem repete o mesmo movimento todo dia decora o caminho, e mudar a ordem obrigaria a procurar de novo. Só a página de frases rápidas muda, e quem já está nela não troca de posição.

### Nada pisca

Nem a campainha pisca a tela: luz piscando pode causar crise em quem tem epilepsia.

### Letra e símbolo

- **Um tamanho por grupo:** o programa acha a maior letra que serve para todos os cartões da tela. Nenhum fica maior que o vizinho.
- **Nos cartões de palavra, a menor letra é a de 24 pontos.** A de 20 fica para legendas.
- **Um símbolo por ideia**, na tabela [`ferramentas/simbolos.txt`](../ferramentas/simbolos.txt).

## O que muda

| | Adulto | Infantil |
|---|---|---|
| Símbolos | Sólidos, na cor do tipo (Material Symbols) | Figuras 3D (Fluent Emoji) |
| Letra | Atkinson Hyperlegible, criada para baixa visão | Baloo 2 |
| Cartões | Cantos discretos | Blocos de brinquedo, com a base mais grossa |
| A frase | Texto corrido, como vai ser falado | Palavras com figura no balão do Guri |
| De fábrica | Escuro, Roda de 8, só texto | Claro, Roda de 4, com figuras |

| | |
|---|---|
| ![Adulto com símbolos e cores claras](imagens/adulto-simbolos.png) | ![Prancha do infantil](imagens/infantil-prancha.png) |
| ![Frases prontas do adulto](imagens/adulto-frases.png) | ![Ajustes do infantil](imagens/infantil-ajustes.png) |
| ![Frase falada no adulto](imagens/adulto-falando.png) | ![Frase falada pelo Guri](imagens/infantil-falando.png) |

## Acessibilidade

Os testes conferem estes pontos sozinhos, nos quatro conjuntos de cores:

| O que | Mínimo exigido |
|---|---|
| Texto dos cartões e do escolhido | 7:1 |
| Texto secundário e do botão Falar | 4,5:1 |
| Símbolo dentro do cartão | 4,5:1 |
| Borda dos cartões e anel do escolhido | 3:1 |

Também é testado:

- o joystick alcança todos os botões de todas as telas;
- todo botão tem voz para "Ler ao passar";
- nenhum texto é cortado;
- dá para montar e falar uma frase, e trocar de versão, com um botão só;
- segurar não repete, e um tremor no botão ou no joystick não escolhe duas vezes;
- toda palavra de toda lista cabe no cartão com letra de 24 pontos ou mais, com e sem figura.

## Mudar cores ou símbolos

- **Cores:** `src/temas.c`. Rode os testes depois: eles avisam se o contraste ficou baixo.
- **Símbolos:** acrescente ou troque a linha em `ferramentas/simbolos.txt` e siga [Mudar os símbolos](PREPARAR-O-COMPUTADOR.md#mudar-os-símbolos).

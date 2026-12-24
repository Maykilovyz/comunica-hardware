# Changelog

Mudanças do Comunica light, o do console SF3000. O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/), e as versões seguem o [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [0.4.0] - 2026-12-24

Menos esforço para falar no dia a dia. A comparação entre as ideias testadas está no [estudo de esforço](docs/ESTUDO-ESFORCO.md).

### Adicionado
- **Respostas na hora:** "Sim", "Não", "Pare", "Oi", "Obrigado" e outras 22 são faladas ao confirmar, sem passar por Falar. A pontinha de balão embaixo do cartão mostra quais são.
- **Frases rápidas:** a segunda página do começo tem 8 frases prontas. As que a pessoa mais fala tomam o lugar das que ela não usa. Dá para desligar em Ajustes → Tela → Frases rápidas.
- **Chamar alguém:** o sininho no canto de cima toca uma campainha e pede para alguém vir, até a pessoa confirmar.
- **Falar de novo:** com a frase na tela, empurrar o joystick repete a fala.
- Palavras e frases do dia a dia: cumprimentos, higiene, objetos da casa, "Pode..." para pedir ajuda, "Não quero" e "Não gosto" em um cartão só, e frases para explicar como conversar com a pessoa. São 33 frases prontas em cada versão (eram 16).
- `diagnostico.txt` registra quanto tempo o aparelho gasta para desenhar, mandar a imagem e tocar o som.
- Ferramentas de comparação em `testes/`: `esforco.py` (gestos por fala), `velocidade.py` (tempo de desenho) e `iguais.py` (a imagem mudou?).

### Alterado
- **Desenho mais rápido:** ao andar com o joystick, só os cartões que mudaram são refeitos.
- **Voz com o mesmo volume em todas as falas.** Antes havia diferença de até 7 dB.
- O começo da Roda mostra primeiro Sim (em cima), Quero (direita), Não (baixo) e Estou (esquerda).
- Dois empurrões iguais em menos de 0,2 segundo contam como tremor e não tiram a pessoa da Roda.
- Gravar no cartão espera a voz terminar, para não prender o som.
- Depois de falar uma frase pronta ou guardada, o programa volta para as palavras.
- A abertura dura cerca de 1 segundo, e não mais 2,5. Apontar ou confirmar já entra.
- No Carrossel, as palavras vizinhas mostram a figura, e a do centro ficou maior.
- `src/telas.c` foi dividido em seis partes, sem mudar nenhuma imagem.
- Ao atualizar o cartão, palavras que alguém mudou ficam guardadas em `palavras-anterior.txt`.
- Este programa passou a se chamar **Comunica light**, e a pasta mudou de `app-sf3000/` para `app-light/`. A versão light do Raspberry Pi fica guardada em `historico/light-raspberry/`.

### Corrigido
- O que a pessoa mudava podia se perder se o console fosse desligado até uns 30 segundos depois. Agora o cartão conclui a gravação na hora.
- Responder "Não" e depois escolher "Quero" virava "Não quero", o contrário do que a pessoa queria dizer.
- Nome comprido com figura, como "Mudar de posição", deixava pequena a letra de todos os cartões da tela.

## [0.3.0] - 2026-12-24

Visual novo, aprovado em 24/12/2026.

### Adicionado
- **Cor por tipo de palavra**, igual nas duas versões: pessoas, ações, sentimentos, coisas, lugares e conversa.
- **Símbolos para todas as palavras**, em uma tabela única. Antes, várias não tinham figura.
- Testes de contraste, de tamanho de letra e de símbolo para cada palavra.
- Manual, guia de design e documentação técnica.

### Alterado
- **Um design para cada versão, com o mesmo padrão.** Adulto: símbolos sólidos, letra Atkinson Hyperlegible e a frase em texto corrido. Infantil: figuras 3D, cartões de brinquedo e a frase no balão do Guri.
- **Telas mais simples:** o Menu passou de 10 opções (11 no infantil) para 6, os Ajustes ganharam três abas, e "Mais" aparece em um lugar só.
- Frases prontas e guardadas ficam na mesma tela, em abas. Agora são 11 por página, e não 16.
- Todos os cartões de uma tela usam o mesmo tamanho de letra.
- A categoria "Necessidades" virou "Cuidados".

### Removido
- O cenário do quarto atrás das telas de uso. Ele continua na abertura, em Meu Guri e na escolha da versão.

## [0.2.0] - 2026-12-24

Primeira versão testada no console de verdade, e funcionou.

### Adicionado
- **Versão infantil**, com palavras, frases, desafios, ajustes e visual próprios.
- Pergunta "Quem vai usar?" na primeira vez e **Trocar versão** no Menu. Cada versão guarda as suas coisas.
- **Guri**, que cresce em 10 fases com as frases faladas e os desafios.
- **Voz de criança**, com opção de usar a adulta.

### Alterado
- Roda de 4 com cartões maiores.
- No Desafio, palavras parecidas com a resposta não aparecem mais como erradas.

## [0.1.0] - 2026-12-24

### Adicionado
- O Comunica reescrito em C para o SF3000, usando só o joystick e um botão de confirmar.
- Roda de 8, Roda de 4, Prancha e Carrossel.
- Voz natural gravada antes, frases prontas, favoritas, letras com sugestões e desafio.
- Varredura com um botão só, pausa entre toques, leitura ao passar e teste do controle.
- Instalador com cópia de segurança e opção de desfazer.
- Testes no computador e em um emulador do processador do console.

# Changelog

Mudanças do Comunica light, o do console SF3000. O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/), e as versões seguem o [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [Não lançado]

### Alterado
- Este programa passa a ser o **Comunica light**, e a pasta muda de `app-sf3000/` para `app-light/`. O programa em si não muda. A versão light do Raspberry Pi fica guardada em `historico/light-raspberry/`.

## [0.3.0] - 2026-12-24

Visual novo. Ainda não testada no aparelho.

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

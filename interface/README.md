# Interface Comunica

Protótipo da nova interface do **Comunica**, um app de Comunicação Aumentativa e Alternativa (CAA) para pessoas com paralisia cerebral e outras deficiências motoras. Serve para experimentar ideias de tela antes de levá-las para o app.

**[Abrir o protótipo no navegador](https://maykilovyz.github.io/comunica-hardware/)**

![Protótipo com o carrossel de palavras: perfil Sênior à esquerda e Júnior à direita](../docs/interface.png)

- **Situação:** em desenvolvimento, na versão 0.13.0.
- **Feito com:** HTML, CSS e JavaScript.
- **Relação com o Comunica light:** são programas separados. Os perfis Sênior e Júnior daqui equivalem às versões Adulto e Infantil do [light](../app-light/).

O protótipo é uma página só (`index.html`), com as figuras em `img/` e os pictogramas das palavras em `pictogramas.js`. Não tem dependências nem etapa de build.

## Para quem é

- **Toque impreciso:** telas de 7" (800×480), tablets e celulares.
- **Outras formas de entrada:** joystick, acionador com varredura e teclado.
- **Dois perfis:**
  - **Sênior:** jovens, adultos e idosos.
  - **Júnior:** crianças, com cores e figuras próprias.

## Como abrir

Opção 1: abrir o `index.html` direto no navegador.

Opção 2, recomendada: usar um servidor local.

```sh
cd interface
python3 -m http.server 8000
```

Depois abrir http://127.0.0.1:8000/. O parâmetro `?abertura=0` pula a tela de abertura.

## O que tem no protótipo

- **Comunicar:** três modos para montar a frase (carrossel, teclado circular "roda" e prancha), barra da frase e FALAR.
  As palavras aparecem só com o nome, sem figura; o Menu e os botões têm figuras.
- **Deck de frases:** a terceira peça do aparelho, como um stream deck, desenhada ao lado da tela na demonstração.
  São 8 botões (4 × 2): primeiro as frases rápidas, depois as favoritas. Cada botão fala a frase com um toque.
  Se houver mais de 8 frases, o último botão vira "Mais" e mostra a página seguinte.
- **Letras:** teclado em ordem alfabética para escrever palavras que não estão na lista.
- **Desafio da comunicação:** jogo de aprendizagem sem erro.
- **Telas do cuidador:**
  - Ajustes: tema, tamanho da letra, varredura e velocidade;
  - Perfil e Personalizar palavras;
  - Favoritos e Sobre.
- **Ajuste automático:** se a letra escolhida ou uma palavra comprida não cabe, a letra da tela diminui só o necessário.

## Regras de acessibilidade

- Alvos de toque com **44 px ou mais**.
- Texto com **12 px ou mais**.
- Contraste mínimo de **4,5:1**.
- A tela de 800×480 e os celulares precisam continuar funcionando.
- Nenhuma dependência pesada.

## Publicação no Render

O arquivo [`render.yaml`](../render.yaml), na raiz do repositório, publica o protótipo no [Render](https://render.com) como site estático, sem custo. Só `index.html`, `pictogramas.js`, `img/` e `docs/` vão para o ar; os testes ficam de fora.

1. Abra https://render.com/deploy?repo=https://github.com/Maykilovyz/comunica-hardware e entre com a conta do GitHub.
2. Confirme a criação do serviço `interface-comunica`.

A cada `git push` na `main`, o Render publica a nova versão sozinho.

## Testes

A bateria fica em `tests/bateria/`. Ela usa o Chrome sem janela (headless), controlado pelo protocolo CDP, e o Node 22 ou mais novo. Não precisa instalar pacotes.

Primeiro, com o servidor da seção "Como abrir" rodando em http://127.0.0.1:8000/:

```sh
cd interface/tests/bateria
node fluxos.mjs                                  # 25 fluxos completos
node sweep.mjs out/sweep.json                    # 2.160 telas (36 estados × perfis, temas, letras e tamanhos)
node resumo.mjs out/sweep.json --max=0           # resumo da varredura
node caber2.mjs                                  # ajuste automático da letra em cada tela
node cliques.mjs toque 375x667 9371 out/cl.json '' 1.3 senior   # cliques reais em cada botão
node macaco.mjs 1500 321                         # 1.500 ações aleatórias
```

Para testar outro endereço, use a variável `BASE` (ex.: `BASE=http://127.0.0.1:4173/prototipo/`). Os resultados ficam em `tests/bateria/out/`.

O resultado da última bateria está em [`docs/relatorio-bateria-de-testes.html`](docs/relatorio-bateria-de-testes.html).

## Versões

- **Números de versão:** segue o [Versionamento Semântico](https://semver.org/lang/pt-BR/). Enquanto for protótipo, as versões ficam em `0.x.y`:
  - `0.x.0`: telas ou funções novas;
  - `0.x.y`: correções.
- **Mensagens de commit:** seguem os [Commits Convencionais](https://www.conventionalcommits.org/pt-br/), com os tipos `feat`, `fix`, `style`, `refactor`, `test`, `docs` e `chore`.
- **Histórico:** cada versão tem uma tag `vX.Y.Z` e está descrita no [CHANGELOG](CHANGELOG.md).

## Origem

O protótipo foi feito a partir do app [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), de claradeaquinno. As figuras em `img/` e a identidade visual vêm do app original.

## Decisões em aberto

- Abrir direto em Comunicar ou numa tela Início simples.
- Frases rápidas padrão.
- Proteção das telas do cuidador.

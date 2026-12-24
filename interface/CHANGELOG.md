# Changelog

Todas as mudanças importantes do protótipo ficam registradas aqui.

O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/), e as versões seguem o [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [0.13.1] - 2026-12-24

### Corrigido
- **Palavras partidas na roda:** "Obrigado" aparecia como "Obriga-do", e "Preciso", como "Precis-o". Agora a letra encolhe conforme a palavra. Se nem com 12 px couber, a palavra quebra na sílaba, com hífen.
- **Tela cortada no celular:** o protótipo abria sempre no tamanho do aparelho de 7". Em telas menores, agora abre no tamanho da própria tela, com os controles da demonstração embaixo.

## [0.13.0] - 2026-12-07

### Adicionado
- **Deck de frases:** a terceira peça do aparelho, no formato de um stream deck, desenhada ao lado da tela na demonstração (no celular, fica embaixo).
  - 8 botões (4 × 2) com figura e nome: primeiro as frases rápidas, depois as favoritas.
  - Um toque fala a frase, que também aparece grande na tela principal para quem ouve.
  - Com mais de 8 frases, o último botão vira "Mais" e mostra a página seguinte; na última, vira "Início".

### Alterado
- **Tela Comunicar mais simples:** a coluna de frases rápidas saiu e a área das palavras ficou mais larga.
- **Início simples (opção B):** mostra só o botão "Comunicar agora".
- A tela "Frases rápidas" explica que elas ficam nos primeiros botões do deck.

## [0.12.0] - 2026-12-07

### Alterado
- **Figuras no estilo das ilustrações do app** (cores suaves, contorno azul-escuro fino e brilho), seguindo a seta do Voltar e o alto-falante do Falar.
  - **Categorias da prancha, nos dois perfis:** Básico (o menino do app), Necessidades (copo d'água), Sentimentos (carinha feliz), Pessoas (pai e mãe do app), Lugares (casinha) e Atividades (bola).
  - **Perfil Júnior:** frases rápidas (Sim, Não, Ajuda, Dor, Água, Banheiro e as opções para trocar), figuras do Desafio e, no Menu, Teclado circular, Prancha e Sobre.
- A estrela de Favoritas na prancha agora é a mesma do Menu: colorida no Júnior e de linha no Sênior.

### Adicionado
- Figura para a frase rápida "Mudar de posição", que não tinha nenhuma.

## [0.11.1] - 2026-12-06

### Alterado
- Figuras das categorias da prancha padronizadas no mesmo traço dos pictogramas: contorno azul-escuro e cores claras, iguais nos dois perfis.
  - **Pessoas:** a mulher, que tinha outro estilo e outras cores, deu lugar a duas pessoas no padrão.
  - **Básico:** o menino foi redesenhado no padrão.
  - **Favoritas:** a estrela foi redesenhada no padrão. No Sênior, ela aparecia como ícone de linha, diferente das outras categorias.

## [0.11.0] - 2026-12-06

### Alterado
- **Palavras só com o nome, sem figura.** A escolha é feita pela palavra escrita.
  - Vale para o carrossel, a roda, a prancha, as opções do Desafio, a barra da frase e a prévia das Letras.
  - O nome ficou maior no cartão do carrossel e nas teclas da roda.
- **Continuam com figura:** o Menu, os ícones dos botões, as frases rápidas, as categorias da prancha e a ilustração da pergunta do Desafio.

## [0.10.0] - 2026-12-06

### Removido
- Modo "Só figuras" (versão não letrada), que trocava o nome das palavras pela figura. A versão não letrada não faz mais parte do projeto.
  - Saiu a opção "Leitura" dos Ajustes e do Perfil, o botão da barra de demonstração e o parâmetro `?figuras=1` do endereço.
  - As palavras continuam com figura e nome, e o Menu continua com figuras.
- Os 4 estados de teste do modo (`fig-*`). A varredura passa de 2.400 para 2.160 telas.

## [0.9.2] - 2026-12-06

### Corrigido
- Pictogramas das palavras sem figura própria (ex.: "Quero") não apareciam fora do repositório original. O protótipo buscava `../infantil-nao-letrado/pictogramas.js`, que não existe aqui (erro 404 no Render). Agora o arquivo está no próprio repositório (`pictogramas.js`) e vai junto na publicação.

## [0.9.1] - 2026-12-06

### Adicionado
- Publicação no Render como site estático (`render.yaml`). Só o app e os documentos vão para o ar.

## [0.9.0] - 2026-12-06

Repositório próprio.

### Adicionado
- Bateria de testes automatizados em `tests/bateria/`:
  - 25 fluxos completos;
  - varredura de 2.400 telas;
  - ajuste automático da letra;
  - cliques reais em cada botão;
  - teste aleatório ("macaco").
- Relatório da bateria em `docs/relatorio-bateria-de-testes.html`.
- README, CHANGELOG e `.gitignore`.

## [0.8.1] - 2026-12-06

### Corrigido
- **Regra dos 44 px aplicada botão por botão.**
  - Antes, um único botão pequeno (o Menu num celular pequeno) desligava a regra para todos.
  - As teclas da roda passaram de 40 para 44 px no celular deitado e no celular de 4".
- **Teclado de letras com 8 colunas quando a tela é baixa,** para as 5 fileiras caberem com teclas de 44 px.
- **Desafio no celular:** a coluna rolava 3 px para o lado.
- **Nenhum texto abaixo de 12 px.** Antes, alguns chegavam a 11,5–11,9 px:
  - selo "✓ falado", prévia das Letras, números do Perfil e linha do Sobre;
  - Apagar, Salvar e Limpar;
  - botões ao lado da roda e frases rápidas.
- **Celular de 4" com letra Normal:**
  - a coluna ao lado da roda tem no mínimo 82 px;
  - o centro da roda cresce um pouco, para "Mais palavras", "Corrigir frase" e "Palavras iniciais" caberem com 12 px.
- **Desafio concluído:** "Próximo desafio" saía 2 px da tela quando a estrela terminava de carregar.
- **Barra da frase:** sempre volta a mostrar a última palavra depois de um reajuste.

## [0.8.0] - 2026-12-06

Resultado da mega bateria de testes.

### Adicionado
- **Ajuste automático:** se a letra escolhida (Grande, Maior) ou uma palavra comprida não cabe, a letra da tela diminui só o necessário.
  - A tela confere de novo quando fontes e figuras terminam de carregar e quando a janela muda de tamanho.
- **Suporte ao alto contraste do sistema** (cores forçadas do Windows): os botões ganham borda.

### Corrigido
- **Travamentos e falhas graves:**
  - O app não abria em navegador com voz instalada mas com defeito. Agora a voz é opcional.
  - Endereço com valor errado (tamanho, perfil, tema, modo, tela ou categoria) quebrava a tela. Agora só valores conhecidos são aceitos.
  - Trocar uma frase rápida numa posição inválida podia apagar o Sim ou o Não.
  - Uma tela inexistente mostrava um nome interno como título.
- **Fala:**
  - PARAR e FALAR de novo fechava a mensagem nova antes da hora.
  - Com voz lenta, a mensagem sumia no meio da fala.
- **Roda:**
  - As teclas invadiam as vizinhas e o centro.
  - Com pouco espaço, mostra 4 palavras grandes em vez de 6 ou 8 pequenas.
  - Mais espaço entre teclas vizinhas.
  - A coluna ao lado vazava 2 px.
- **Carrossel:**
  - Setas e cartões vazavam para os lados.
  - O nome agora encolhe dentro do cartão, sem quebrar a palavra.
- **FALAR com letra 1.2×** estourava a própria linha.
- **Celular em pé:** a barra da frase crescia sem limite. Agora rola por dentro.
- **Celular deitado:**
  - o app tinha 420 px de altura numa tela de 375;
  - a última fileira do teclado de letras ficava fora da tela.
- **Desafio no celular:** o título virava "Des… da co…" e Ouvir/Apagar/Outro encostavam nas figuras.
- **Títulos:** acentos e "ç" eram cortados.
- **Palavra comprida** era quebrada no meio ou encolhia a tela inteira. O visor das Letras também deixava a palavra sair da caixa.
- **Tecla segurada repetia:** falava duas vezes, apagava tudo ou pulava vários botões.
- **Teclado e varredura:**
  - Apagar com a palavra vazia saía das Letras.
  - Acento e Espaço pareciam ativos quando não faziam nada.
  - A varredura do carrossel destacava as setas antes da palavra.
  - Tema e Leitura tinham o mesmo número na varredura.
- **Sugestão do cuidador:** o texto se perdia ao redesenhar a tela.
- **Leitura e contraste:**
  - textos de apoio com 10,8 px;
  - contraste abaixo de 4,5:1 em textos de apoio;
  - a abertura não tinha título para o leitor de tela;
  - o nome lido em Minhas palavras não batia com o texto da tela;
  - faltava o ícone da aba.

## [0.7.2] - 2026-12-06

### Corrigido
- **Roda de palavras:**
  - figura e nome em cada tecla;
  - páginas por todas as palavras;
  - centro "Palavras iniciais".
- **Toque confiável:**
  - figuras não são arrastáveis, e o clique vai sempre para o botão;
  - pressionar uma tecla da roda não a tira do lugar.
- **Tocar em qualquer palavra visível já a coloca na frase.**

## [0.7.1] - 2026-12-06

### Corrigido
- Mãos das figuras Ajuda e Pare: dedos completos e polegar em proporção.

## [0.7.0] - 2026-12-06

### Alterado
- Paleta única em todas as telas (a do Menu). Botão desligado continua sólido, só com o conteúdo apagado.

## [0.6.0] - 2026-12-06

### Adicionado
- Ícones de linha do site antigo no perfil Sênior. O Júnior usa os ícones coloridos originais.
- Ícones e interface crescem aos poucos com o tamanho da tela.

### Alterado
- Figuras sem a placa branca, integradas ao botão.
- Carrossel com cartão maior e setas grandes.

## [0.5.0] - 2026-12-06

### Adicionado
- Tela de abertura igual à do site, com o logo animado e a barra de carga.

### Alterado
- Botões sem contorno, em cor sólida, com sombra 3D. Foco e varredura continuam com anel.
- Menu reorganizado: modo à esquerda e grade regular de 2 colunas à direita.

## [0.4.0] - 2026-12-06

### Adicionado
- Telas do cuidador e do jogo:
  - teclado de letras em ordem alfabética;
  - Desafio da comunicação com os desafios do app original;
  - troca das frases rápidas (Sim e Não ficam fixas).

## [0.3.0] - 2026-12-05

### Adicionado
- **Identidade visual do app original:**
  - adulto: azul-marinho com azul;
  - infantil: cenário do quarto com amarelo.
- **Tipografia:** Manrope e Nunito; Baloo 2 no infantil.
- **Cartões:** superfície do original e ação principal em 3D.

## [0.2.0] - 2026-12-05

### Adicionado
- Acabamento da versão final.
- Ilustrações do app original em `img/`, e figuras que faltavam desenhadas no mesmo traço.

## [0.1.0] - 2026-12-05

### Adicionado
- **Protótipo do novo fluxo de comunicação:**
  - Comunicar com carrossel, teclado circular e prancha;
  - barra da frase, FALAR e frases rápidas.
- **Perfis e ajustes:**
  - perfis Sênior e Júnior;
  - temas claro e escuro;
  - tamanho da letra.
- **Entradas:** toque, teclado, joystick e acionador com varredura.

[0.13.0]: ../../compare/v0.12.0...v0.13.0
[0.12.0]: ../../compare/v0.11.1...v0.12.0
[0.11.1]: ../../compare/v0.11.0...v0.11.1
[0.11.0]: ../../compare/v0.10.0...v0.11.0
[0.10.0]: ../../compare/v0.9.2...v0.10.0
[0.9.2]: ../../compare/v0.9.1...v0.9.2
[0.9.1]: ../../compare/v0.9.0...v0.9.1
[0.9.0]: ../../compare/v0.8.1...v0.9.0
[0.8.1]: ../../compare/v0.8.0...v0.8.1
[0.8.0]: ../../compare/v0.7.2...v0.8.0
[0.7.2]: ../../compare/v0.7.1...v0.7.2
[0.7.1]: ../../compare/v0.7.0...v0.7.1
[0.7.0]: ../../compare/v0.6.0...v0.7.0
[0.6.0]: ../../compare/v0.5.0...v0.6.0
[0.5.0]: ../../compare/v0.4.0...v0.5.0
[0.4.0]: ../../compare/v0.3.0...v0.4.0
[0.3.0]: ../../compare/v0.2.0...v0.3.0
[0.2.0]: ../../compare/v0.1.0...v0.2.0
[0.1.0]: ../../releases/tag/v0.1.0

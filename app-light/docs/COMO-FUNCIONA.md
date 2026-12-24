# Como funciona

Documento técnico. As palavras desconhecidas estão no [glossário](../../docs/GLOSSARIO.md).

## A ideia

O menu do SF3000 abre cada jogo com um "emulador", um arquivo `.so` no padrão aberto [libretro](https://docs.libretro.com/development/cores/developing-cores/). O Comunica é um desses arquivos: em vez de emular um videogame, ele desenha as próprias telas.

O menu entrega os botões, e o Comunica devolve a imagem e o som:

```text
ligar → menu do console → abre sozinho ATARI/Comunica.A26 → libemu_stella.so (o Comunica)
                                                              ├─ recebe: joystick e botões
                                                              └─ devolve: imagem 854×480 e som 44100 Hz
```

`Comunica.A26` é um arquivo de enfeite. O menu só precisa que ele exista.

## O que o instalador muda no cartão

| Arquivo | Mudança |
|---|---|
| `cubegm/cores/libemu_stella.so` | Vira o Comunica. É o único emulador que abre arquivos `.A26` |
| `cubegm/setting.xml` | Abre o Comunica ao ligar e desliga os atalhos que tirariam a pessoa dele |
| `ATARI/filelist.csv` | Fica só com o item Comunica |
| `cubegm/xgame-logo.bmp` | Imagem de ligar |

Nenhum deles está entre os arquivos que o console confere ao ligar. Os originais ficam em `comunica/original/`.

## A pasta `comunica/` do cartão

| Arquivo | O que guarda |
|---|---|
| `palavras.txt`, `palavras-infantil.txt` | Palavras, categorias, sugestões, frases prontas e desafios |
| `vozes.idx`, `vozes.dat` | Voz adulta, com as falas das duas versões |
| `vozes-infantil.idx`, `vozes-infantil.dat` | Voz de criança |
| `dicionario.txt` | Sugestões de quando a pessoa escreve |
| `versao.txt` | Última versão usada |
| `ajustes.txt`, `favoritas.txt`, `minhas-palavras.txt` | O que a pessoa mudou ou guardou. No infantil, com `-infantil` no nome |
| `uso.txt` | Frases já faladas e quantas vezes, para a página de frases rápidas. No infantil, com `-infantil` no nome |
| `diagnostico.txt` | Registro da última vez que abriu |

Para gravar, o programa escreve um arquivo novo e só então troca pelo antigo. Se a bateria acabar no meio, o anterior continua inteiro. Se `palavras.txt` sumir ou estragar, ele usa a lista que vem dentro do programa.

## O código

| Arquivo | Papel |
|---|---|
| `src/plataforma.c` | Conversa com o console: imagem, som, botões e registro |
| `src/telas.c` | O estado das telas e o que acontece a cada quadro |
| `src/entrada.c` | Joystick e varredura: o que está escolhido |
| `src/acoes.c` | O que cada escolha faz |
| `src/aprende.c` | Frases rápidas que mudam com o uso |
| `src/paginas.c` | O desenho de cada tela |
| `src/pecas.c` | Cartão, botão e cabeçalho, usados por todas as telas |
| `src/temas.c` | Cores |
| `src/desenho.c` | Letras, cartões e símbolos |
| `src/voz.c` | Toca as gravações |
| `src/dados.c` | Palavras, ajustes e o que a pessoa guardou |
| `src/texto.c` | Letras com acento |

### Imagem

- A tela é desenhada em 854 × 480, 16 bits por ponto. É a medida exata da tela do console, então nada é esticado.
- As contas repetidas ficam guardadas: a medida de cada texto, a posição de cada letra e as sugestões do dicionário.
- Só redesenha o que muda. Ao andar com o joystick, são refeitos o cartão que era o escolhido, o novo e o centro da Roda. O programa de testes confere, a cada movimento, se o resultado é igual ao de desenhar a tela inteira.
- O driver pode descartar um quadro, por isso cada mudança é enviada 8 vezes.
- Os símbolos ficam guardados em um tamanho só. O programa os diminui e lembra dos 96 últimos.

### Voz

O console não tem força para gerar voz natural. Então as falas são gravadas antes, no computador, e o programa procura sempre a **maior gravação que existir**: primeiro a frase inteira, depois pedaços, e por último letra por letra.

As frases são gravadas 22% mais devagar que o normal da voz, para quem ouve entender bem. A voz de criança é a voz adulta com o tom e o timbre mudados pelo [WORLD](https://github.com/mmorise/World), sem acelerar a fala.

Todas as falas têm o mesmo volume médio. Igualar só o pico deixava até 7 dB de diferença entre elas; agora são menos de 2 dB.

A campainha não é uma gravação: o programa calcula as duas notas na hora.

Um reconhecedor de fala (Vosk) ouviu 160 frases de cada voz e acertou 92% das palavras da adulta e 91% da de criança.

### Joystick

O joystick do SF3000 é digital: cada direção só liga ou desliga. Ao soltar uma diagonal, um lado quase sempre solta antes do outro. Por isso o programa espera mais um pouco antes de aceitar uma direção que é só "metade" da anterior.

Na Roda, empurrar de novo para a direita leva aos botões, e para cima, à campainha. Os dois empurrões precisam de 0,2 segundo de intervalo: menos que isso é tratado como tremor.

### Gravar sem atrapalhar

Gravar no cartão pode levar um instante, e o som sai do mesmo lugar. Por isso ajustes e frases usadas só são gravados quando a voz está em silêncio e ninguém mexe no controle há meio segundo.

### Sem ponto flutuante

Há relato de erro nessas contas em consoles da mesma família. O programa inteiro usa só números inteiros.

## Medidas no aparelho

Do registro da versão 0.2.0, em 24/12/2026:

| O que | Medida |
|---|---|
| Do ligar até o Comunica abrir | 5,4 s |
| 300 quadros (o ideal é 5 s) | 5,03 s |
| Memória disponível | 162 MB de 173 MB |
| Processador | MIPS 74Kc, Linux 4.4.186 |
| Botões | chegam pelo menu, pelo padrão libretro |

## Quando algo não funciona

Coloque o cartão no computador e abra `comunica/diagnostico.txt`. Ele mostra se a imagem foi aceita, quantas falas foram achadas, a velocidade, cada botão apertado, o tempo gasto para desenhar e tocar, os programas abertos e os erros ao gravar.

# Como deixar o Comunica mais leve para o mini computador (24/12/2026)

Pergunta: qual é o melhor caminho para o Comunica rodar leve num Raspberry Pi?
Vale reescrever em Rust?

**Resposta curta:** quase todo o peso está no navegador e no sistema, não no
código do Comunica. Reescrever o servidor em Rust economiza pouco. Reescrever a
tela inteira em Rust economiza muito, mas custa caro e divide o app em dois.
O melhor caminho é em fases: primeiro enxugar o que está em volta do app, depois
usar Rust onde ele compensa.

## 1. Onde está o peso (medido hoje)

Medição no PC, Chrome sem janela, tela de 800×480, soma da memória de todos os
processos do Chrome (PSS). Um Chrome por vez.

| O que foi aberto | Chrome normal | Chrome com opções de aparelho fraco |
|---|---|---|
| Página **vazia** | **379 MB** | 308 MB |
| Interface nova (`interface/`) | 389 MB | 321 MB |
| App light Sênior | 436 MB | 359 MB |
| App light Júnior | 438 MB | — |

| Servidor | Memória |
|---|---|
| `servidor_light.py` **sem** a voz | **15 MB** |
| `servidor_light.py` **com** a voz Piper (medido em 01/12) | ~184 MB |

O que isso mostra:

- **O navegador vazio já gasta ~380 MB.** A interface nova soma só ~10 MB e o
  app light ~60 MB. O código do Comunica é leve; o peso é o Chrome.
- **O Python gasta só 15 MB.** Os outros ~170 MB do servidor são a voz Piper
  (modelo de 63 MB e o motor ONNX), que já é código nativo em C++. Reescrever
  o servidor em Rust não diminui essa parte.
- **O sistema com área de trabalho** gasta mais 0,5–0,7 GB (estimativa da
  simulação de 01/12).
- **A interface nova é mais leve que o app light** (arquivo de 147 KB contra
  285–304 KB, metade deles de CSS e JS embutidos).

Opções de aparelho fraco usadas no teste: `--enable-low-end-device-mode
--renderer-process-limit=1 --process-per-site --disable-extensions
--disable-background-networking --disable-sync --disable-features=Translate,OptimizationHints,MediaRouter,BackForwardCache
--js-flags=--max-old-space-size=96`. Economizaram cerca de 70 MB (18 %).

Limites: medido num PC x86 sem placa de vídeo; no Pi os números mudam, mas a
proporção (navegador ≫ app) deve se manter. Confirmar na placa.

## 2. Os caminhos possíveis

| Caminho | O que muda | Memória total prevista* | Esforço | Risco |
|---|---|---|---|---|
| **Hoje** (Pi OS com área de trabalho + Chromium + Python) | nada | 1,3–1,8 GB | — | — |
| **A. Enxugar em volta** | Pi OS Lite (sem área de trabalho) + `cage` (abre só o navegador em tela cheia) + Chromium com as opções acima | **~0,7–0,9 GB** | dias | baixo |
| B. Servidor em Rust | troca o `servidor_light.py` por um programa Rust de arquivo único | −10 MB | 1–2 semanas | baixo |
| C. Tauri (Rust + HTML atual) | o app vira um programa; a tela usa o WebKitGTK no lugar do Chromium | a medir; pouco abaixo de A | semanas | médio: o WebKitGTK costuma ser lento no Pi |
| D. Cog / WPE WebKit | navegador feito para aparelhos embarcados, no lugar do Chromium | a medir | dias | médio: poucos dados de memória publicados |
| **E. Tela nativa em Rust (Slint)** | reescrever a interface inteira em Rust | **~0,3–0,5 GB** | meses | alto |

\* Estimativas somando sistema + tela + servidor + voz Piper. Só a linha "Hoje"
e as partes medidas acima são números de teste; o resto precisa ser confirmado
na placa.

### Sobre reescrever em Rust

Rust deixa um programa leve, rápido e de arquivo único. Mas o ganho depende de
**qual parte** for reescrita:

- **Servidor (caminho B):** ganho de memória quase zero (o Python gasta 15 MB).
  O que melhora: instalação de um arquivo só, sem Python nem `pip` na placa;
  liga em milissegundos; menos peças para quebrar. Bom, mas não urgente.
- **Tela (caminho E):** aqui está o ganho grande, porque some o navegador
  (~300–400 MB). A ferramenta indicada é o **Slint**: feita para aparelhos
  embarcados, roda direto na tela do Pi, sem área de trabalho, com toque.
  O que pesa contra:
  1. **Reescrever tudo:** carrossel, roda, prancha, Letras, Desafio, telas do
     cuidador, temas, tamanhos de letra e varredura.
  2. **Dois apps para manter:** a interface web continua necessária para
     celular, tablet e a página no GitHub Pages. Cada mudança teria de ser
     feita duas vezes.
  3. **Perde a bateria de testes** (2.400 telas, 25 fluxos), que roda no
     navegador.
  4. **Licença:** de graça, o Slint em aparelho embarcado só pode ser usado
     pela licença GPLv3 (o Comunica teria de ser software livre GPL); a licença
     gratuita "royalty-free" não cobre aparelhos embarcados. Fora disso, só a
     licença paga.
  5. A voz do navegador deixa de existir como reserva: a voz fica só no Piper.

**Quando a tela em Rust passa a valer a pena:** se o objetivo for usar placas
**mais fracas e mais baratas que o Pi 4** (Pi 3, Pi Zero 2 W com 512 MB, Orange
Pi Zero 3). Nelas o Chromium não cabe ou fica lento. Só que o estudo de hardware
já achou o **HP t630 usado (R$ 170–400)** com força de Pi 4, que roda o app
atual sem mudar nada. Hoje, economizar no aparelho custa menos do que reescrever
o app.

## 3. O que mais deixa o app lento para quem usa: a voz

Na simulação do Pi 4, a voz Piper leva **0,8 a 2,2 s** para começar a falar.
Isso o usuário sente muito mais do que a memória. A solução vale para qualquer
caminho:

1. **Gerar com antecedência** o áudio de todas as palavras e frases fixas
   (as palavras dos pictogramas, as frases rápidas e as favoritas), na
   instalação ou na primeira vez que o aparelho liga. Tocar um arquivo pronto
   é imediato e quase não usa o processador.
2. **Guardar** (cache) cada frase nova falada, para a próxima vez ser imediata.
3. Deixar o Piper só para o que for escrito na hora, no teclado de Letras.

Antes: "Eu quero água" no Pi 4 → ~0,8 s de espera.
Depois: palavra pronta → toca na hora; frase já falada uma vez → toca na hora.

## 4. Recomendação

| Fase | O que fazer | Por quê |
|---|---|---|
| **1 — agora** | Usar a **interface nova** no aparelho; Pi OS Lite + `cage` + Chromium com as opções de aparelho fraco; voz pré-gerada + cache | Corta cerca de metade da memória e tira a espera da voz, **sem reescrever o app** |
| **2 — opcional** | Servidor em **Rust** (site + joystick + voz + cache) num arquivo só | Instalação simples e liga rápido; bom primeiro projeto em Rust, pequeno (~200 linhas hoje) |
| **3 — só se precisar** | Protótipo de **uma tela** (Comunicar) em **Slint** e medir no Pi | Decidir com números se a economia paga reescrever tudo e manter dois apps |

## 5. Próximos testes para decidir

- No Pi 4: medir memória e tempo de ligar com Pi OS com área de trabalho ×
  Pi OS Lite + `cage`.
- No Pi 4: Chromium × Cog (WPE WebKit) com a interface nova.
- Medir quantas palavras e frases fixas existem e quanto espaço o áudio
  pré-gerado ocupa.
- Se a fase 3 for adiante: protótipo da tela Comunicar em Slint e comparação
  de memória e toque.

## Fontes

- Medições deste estudo: Chrome sem janela no PC, 24/12/2026.
- Simulação do Pi: [`SIMULACAO-RASPBERRY.md`](SIMULACAO-RASPBERRY.md) e [`HARDWARE.md`](HARDWARE.md).
- Licença do Slint: [LICENSE.md do Slint](https://raw.githubusercontent.com/slint-ui/slint/HEAD/LICENSE.md),
  [texto da licença de software](https://unpkg.com/slint-ui@1.12.0/LICENSES/LicenseRef-Slint-Software-3.0.md).
- Cog / WPE: [comparação de navegadores da Avnet](https://embedded.avnet.com/simple/latest/sources/simplecore-distro/docs/simplecore-distro/appnotes/browser-comparison.html)
  (Cog 74,5 MB × Chromium 272 MB de programa instalado, não de memória),
  [pergunta sem resposta sobre Cog × Chromium no Pi 4](https://lists.webkit.org/pipermail/webkit-wpe/2024-February/000638.html).

# Placas alternativas ao Raspberry Pi 4 (01/12/2026)

Objetivo: achar placas de custo menor ou igual com desempenho igual ou melhor
que o Pi 4, para rodar a versão light do Comunica.

## Método (o mesmo do SIMULACAO-RASPBERRY.md)

- A força de cada placa vem de benchmarks públicos (Geekbench 6). A referência
  é o Pi 4: cerca de 300 pontos num núcleo e cerca de 700 em todos.
- Cada placa foi simulada neste computador (Ryzen 7 5825U), limitando a CPU
  e a memória do Chrome e da voz Piper ao equivalente dela. Assim os números
  são comparáveis entre si.
- Rodadas repetidas variaram até 2 vezes nos tempos de troca de tela (veja o Pi 4
  nas duas simulações). Por isso, leia os resultados por **faixa**, não pelo
  número exato.

## Resultado

| Placa | Chip | Força vs Pi 4 | Abrir o app | Troca de tela (média / pior) | Voz: frase curta / longa | Preço no Brasil |
|---|---|---|---|---|---|---|
| Orange Pi Zero 3 (4 GB) | Allwinner H618, 4× A53 | ~50–60 % | 3,3–7,4 s | 0,65 s / 2,7 s | **2,1 s / 8,3 s** | R$ 300–540 |
| Orange Pi 3B (4 GB) | Rockchip RK3566, 4× A55 | ~60–75 % | 4,9–5,8 s | 0,5–1,1 s / 3,3 s | 1,1 s / 3,8 s | ~R$ 720 (com fonte) |
| Radxa Rock 3C | RK3566 (igual à 3B) | ~60–75 % | igual à 3B | igual à 3B | igual à 3B | US$ 39 + importação; R$ 893 (2 GB) numa loja |
| TV box S905X3 (4 GB) + Armbian | Amlogic S905X3, 4× A55 | ~60–75 % | igual à 3B* | igual à 3B* | igual à 3B* | R$ 224–500 |
| **Raspberry Pi 4 (4 GB)** — referência | BCM2711, 4× A72 | 100 % | 1,7–3,2 s | 0,13–0,29 s / 0,2–1,1 s | 0,8 s / 2,2 s | placa R$ 560–650; kit R$ 665–975 |
| **HP t630 usado** (thin client) | AMD GX-420GI, 4 núcleos x86 | ~100–130 % | ≈ Pi 4* | ≈ Pi 4* | 0,6 s / 2,5 s | **R$ 170–400** (básico); R$ 760–800 com 8 GB e SSD |
| **Orange Pi 5 (4 GB)** | Rockchip RK3588S, 8 núcleos | ~300 % (≈ Pi 5 ou mais) | 0,5–0,7 s | 0,03–0,07 s / 0,4 s | 0,2 s / 0,5 s | R$ 1.000–1.270 |

\* Estimado pela força do chip; não foi simulado à parte.

Memória: todas ficaram entre 230 e 320 MB para o Chrome com o app, então
4 GB sobram em qualquer uma.

## Conclusões

**Descartar:**
- **Orange Pi Zero 3:** é a mais barata, mas a voz demora até 8 s numa frase
  longa e algumas telas levam quase 3 s. Não serve para comunicação.
- **Orange Pi 3B e Radxa Rock 3C:** são mais fracas que o Pi 4 e não saem mais
  baratas.
- **TV box com Armbian:** é barata, mas o suporte a Linux é instável (depende
  do modelo da caixa) e o desempenho é o mesmo da 3B. Arriscado para um produto.

**Boas opções:**
1. **HP t630 usado:** é o menor custo com desempenho de Pi 4 ou um pouco melhor.
   Por ser um PC x86, roda Chrome ou Edge e o Piper sem adaptação, e já vem com
   caixa, armazenamento e, em geral, fonte.
   - Contras: é usado (cada unidade é diferente, sem garantia), é maior que uma
     placa, precisa de monitor ou tela de toque à parte, a fonte é de 19,5 V
     (confirme se vem junto) e gasta um pouco mais de energia (~10–15 W).
2. **Raspberry Pi 4 (4 GB):** é a escolha nova mais segura. Tem o melhor suporte,
   a tela de toque oficial e muita documentação. Continua sendo a referência.
3. **Orange Pi 5:** só se a IA local for rodar na mesma placa. Tem desempenho de
   Pi 5 ou melhor por um preço menor que o do Pi 5 com 8 GB. O sistema é Armbian
   ou Ubuntu da fabricante, com menos suporte que o do Raspberry, e para a IA
   vale a versão de 8 GB.

**Sugestão para os testes:** comprar um HP t630 usado (R$ 200–400) e um kit
Raspberry Pi 4 com 4 GB, e testar os dois. Com isso dá para decidir entre o mais
barato e o mais compacto.

## Limites

- A simulação roda em x86. Placas ARM podem ir um pouco melhor ou pior no Chrome
  e no Piper, e as rodadas variam até 2 vezes.
- Não testa a placa de vídeo, o aquecimento nem a velocidade do armazenamento.
- Os preços são de anúncios sem data e mudam rápido. Os do t630 são de usados.

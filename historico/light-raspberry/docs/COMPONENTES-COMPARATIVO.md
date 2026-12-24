# Comparativo geral de aparelhos para o Comunica light (01/12/2026)

Pergunta: que aparelhos têm desempenho **igual ou melhor que o Raspberry Pi 4**
com o menor custo possível?

## Como comparar de forma coerente

- **Régua única:** Geekbench 6 (média de resultados públicos), com o Pi 4 como
  base: ~300 pontos num núcleo e ~700 em todos.
- **Faixas simuladas** (mesmo método do SIMULACAO-RASPBERRY.md, Chrome e Piper
  com a CPU limitada neste PC):

| Faixa | Placa simulada | Troca de tela | Voz (curta / longa) |
|---|---|---|---|
| A — abaixo do Pi 4 | Orange Pi Zero 3 / 3B | 0,5–1,1 s (pior: até 3,3 s) | 1,1–2,1 s / 3,8–8,3 s |
| **B — igual ao Pi 4** | Pi 4 | 0,13–0,29 s | 0,8 s / 2,2 s |
| C — Pi 5 | Pi 5 | ~0,08 s | 0,3 s / 1,3 s |
| D — acima do Pi 5 | Orange Pi 5 | 0,03–0,07 s | 0,2 s / 0,5 s |

  Cada aparelho abaixo foi colocado na faixa que corresponde à força do chip
  dele. Os que não têm faixa própria foram **estimados**, não simulados um a um.

## Tabela geral

Preços em reais, de anúncios sem data. "Usado" = mercado de segunda mão.

| Tipo | Aparelho | Chip | Geekbench 6 (1 / todos) | vs Pi 4 | Faixa | Preço | O que já vem |
|---|---|---|---|---|---|---|---|
| Placa | Orange Pi Zero 3 (4 GB) | Allwinner H618 | ~140 / ~400 | ~50 % | A | 300–540 | só a placa |
| Placa | Orange Pi 3B (4 GB) | RK3566 | 165–200 / 460–560 | ~65 % | A | ~720 | placa + fonte |
| TV box + Armbian | S905X3 (4 GB) | Amlogic S905X3 | ≈ RK3566 | ~65 % | A* | 224–500 | caixa, fonte, eMMC |
| **Placa** | **Raspberry Pi 4 (4 GB)** | BCM2711 | 260–340 / 610–720 | 100 % | **B** | kit 665–975 | kit: caixa, fonte, cabo |
| **Thin client usado** | **HP t630** | AMD GX-420GI | ~300–400 / ~750* | 100–130 % | **B*** | **170–400** | caixa, SSD, quase sempre fonte |
| Mini PC novo | Celeron N4020 (4 GB) | 2 núcleos | 341–402 / 542–722 | single ≈, multi ~85 % | B/A* | 970–1.050 | caixa, SSD, fonte, Wi-Fi |
| Thin client usado | Dell Wyse 5070 | Celeron J4105 / J5005 | 323–352 / 926–1.078 | ~130 % | B* | 800–1.500 | caixa, SSD, fonte |
| Mini PC novo | Celeron J4125 | 4 núcleos | ≈ J4105 | ~130 % | B* | 1.130–1.500 | caixa, SSD, fonte |
| **Tablet Android novo** | **Samsung Galaxy Tab A9 (4 GB, Wi-Fi)** | MediaTek Helio G99 | 712–733 / 1.875–2.047 | ~250 % | C* | **790–890** | **tela de toque 8,7", bateria, som** |
| Placa | Raspberry Pi 5 (4 GB) | BCM2712 | 764–900 / 1.590–2.190 | ~250 % | C | placa 730–1.560 | só a placa |
| Computador-teclado | Raspberry Pi 500 | BCM2712 | ≈ Pi 5 | ~250 % | C | 2.468–2.598 | teclado, caixa |
| Placa | Orange Pi 5 (4 GB) | RK3588S | ~900 / 2.600–3.200 | ~300 % | D | 1.000–1.270 | só a placa |
| Mini PC novo | Intel N100 (8 GB) | 4 núcleos | ~1.220 / ~3.130 | ~400 % | D* | 1.300–2.000 | caixa, SSD, fonte, Wi-Fi |
| Mini PC usado | Lenovo M710q / M720q tiny | Core i3/i5 6ª–9ª ger. | bem acima do N100* | >400 % | D* | 1.260–2.300 | caixa, SSD, fonte |
| Mini PC usado | Dell OptiPlex 3020 micro | Core i5 4ª ger. | ≈ N100* | ~300 % | D* | 600–1.300 | caixa, HD/SSD, fonte |

\* Estimado pela força do chip. Os demais estão na faixa que foi simulada.

## O que cada tipo exige do Comunica

| Tipo | Roda a versão light como está? | Observação |
|---|---|---|
| Placas ARM (Raspberry, Orange Pi) | **Sim** | `servidor_light.py` + Chromium em tela cheia + Piper |
| Mini PC / thin client (x86) | **Sim** | Também roda o Edge, com vozes naturais da Microsoft |
| Tablet Android | **Com adaptações** | Sem o servidor Python: o app roda no Chrome, com a voz do Android (Google pt-BR offline, de boa qualidade). O joystick precisa virar controle Bluetooth (o app já aceita gamepad). A IA local teria que ficar em outra máquina. O site precisa ser servido de algum lugar (internet ou Termux). |
| TV box | Arriscado | O Linux depende do modelo exato da caixa e as atualizações são instáveis |

## Recomendação por objetivo

| Objetivo | Escolha | Custo |
|---|---|---|
| **Menor custo com desempenho de Pi 4** | **HP t630 usado** | R$ 170–400 + tela |
| **Melhor custo com tela já incluída** | **Galaxy Tab A9 (novo)** — desempenho de Pi 5 | R$ 790–890 tudo incluso, mas exige adaptar o app |
| Placa nova, compacta e com mais suporte | Raspberry Pi 4 (4 GB), em kit | R$ 665–975 + tela |
| Aparelho novo com garantia, pronto para usar | Mini PC Celeron N4020 ou J4125 | R$ 970–1.500 + tela |
| Se a IA local rodar no mesmo aparelho | Orange Pi 5 (8 GB) ou mini PC N100 | R$ 1.000–2.000 + tela |

**Descartar:** Orange Pi Zero 3 e 3B, Radxa Rock 3C e TV box (faixa A: voz lenta
e telas de até 3 s). Raspberry Pi 500 (caro para o que entrega). Pi 5 só se a IA
for local.

**Para comparar no teste real (o que eu compraria):**
1. HP t630 usado: o mais barato.
2. Kit Raspberry Pi 4 com 4 GB: a referência.
3. Opcional: um Galaxy Tab A9, se a equipe aceitar a adaptação para Android. É
   o único que já vem com tela, bateria e som.

## Limites

- Os scores do Geekbench variam de 5 a 15 % entre sites e de uma rodada para outra.
- Os aparelhos marcados com \* não foram simulados à parte.
- Preços são de anúncios sem data; os de usados variam muito de uma unidade
  para outra (confira RAM, armazenamento e se a fonte vem junto).
- A simulação roda em x86 e não mede a placa de vídeo, o aquecimento nem o armazenamento.

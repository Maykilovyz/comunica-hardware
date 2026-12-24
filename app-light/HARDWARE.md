# Hardware para o Comunica light — resumo

Pesquisa e simulações de 01/12/2026. Os preços são de anúncios no Brasil, sem data, e mudam rápido: confira antes de comprar.

## 1. O que o Comunica light precisa

| Parte | Exige |
|---|---|
| App (Sênior `index.html` e Júnior `infantil.html`) | Navegador Chromium em tela cheia; ~250 MB de RAM com o app aberto |
| `servidor_light.py` (site + joystick + voz) | Python; ~184 MB com a voz carregada |
| Voz Piper `pt_BR-faber-medium` | CPU; funciona offline |
| Joystick ESP32-C3 SuperMini | Uma porta USB |
| IA local (opcional, no lugar do Gemini) | Muita RAM e CPU; melhor numa segunda placa |
| Total no aparelho | ≈ **1,3 a 1,8 GB de RAM** (sistema + Chromium + servidor) |

A versão light tirou o rastreamento ocular e reduziu as imagens: o projeto caiu de 77 MB para 9 MB, e o Chrome com o app foi de ~480 MB para ~250 MB.

## 2. Como foi simulado

- **Régua de força:** Geekbench 6. O Raspberry Pi 4 é a base (~300 pontos num núcleo, ~700 em todos).
- **Simulação:** no PC (Ryzen 7 5825U), o Chrome e o Piper rodaram dentro de um cgroup (`systemd-run` com `CPUQuota` e `MemoryMax`) limitado à força de cada placa. Exemplos: Pi 4 = 15 % de um núcleo; Pi 5 = 43 %; Orange Pi Zero 3 = 8 %.
- **Medições:** tempo para abrir o app (mediana de 3), troca entre as 11 telas, memória e tempo para gerar cada fala.
- **Limites:** não mede a placa de vídeo, o aquecimento nem o armazenamento; roda em x86; repetições variaram até 2×. Leia os números por **faixa**.

## 3. Faixas de desempenho simuladas

| Faixa | Exemplo | Abrir o app | Trocar de tela | Voz: curta / longa | Veredito |
|---|---|---|---|---|---|
| A — abaixo do Pi 4 | Orange Pi Zero 3 / 3B | 3–7 s | 0,5–1,1 s (pior 3,3 s) | 1,1–2,1 s / 3,8–8,3 s | ❌ lento |
| **B — Pi 4** | Raspberry Pi 4 | 1,7–3,2 s | 0,13–0,29 s (pior 0,6–1,1 s) | 0,8 s / 2,2 s | ✅ roda |
| C — Pi 5 | Raspberry Pi 5 | 0,4 s | ~0,08 s | 0,3 s / 1,3 s | ✅ com folga |
| D — acima do Pi 5 | Orange Pi 5 | 0,5–0,7 s | 0,03–0,07 s | 0,2 s / 0,5 s | ✅ dá para a IA local |

A **versão original** num Pi 4 simulado abria em 3,9–6,7 s, com telas de até 3,2 s. A versão light resolveu isso.

## 4. Aparelhos comparados

\* = encaixado na faixa pela força do chip, sem simulação própria.

| Aparelho | Chip | vs Pi 4 | Faixa | Preço (R$) | Já vem com | Situação |
|---|---|---|---|---|---|---|
| Orange Pi Zero 3 (4 GB) | H618 | ~50 % | A | 300–540 | só a placa | ❌ |
| Orange Pi 3B / Radxa Rock 3C | RK3566 | ~65 % | A | ~720 | placa (+fonte) | ❌ |
| TV box S905X3 + Armbian | S905X3 | ~65 % | A* | 224–500 | caixa, fonte | ❌ Linux instável |
| **Raspberry Pi 4 (4 GB)** | BCM2711 | 100 % | B | placa 560–650 · kit 665–975 | kit: caixa, fonte, cabo | ✅ referência |
| **HP t630 usado** | GX-420GI (x86) | 100–130 % | B* | **170–400** | caixa, SSD, quase sempre fonte | ✅ **menor custo** |
| Mini PC Celeron N4020 (novo) | 2 núcleos x86 | ≈ 85–100 % | B/A* | 970–1.050 | caixa, SSD, fonte, Wi-Fi | ✅ com garantia |
| Dell Wyse 5070 usado / mini PC J4125 | J4105/J4125 | ~130 % | B* | 800–1.500 | caixa, SSD, fonte | ✅ |
| **Galaxy Tab A9 (novo)** | Helio G99 | ~250 % | C* | **790–890** | **tela de toque, bateria, som** | ✅ exige adaptar o app |
| Raspberry Pi 5 (4 GB / 8 GB) | BCM2712 | ~250 % | C | 730–1.560 / 1.700–2.630 | só a placa | ✅ só para IA local |
| Raspberry Pi 500 | BCM2712 | ~250 % | C | 2.468–2.598 | teclado, caixa | ❌ caro |
| Orange Pi 5 (4 GB) | RK3588S | ~300 % | D | 1.000–1.270 | só a placa | ✅ para IA local |
| Mini PC Intel N100 (8 GB) | N100 | ~400 % | D* | 1.300–2.000 | caixa, SSD, fonte, Wi-Fi | ✅ para IA local |
| Lenovo M720q / OptiPlex micro usados | Core i3/i5 | 300–400 %+ | D* | 600–2.300 | caixa, SSD, fonte | ✅ sobra força |

**Compatibilidade:**
- Placas ARM e PCs x86 rodam a versão light como está. Os x86 também rodam o Edge, que tem vozes naturais.
- O tablet Android precisa de adaptação: usa a voz do Android, o joystick vira controle Bluetooth e a IA local fica em outro aparelho.

## 5. Recomendação

| Objetivo | Escolha | Custo |
|---|---|---|
| Menor custo com desempenho de Pi 4 | **HP t630 usado** | R$ 170–400 + tela |
| Melhor custo com tela já incluída | **Galaxy Tab A9** | R$ 790–890 (exige adaptação) |
| Placa nova, compacta e com mais suporte | **Raspberry Pi 4 (4 GB), em kit** | R$ 665–975 + tela |
| IA local no mesmo aparelho | Orange Pi 5 (8 GB) ou mini PC N100 | R$ 1.000–2.000 + tela |

**Compra para os testes:** um HP t630 usado mais um kit Raspberry Pi 4 com 4 GB, cerca de **R$ 900 a 1.400** no total. Acrescente um Galaxy Tab A9 se a equipe aceitar a versão para tablet.

## 6. Orçamento de um aparelho completo (Pi 4)

| Item | R$ |
|---|---|
| Raspberry Pi 4 (4 GB) | 560–650 |
| Fonte oficial de 15,3 W | 55–167 |
| microSD de 64 GB, classe A2 | 93–155 |
| Caixa com cooler | 50–100* |
| Tela de toque de 7" | 400–1.000 |
| Caixa de som | 50–100* |
| ESP32-C3 SuperMini + joystick | 35–70 |
| **Total** | **≈ 1.250–2.250** |

\* Estimativa, sem pesquisa de preço. Placas com selo Anatel custam quase o dobro (Pi 4: R$ 1.050–1.500); o selo importa para vender ou distribuir o aparelho.

## 7. O que medir no primeiro teste real

1. Tempo do botão de ligar até o app aberto.
2. Trocar todas as telas dos dois perfis.
3. Tempo de cada fala (meta: menos de 1 s nas frases curtas).
4. Temperatura depois de 15 minutos de uso: `vcgencmd measure_temp` no Raspberry.
5. Memória livre: `free -h`.
6. Joystick, som e tela de toque.

**Melhoria sugerida pela simulação:** guardar as falas já geradas (cache) e pré-gerar as palavras dos botões, para eliminar a espera da voz no Pi 4.

## 8. Fontes principais

- Desempenho:
  - [Raspberry Pi – benchmarks do Pi 5](https://www.raspberrypi.com/news/benchmarking-raspberry-pi-5/)
  - [Geekbench – RK3566 vs Pi 4](https://browser.geekbench.com/v6/cpu/compare/1295218?baseline=2172216)
  - [Geekbench – RK3588S vs Pi 4](https://browser.geekbench.com/v5/cpu/compare/11553784?baseline=11371316)
  - [Geekbench – Celeron N4020](https://browse.geekbench.ca/processors/intel-celeron-n4020)
  - [Geekbench – Celeron J4105](https://browser.geekbench.com/processors/2350)
  - [CPU-Monkey – N100 vs N5095](https://www.cpu-monkey.com/en/compare_cpu-intel_processor_n100-vs-intel_celeron_n5095)
  - [CPU-Monkey – GX-420GI](https://www.cpu-monkey.com/en/cpu-amd_gx_420gi)
  - [Nanoreview – Helio G99](https://nanoreview.net/en/soc/mediatek-helio-g99)
- Raspberry Pi:
  - [RoboCore](https://www.robocore.net/raspberry-pi)
  - [Mercado Livre – Pi 4](https://www.mercadolivre.com.br/raspberry-pi-4-modelo-b-de-4-gb-de-ram/p/MLB33005781)
  - [Mercado Livre – Pi 5](https://www.mercadolivre.com.br/raspberry-pi-5-4gb-sem-acessorios/p/MLB34101441)
  - [NextPi – kits Pi 4](https://www.nextpi.com.br/loja/kit-raspberry-pi-4-4gb-c-case-cooler-fonte-e-dissipadores-64gb/)
  - [RoboCore – Touch Display 2](https://www.robocore.net/acessorios-raspberry-pi/raspberry-pi-touch-display-2)
  - [Kalunga – microSD](https://www.kalunga.com.br/prod/cartao-de-memoria-micro-sd-64gb-com-adaptador-a2-sdsqxah-sandisk-bt-1-un/259492)
- Alternativas:
  - [Mercado Livre – Orange Pi Zero 3](https://lista.mercadolivre.com.br/orange-pi-zero-3)
  - [Amazon – Orange Pi 3B](https://www.amazon.com.br/Orange-Pi-3B-computador-desenvolvimento/dp/B0CDQ7HSXG)
  - [Amazon – Orange Pi 5](https://www.amazon.com.br/orange-pi-5/s?k=orange+pi+5)
  - [Mercado Livre – HP T620/T630](https://lista.mercadolivre.com.br/thin-client-hp-t620)
  - [OLX – Dell Wyse](https://www.olx.com.br/anuncios/dell-wyse)
  - [Gigantec – Mini PC N4020](https://www.gigantec.com.br/mini-pc-intel-dual-core-n4020-4gb-ssd-240gb-intel-graphics-600-certo-pc-compact-intel-1003-pw.html)
  - [Mercado Livre – Mini PC N100](https://lista.mercadolivre.com.br/mini-pc-intel-n100)
  - [Buscapé – Galaxy Tab A9](https://www.buscape.com.br/busca/samsung+galaxy+a9+tab)
  - [Mercado Livre – ThinkCentre M720q](https://lista.mercadolivre.com.br/thinkcentre-m720q)
  - [Mercado Livre – ESP32-C3](https://www.mercadolivre.com.br/esp32-c3-mini-placa-de-desenvolvimento-esp32-supermini/p/MLB2043443642)

Detalhes completos: `SIMULACAO-RASPBERRY.md`, `PLACAS-ALTERNATIVAS.md` e `COMPONENTES-COMPARATIVO.md`.

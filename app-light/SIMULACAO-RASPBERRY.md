# Simulação do Comunica num Raspberry Pi (01/12/2026)

Objetivo: prever se a versão light roda bem num Raspberry Pi antes de comprar
placas, para não fazer testes desnecessários.

## Como foi simulado

- Computador usado: AMD Ryzen 7 5825U (16 threads), Linux.
- Diferença de força medida em benchmarks públicos (Geekbench 6):
  - Pi 4: cerca de 5,5 a 7 vezes mais lento por núcleo e 9 a 11 vezes no total.
  - Pi 5: cerca de 2,1 a 2,4 vezes mais lento por núcleo e 3 a 4 vezes no total.
- **Navegador:** Chrome sem janela (headless, sem placa de vídeo), preso num
  cgroup do Linux com limite de CPU e de memória:
  - Pi 4 → 15 % de um núcleo do PC, 3,2 GB de RAM;
  - Pi 5 → 43 % de um núcleo do PC, 3,2 GB de RAM.
  Esse limite é **pessimista**: as placas têm 4 núcleos, e aqui o Chrome inteiro
  divide o equivalente a um só.
- **Voz Piper:** mesma técnica, limitando aos 4 primeiros núcleos com a força
  total de cada placa (Pi 4 → 171 %, Pi 5 → 378 %).
- Cada abertura foi medida 3 vezes (mediana), sem cache, com o site servido localmente.
- A comparação é com a versão original (ramo `main`, de 28/10).

## Resultados

### Abrir o app (segundos até a tela responder / até carregar tudo)

| Placa simulada | Sênior light | Sênior original | Júnior light | Júnior original |
|---|---|---|---|---|
| PC (sem limite) | 0,5 / 1,2 | 0,5 / 1,2 | 0,2 / 0,8 | 0,8 / 2,3 |
| Pi 5 | 0,4 / 1,3 | 0,7 / 1,2 | 0,4 / 0,9 | 1,4 / 2,0 |
| **Pi 4** | **1,7 / 2,3** | 3,9 / 5,1 | **2,9 / 3,4** | 6,7 / 9,5 |

### Trocar de tela (média / pior caso, em milissegundos)

| Placa simulada | Sênior light | Sênior original | Júnior light | Júnior original |
|---|---|---|---|---|
| PC | 33 / 50 | 32 / 41 | 31 / 37 | 35 / 57 |
| Pi 5 | 81 / 399 | 85 / 419 | 33 / 38 | 108 / 802 |
| **Pi 4** | **154 / 298** | 503 / 3.005 | **254 / 601** | 656 / 3.203 |

Abaixo de 300 ms a troca parece imediata; acima de 1 s, parece travada.

### Voz Piper (segundos para gerar a fala)

| Frase | PC | Pi 5 | Pi 4 |
|---|---|---|---|
| "Eu quero água." (1,2 s de áudio) | 0,05 | 0,3 | 0,8 |
| "Eu preciso ir ao banheiro, por favor." (2,2 s) | 0,09 | 0,6 | 1,2 |
| Frase longa, com 71 letras (4,3 s) | 0,19 | 1,3 | 2,2 |

Voz `pt_BR-faber-medium`. A voz `pt_BR-edresson-low` não foi mais rápida (o
arquivo tem o mesmo tamanho) e avisou que não conhece o símbolo do til (`̃`),
o que pode estragar os sons nasais. Fique com a faber.

### Memória

| Parte | Pico medido |
|---|---|
| Chrome com o app (um perfil aberto) | light **~250 MB**, original ~480 MB |
| Chrome abrindo as 4 páginas em sequência | ~920–980 MB |
| Servidor light com a voz Piper carregada | ~184 MB |

Previsão de uso no aparelho, com o Raspberry Pi OS com área de trabalho: cerca de 0,5–0,7 GB do
sistema + 0,6–0,9 GB do Chromium em tela cheia (com o processo de vídeo) + 0,2 GB
do servidor ≈ **1,3 a 1,8 GB**.

## Previsão

| Placa | Veredito para a versão light |
|---|---|
| **Pi 4 com 4 GB** | **Roda.** Abre em cerca de 2–3 s; trocas de tela de 0,15–0,25 s (no pior caso, 0,6 s); voz em 0,8–2,2 s. Sobra memória. |
| Pi 4 com 2 GB | Provavelmente roda, mas no limite de memória. Não recomendado. |
| Pi 5 com 4 GB | Roda com folga. Voz 2 a 3 vezes mais rápida. Só vale se a IA local for rodar na mesma placa (aí, 8 GB). |
| Versão original no Pi 4 | Fica lenta: algumas trocas de tela levam 3 s. |

**Compra recomendada para os testes: um kit Raspberry Pi 4 com 4 GB.**

## Melhorias que a simulação sugere

1. **Guardar as falas já geradas** (cache) no `servidor_light.py`: palavras e
   frases repetidas tocariam na hora, tirando 0,8–2 s de espera no Pi 4.
2. Gerar com antecedência as palavras dos botões (eu, você, quero…) na
   primeira vez que o servidor liga.
3. A tela Configurações e o Desafio são as mais pesadas; dá para investigar depois.

## O que a simulação NÃO cobre (testar na placa)

- Placa de vídeo do Pi (VideoCore): o teste rodou sem aceleração de vídeo.
- Aquecimento: o Pi 4 sem cooler reduz a velocidade quando esquenta.
- Velocidade do cartão microSD (afeta o tempo para ligar).
- Saída de som, tela de toque e joystick ESP32 de verdade.
- Um modelo de IA local real.

Checklist para o primeiro teste na placa: tempo para ligar até o app abrir,
trocar todas as telas dos dois perfis, tempo de cada fala, temperatura
(`vcgencmd measure_temp`) depois de 15 minutos de uso e memória livre (`free -h`).

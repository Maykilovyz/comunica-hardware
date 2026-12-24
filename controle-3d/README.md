# Controle em 3D

Uma página para ver o controle de joystick por dentro: dá para girar, separar as peças e ler a ficha técnica de cada uma.

**[Abrir o visualizador](https://maykilovyz.github.io/comunica-hardware/controle-3d/)**

[![Controle com as peças separadas: carcaça, bateria, placa de expansão, ESP32-C3 e joystick](../docs/controle-aberto.png)](https://maykilovyz.github.io/comunica-hardware/controle-3d/)

- **Situação:** pronto.
- **Feito com:** three.js e um modelo feito no Blender.
- **Liga com:** [`controle/`](../controle/), onde estão o firmware e as ligações.

> O modelo mostra a bateria, prevista para o uso sem fio. Hoje o controle funciona **pelo cabo USB**, e o Bluetooth está em desenvolvimento.

## Componentes

| Componente | Função |
|---|---|
| ESP32-C3 SuperMini | Microcontrolador (RISC-V 160 MHz, Wi-Fi e Bluetooth 5 LE) |
| Placa de expansão | Fileiras G · V · S para cada GPIO, regulador AMS1117-3.3, entrada JST |
| Analógico | Joystick de 2 eixos (VRx, VRy) com botão (SW) |
| Bateria Li-Po 850 mAh | 3,7 V com circuito de proteção |
| Carcaça | Duas metades (frontal e traseira) |

## Como usar

- **Arrastar:** gira a câmera · **botão direito:** move · **rolar:** zoom
- **Explodir vista / Fechar vista** ou a barra **Abertura** para abrir parcialmente
- **Clique numa peça** (ou na lista) para ver as especificações; **Isolar peça** destaca só ela
- Atalhos: `E` abre/fecha, `R` recentraliza, `Esc` fecha a ficha

## Rodar localmente

O modelo é carregado via `fetch`, então a página precisa de um servidor (não abre direto do arquivo):

```bash
python3 -m http.server 8765
```

Depois abra <http://localhost:8765>.

## Arquivos

- `index.html` — a página (three.js r169 via CDN, sem build)
- `controle.glb` — o modelo 3D: 14 peças móveis com os dados da vista explodida em `extras`
- `controle-aberto.webp` — a foto que aparece quando o navegador não consegue mostrar o 3D

Modelo feito no Blender a partir do STL da montagem.

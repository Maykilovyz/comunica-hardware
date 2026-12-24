# Preparar o computador

Para compilar, testar, trocar palavras ou gravar vozes. Os passos foram feitos no Ubuntu. Tudo que é grande fica fora do repositório, em `~/Projetos/sf3000`.

## 1. Pastas e programas

```sh
sudo apt install gcc make ffmpeg qemu-user-static hunspell-pt-br python3-venv
mkdir -p ~/Projetos/sf3000/{fontes,simbolos,vozes-modelo,construcao,toolchain,ferramentas}
cd ~/Projetos/sf3000
cp "$(command -v qemu-mipsel-static)" ferramentas/
python3 -m venv .venv
.venv/bin/pip install piper-tts pyworld-prebuilt pillow resvg-py spylls pygame-ce numpy
```

## 2. Compilador do console

O [sf3000_toolchain_v0.1](https://github.com/game-de-it/sf3000/releases/tag/sf3000_toolchain_v0.1) tem 1,3 GB. Extraia e rode uma vez o ajuste de caminhos:

```sh
tar -xzf ~/Downloads/mipsel-buildroot-linux-gnu_sdk-buildroot.tar.gz -C toolchain
toolchain/mipsel-buildroot-linux-gnu_sdk-buildroot/relocate-sdk.sh
```

## 3. Letras, voz e dicionário

```sh
G=https://raw.githubusercontent.com/google/fonts/main/ofl
curl -L "$G/atkinsonhyperlegiblenext/AtkinsonHyperlegibleNext%5Bwght%5D.ttf" -o fontes/AtkinsonHyperlegibleNext.ttf
curl -L "$G/baloo2/Baloo2%5Bwght%5D.ttf" -o fontes/Baloo2.ttf

V=https://huggingface.co/rhasspy/piper-voices/resolve/main/pt/pt_BR/faber/medium
curl -L "$V/pt_BR-faber-medium.onnx" -o vozes-modelo/pt_BR-faber-medium.onnx
curl -L "$V/pt_BR-faber-medium.onnx.json" -o vozes-modelo/pt_BR-faber-medium.onnx.json
curl -L https://raw.githubusercontent.com/hermitdave/FrequencyWords/master/content/2018/pt_br/pt_br_50k.txt -o vozes-modelo/pt_br_50k.txt
```

## 4. Gerar tudo

Daqui em diante, dentro da pasta `app-light`:

```sh
S=~/Projetos/sf3000; PY=$S/.venv/bin/python

make            # programa do console
make pc         # programa para testar no computador
$PY ferramentas/gerar_imagens.py $S/fontes/AtkinsonHyperlegibleNext.ttf ../interface/img/logo.webp $S/construcao/imagens
$PY ferramentas/gerar_vozes.py --modelo $S/vozes-modelo/pt_BR-faber-medium.onnx --saida $S/construcao/vozes \
    --cache $S/vozes-cache --frequencia $S/vozes-modelo/pt_br_50k.txt --processos 4
```

A primeira gravação faz 16 mil falas e demora. Depois, só o que mudou é refeito.

## 5. Testar

```sh
$PY testes/testar.py --obra $S/construcao
```

Com `--fotos PASTA`, ele salva as telas. Com `--so "varredura"`, roda só os testes com esse trecho no nome.

**No processador do console.** Os testes marcados com "–" precisam das bibliotecas do console: copie a pasta `lib` do sistema dele para `$S/raiz-qemu/lib` e acrescente `--qemu $S/ferramentas/qemu-mipsel-static --raiz $S/raiz-qemu`. Essas bibliotecas são do fabricante e não estão neste repositório.

**Comparar antes de decidir.** Três medidores ajudam a saber se uma mudança melhorou o programa:

| Ferramenta | O que responde |
|---|---|
| `testes/esforco.py` | Quantos gestos custa cada fala de um dia comum. Use depois de mudar as palavras |
| `testes/velocidade.py` | Quanto tempo leva para refazer a imagem, em duas ou mais compilações |
| `testes/iguais.py` | Se duas compilações mostram a mesma imagem, toque a toque. Use ao arrumar o código por dentro |

**O instalador.** `testes/testar_instalador.sh` imita um cartão e também precisa da cópia do sistema do console, em `$S/sistema-sf3000`, e do `sf3000.py` que confere os arquivos dela. Nenhum dos dois está aqui.

## Mudar as palavras

Edite `dados/palavras.txt` (adulto) ou `dados/palavras-infantil.txt`. As regras estão no começo de `palavras.txt`. Depois:

1. rode o `gerar_vozes.py` do passo 4;
2. rode `make` e os testes;
3. instale no cartão.

Para gravar também as palavras que a pessoa guardou no console, acrescente `--minhas CARTAO/comunica/minhas-palavras*.txt`. **Nomes de pessoas ficam só no cartão:** não ponha nas listas do repositório, que é público.

## Mudar os símbolos

Acrescente a linha em `ferramentas/simbolos.txt` e rode:

```sh
$PY ferramentas/baixar_simbolos.py $S/simbolos
$PY ferramentas/gerar_recursos.py $S/fontes $S/simbolos dados/recursos.bin
make && make pc
```

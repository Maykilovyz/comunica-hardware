#!/usr/bin/env python3
"""Refaz as imagens de docs/imagens/ com o programa de verdade. Rode depois de mudar alguma tela.
uso: fotos_docs.py OBRA        (OBRA tem bancada-pc, comunica-pc.so e vozes/)
"""
import concurrent.futures as cf
import os
import pathlib
import subprocess
import sys
import tempfile

from PIL import Image

OBRA = pathlib.Path(sys.argv[1]).expanduser().resolve()
SAIDA = pathlib.Path(__file__).resolve().parent.parent / "docs/imagens"
EU, EU_QUERO = ["b", "b", "j CIMA", "b"], ["b", "b", "j CIMA", "b", "j CIMA", "b"]
INF = ["b", "b", "j DIR", "b", "j CIMA", "b"]  # "Eu Quero" na Roda de 4
MENU = ["j DIR", "w 20", "j DIR", "j BAIXO", "b"]
FOTOS = {  # nome: (versão, ajustes, gestos depois da abertura)
    "adulto-roda": ("adulto", "", EU_QUERO), "adulto-simbolos": ("adulto", "claro=1 figuras=1", EU_QUERO),
    "adulto-rapidas": ("adulto", "", ["b"]), "adulto-frases": ("adulto", "", ["j DIR", "w 20", "j DIR", "b"]),
    "adulto-falando": ("adulto", "", EU_QUERO + ["j BAIXO", "b", "j CIMA", "b", "w 5"]), "adulto-menu": ("adulto", "", MENU),
    "adulto-chamar": ("adulto", "", ["j CIMA", "w 20", "j CIMA", "b", "w 5"]),
    "adulto-escrever": ("adulto", "", MENU + ["b", "b"]), "ajuda": ("adulto", "", MENU + ["j BAIXO", "j DIR", "b"]),
    "modo-carrossel": ("adulto", "modo=3 figuras=1", ["j DIR"]), "escolha-da-versao": (None, "", []),
    "infantil-roda": ("infantil", "", INF), "infantil-prancha": ("infantil", "modo=2", []),
    "infantil-falando": ("infantil", "", INF + ["j DIR", "b", "j CIMA", "b", "w 5"]), "infantil-guri": ("infantil", "xp=330 falas=24 estrelas=4", MENU + ["j DIR", "b"]),
    "infantil-ajustes": ("infantil", "", MENU + ["j BAIXO", "b", "j BAIXO"]),
}


def tira(item):
    nome, (versao, ajustes, gestos) = item
    with tempfile.TemporaryDirectory() as p:
        for f in (OBRA / "vozes").iterdir():
            os.symlink(f, f"{p}/{f.name}")
        if versao:
            pathlib.Path(p, "versao.txt").write_text(versao)
            pathlib.Path(p, "ajustes" + ("-infantil" if versao == "infantil" else "") + ".txt").write_text(ajustes.replace(" ", "\n"))
        subprocess.run([OBRA / "bancada-pc", OBRA / "comunica-pc.so"], input="\n".join(["w 20", "b", *gestos, f"f {p}/x.ppm"]) + "\n", text=True, check=True,
                       env={**os.environ, "COMUNICA_PASTA": p, "ASAN_OPTIONS": "detect_leaks=0"}, stdout=subprocess.DEVNULL)
        Image.open(f"{p}/x.ppm").save(SAIDA / f"{nome}.png", optimize=True)
    return nome


with cf.ThreadPoolExecutor(6) as ex:
    print(*sorted(ex.map(tira, FOTOS.items())), sep="\n")
capa = Image.new("RGB", (1728, 480), "white")
for x, n in ((0, "adulto-roda"), (874, "infantil-roda")):
    capa.paste(Image.open(SAIDA / f"{n}.png"), (x, 0))
capa.save(SAIDA / "capa.png", optimize=True)

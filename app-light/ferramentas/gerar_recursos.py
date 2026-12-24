#!/usr/bin/env python3
"""Junta letras, símbolos e imagens em um arquivo só (recursos.bin), prontos para copiar na tela.

O console não abre fontes nem imagens: ele só diminui as figuras para o tamanho de cada botão.
uso: gerar_recursos.py PASTA_DAS_FONTES PASTA_DOS_SIMBOLOS SAIDA.bin
"""
import io
import pathlib
import struct
import sys

import resvg_py
from PIL import Image, ImageDraw, ImageFont

from baixar_simbolos import tabela

AQUI = pathlib.Path(__file__).resolve().parent
RAIZ = AQUI.parent.parent
FONTES = [("AtkinsonHyperlegibleNext.ttf", 600, 700), ("Baloo2.ttf", 700, 800)]  # adulto e infantil: peso até 28 px, peso acima
TAMANHOS = [20, 24, 28, 34, 42, 60]
LETRAS = [chr(c) for c in range(32, 127)] + [chr(c) for c in range(0xA1, 0x100)] + list("–—‘’“”•…")
TIPOS = ["neutro", "pessoa", "acao", "sentimento", "coisa", "lugar", "conversa"]
MASCARA, COR = 96, 112  # tamanho em que os símbolos ficam guardados
GURI = ["mascote-inicio"] + [f"guri-{n}-transparente" for n in ("curioso", "falante", "explorador", "comunicador", "craque", "mestre", "campeao", "lenda", "supremo")]


def cabe(im, w, h):
    """Tira a sobra transparente e encaixa em w x h, no centro."""
    im = im.convert("RGBA")
    im = im.crop(im.getchannel("A").point(lambda a: 255 * (a > 8)).getbbox())
    k = min(w / im.width, h / im.height)
    im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)
    tela = Image.new("RGBA", (w, h))
    tela.paste(im, ((w - im.width) // 2, (h - im.height) // 2))
    return tela


def adulto(pasta, nome):
    svg = (AQUI.parent / "dados/desenhos" / f"{nome[1:]}.svg" if nome[0] == "@" else pasta / "material" / f"{nome}.svg").read_text()
    im = Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_string=svg, width=MASCARA * 2, height=MASCARA * 2)))).convert("RGBA")
    return im.resize((MASCARA, MASCARA), Image.LANCZOS).getchannel("A").tobytes()


def infantil(pasta, nome):
    partes = [Image.open(pasta / "fluent" / f"{n}.png") for n in nome.split(" + ")]
    if len(partes) == 1:
        return cabe(partes[0], COR, COR)
    tela, m = Image.new("RGBA", (COR, COR)), COR * 68 // 100  # duas pessoas lado a lado, uma um pouco à frente
    for i, p in enumerate(partes):
        p = cabe(p, m, m)
        tela.alpha_composite(p, ((COR - m) * i, (COR - m) // 2 + (6 if i else -6)))
    return tela


def main():
    fontes_, simbolos, saida = map(pathlib.Path, sys.argv[1:4])
    corpo, fontes, figuras = bytearray(), [], []

    def guarda(b):
        corpo.extend(bytes(-len(corpo) % 4))
        corpo.extend(b)
        return len(corpo) - len(b)

    def figura(nome, jeito, tipo, w, h, dados):
        assert len(nome) < 16, nome
        figuras.append((nome.encode(), jeito, w, h, tipo, guarda(dados)))

    for arquivo, leve, forte in FONTES:
        for px in TAMANHOS:
            f = ImageFont.truetype(str(fontes_ / arquivo), px)
            f.set_variation_by_axes([forte if px > 28 else leve])
            altura = round(px * 1.26)
            _, topo, _, base = f.getbbox("H")
            sobra = round(altura / 2 - (topo + base) / 2)  # o meio das maiúsculas fica no meio da linha
            tabela_ = bytearray()
            for ch in sorted(LETRAS):
                x0, y0, x1, y1 = f.getbbox(ch)
                w, h, pos = max(0, x1 - x0), max(0, y1 - y0), 0
                if w and h:
                    im = Image.new("L", (w, h), 0)
                    ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, fill=255)
                    pos = guarda(im.tobytes())
                tabela_ += struct.pack("<HhhHHHI", ord(ch), x0, y0 + sobra, w, h, round(f.getlength(ch) * 64), pos)
            fontes.append((px, altura, len(LETRAS), guarda(tabela_)))

    for nome, tipo, m, fl in tabela():
        t = TIPOS.index(tipo) if tipo != "-" else 0
        figura(nome, 1, t, MASCARA, MASCARA, adulto(simbolos, m))
        if fl:
            figura(nome, 0, t, COR, COR, infantil(simbolos, fl).tobytes())
    light = RAIZ / "historico/light-raspberry/assets/imagens"
    for i, n in enumerate(GURI, 1):
        figura(f"guri{i}", 0, 0, 230, 230, cabe(Image.open(light / f"{n}.png"), 230, 230).tobytes())
    figura("guricabeca", 0, 0, COR, COR, cabe(Image.open(light / "mascote-cabeca.png"), COR, COR).tobytes())
    figura("logo", 0, 0, 440, 130, cabe(Image.open(RAIZ / "interface/img/logo.webp"), 440, 130).tobytes())
    im = Image.open(RAIZ / "interface/img/cena-quarto.webp").convert("RGB")
    k = max(854 / im.width, 480 / im.height)
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    x, y = (im.width - 854) // 2, (im.height - 480) // 2
    rgb = im.crop((x, y, x + 854, y + 480)).tobytes()
    figura("cena", 2, 0, 854, 480, b"".join(struct.pack("<H", (rgb[i] >> 3) << 11 | (rgb[i + 1] >> 2) << 5 | rgb[i + 2] >> 3) for i in range(0, len(rgb), 3)))

    cab = 16 + len(fontes) * 16 + len(figuras) * 28
    b = struct.pack("<4sIII", b"CMR2", len(fontes), len(figuras), cab)
    b += b"".join(struct.pack("<IIII", *f) for f in fontes)
    b += b"".join(struct.pack("<16sHHHHI", *f) for f in figuras)
    saida.write_bytes(b + corpo)
    print(f"{saida}: {len(fontes)} tamanhos de letra, {len(figuras)} figuras, {(len(b) + len(corpo)) / 1e6:.1f} MB")


main()

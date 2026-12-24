#!/usr/bin/env python3
"""Desenha a imagem de ligar (xgame-logo.bmp) e a capa que aparece no menu do console.
uso: gerar_imagens.py FONTE.ttf LOGO.webp PASTA_DE_SAIDA"""
import pathlib
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

ttf, logo, saida = sys.argv[1], Image.open(sys.argv[2]).convert("RGBA"), pathlib.Path(sys.argv[3])
logo = logo.crop(logo.getchannel("A").point(lambda a: 255 * (a > 8)).getbbox())


def arte(w, h, texto):
    im = Image.new("RGB", (w, h), (0x0c, 0x18, 0x24))  # o mesmo fundo da abertura do programa
    d = ImageDraw.Draw(im)
    lw = int(w * .515)
    l = logo.resize((lw, logo.height * lw // logo.width), Image.LANCZOS)
    im.paste(l, ((w - lw) // 2, (h - l.height) // 2 - h // 16), l)
    f = ImageFont.truetype(ttf, h // 17)
    f.set_variation_by_axes([600])
    d.text((w / 2, h * .80), texto, font=f, fill=(0xb9, 0xca, 0xdb), anchor="mm")
    return im


saida.mkdir(parents=True, exist_ok=True)
deitada = arte(854, 480, "Ligando…").transpose(Image.ROTATE_270)  # a tela do console é montada de lado
w, h = deitada.size
corpo = deitada.convert("RGBX").tobytes("raw", "BGRX")
(saida / "xgame-logo.bmp").write_bytes(
    struct.pack("<2sIHHI", b"BM", 54 + len(corpo) + 18, 0, 0, 54) + struct.pack("<IiiHHIIiiII", 40, w, -h, 1, 32, 0, len(corpo) + 2, 2834, 2834, 0, 0) + corpo)
arte(320, 240, "Aperte A para abrir").quantize(128).save(saida / "Comunica.png")

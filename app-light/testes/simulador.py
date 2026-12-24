#!/usr/bin/env python3
"""Abre o Comunica do SF3000 numa janela do computador, com som, para experimentar sem o console.

Setas = joystick esquerdo; Enter ou espaço = confirmar. Controles de videogame USB também funcionam. Esc fecha.
Na primeira vez pergunta quem vai usar (adulto ou infantil). Para perguntar de novo: simulador.py --do-zero
uso: simulador.py [--do-zero] [PASTA_DA_OBRA]
"""
import ctypes as C
import os
import pathlib
import subprocess
import sys

import pygame

args = [x for x in sys.argv[1:] if x != "--do-zero"]
obra = pathlib.Path(args[0] if args else "~/Projetos/sf3000/construcao").expanduser()
raiz = pathlib.Path(__file__).resolve().parent.parent
dados = obra / "dados-simulador"
dados.mkdir(exist_ok=True)
if "--do-zero" in sys.argv:  # esquece só o que foi feito no simulador
    for f in dados.glob("*.txt"):
        if not f.is_symlink():
            f.unlink()
for f in ("vozes.idx", "vozes.dat", "vozes-infantil.idx", "vozes-infantil.dat", "dicionario.txt"):
    if not (dados / f).exists():
        (dados / f).symlink_to(obra / "vozes" / f)
os.environ["COMUNICA_PASTA"] = str(dados)
so = obra / "comunica-simulador.so"
subprocess.run(["gcc", "-std=gnu11", "-O2", "-fPIC", "-shared", "-fvisibility=hidden", "-w", "-o", str(so),
                *map(str, (raiz / "src").glob("*.c")), "src/recursos.S"], cwd=raiz, check=True)

pygame.mixer.pre_init(44100, -16, 2, 1024)
pygame.init()
janela = pygame.display.set_mode((854, 480), pygame.SCALED | pygame.RESIZABLE)
pygame.display.set_caption("Comunica SF3000 (simulador): setas e Enter")
pygame.joystick.init()
paus = [pygame.joystick.Joystick(i) for i in range(pygame.joystick.get_count())]
canal, som, apertados = pygame.mixer.Channel(0), bytearray(), set()

VIDEO = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
SOM = C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)
ENV = C.CFUNCTYPE(C.c_int, C.c_uint, C.c_void_p)
POLL = C.CFUNCTYPE(None)
ESTADO = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)


def video(p, w, h, passo):
    janela.blit(quadro(C.string_at(p, passo * h), w, h), (0, 0))


def quadro(b, w, h):
    s = pygame.Surface((w, h), depth=16, masks=(0xF800, 0x07E0, 0x001F, 0))
    s.get_buffer().write(b)
    return s


def audio(p, n):
    som.extend(C.string_at(p, n * 4))
    return n


def estado(porta, disp, ind, i):
    return int(porta == 0 and disp == 1 and i in apertados)


fim = [VIDEO(video), SOM(audio), ENV(lambda c, d: int(c == 10)), POLL(lambda: None), ESTADO(estado)]
lib = C.CDLL(str(so))
lib.retro_set_environment(fim[2]); lib.retro_set_video_refresh(fim[0]); lib.retro_set_audio_sample_batch(fim[1])
lib.retro_set_input_poll(fim[3]); lib.retro_set_input_state(fim[4])
lib.retro_init()
assert lib.retro_load_game(None), "o programa não abriu"
TECLAS = {pygame.K_UP: 4, pygame.K_DOWN: 5, pygame.K_LEFT: 6, pygame.K_RIGHT: 7, pygame.K_RETURN: 8, pygame.K_SPACE: 8, pygame.K_KP_ENTER: 8}
relogio, vivo, quadros = pygame.time.Clock(), True, int(os.environ.get("QUADROS", 0))
while vivo:
    for e in pygame.event.get():
        if e.type == pygame.QUIT or (e.type == pygame.KEYDOWN and e.key == pygame.K_ESCAPE):
            vivo = False
    k = pygame.key.get_pressed()
    apertados = {v for t, v in TECLAS.items() if k[t]}
    for j in paus:
        x, y = (j.get_axis(0), j.get_axis(1)) if j.get_numaxes() > 1 else (0, 0)
        hx, hy = j.get_hat(0) if j.get_numhats() else (0, 0)
        apertados |= {b for b, c in ((6, x < -.5 or hx < 0), (7, x > .5 or hx > 0), (4, y < -.5 or hy > 0), (5, y > .5 or hy < 0)) if c}
        if any(j.get_button(i) for i in range(min(4, j.get_numbuttons()))):
            apertados.add(8)
    lib.retro_run()
    if len(som) >= 735 * 4 * 4 and canal.get_queue() is None:  # entrega o som em pedaços de 4 quadros
        s = pygame.mixer.Sound(buffer=bytes(som))
        som.clear()
        canal.queue(s) if canal.get_busy() else canal.play(s)
    pygame.display.flip()
    relogio.tick(60)
    if quadros:
        quadros -= 1
        vivo = quadros > 0
lib.retro_unload_game()

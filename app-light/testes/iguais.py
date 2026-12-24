#!/usr/bin/env python3
"""Confere se duas compilações do programa mostram exatamente a mesma imagem, toque a toque.
Serve para arrumar o código por dentro com a certeza de que nada mudou na tela.

uso: iguais.py BANCADA ANTES.so DEPOIS.so PASTA_DAS_VOZES [toques]
"""
import concurrent.futures as cf
import os
import pathlib
import random
import subprocess
import sys
import tempfile

bancada, antes, depois, vozes = map(os.path.abspath, sys.argv[1:5])
TOQUES = int(sys.argv[5]) if len(sys.argv) > 5 else 400
CASOS = [(v, m, c, x) for v in ("adulto", "infantil") for m in range(4) for c in (0, 1) for x in (0, 1)]


def roda(so, caso, roteiro):
    versao, modo, claro, extra = caso
    with tempfile.TemporaryDirectory() as p:
        fim = "-infantil.txt" if versao == "infantil" else ".txt"
        for f in pathlib.Path(vozes).iterdir():
            os.symlink(f, f"{p}/{f.name}")
        pathlib.Path(p, "versao.txt").write_text(versao)
        pathlib.Path(p, "ajustes" + fim).write_text(f"modo={modo}\nclaro={claro}\nfiguras={extra}\nvarredura={3 * extra * (modo == 2)}\nxp=140\n")
        pathlib.Path(p, "favoritas" + fim).write_text("Quero Água\nEstou Bem\n" * 5)
        r = subprocess.run([bancada, so], input="\n".join(roteiro) + "\n", capture_output=True, text=True, env={**os.environ, "COMUNICA_PASTA": p})
        assert r.returncode == 0, r.stderr
        return r.stdout.split()


def confere(i):
    s, roteiro = random.Random(i), ["w 20", "b"]
    for _ in range(TOQUES):
        roteiro += [s.choice(["j CIMA", "j DIR", "j BAIXO", "j ESQ", "j CIMA+DIR", "j BAIXO+ESQ", "b", "b", "b", "w 30"]), "resumo"]
    a, b = roda(antes, CASOS[i], roteiro), roda(depois, CASOS[i], roteiro)
    erro = next((k for k, (x, y) in enumerate(zip(a, b)) if x != y), None)
    return CASOS[i], len(set(a)), erro


with cf.ThreadPoolExecutor(4) as ex:
    R = list(ex.map(confere, range(len(CASOS))))
ruins = [r for r in R if r[2] is not None]
for caso, _, k in ruins:
    print("DIFERENTE", *caso, "no toque", k)
print(f"{len(CASOS)} situações, {len(CASOS) * TOQUES} toques, {sum(r[1] for r in R)} imagens diferentes entre si: " + (f"{len(ruins)} situações NÃO bateram" if ruins else "todas iguais nas duas versões"))
sys.exit(bool(ruins))

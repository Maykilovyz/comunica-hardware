#!/usr/bin/env python3
"""Compara o tempo de desenho de duas versões do programa, tela por tela.

uso: velocidade.py bancada antes.so [depois.so] [--qemu qemu-mipsel-static --raiz PASTA_COM_lib]
Mede só os quadros em que a imagem mudou. Os números servem para comparar versões na mesma máquina,
não para adivinhar o tempo no console (esse fica em diagnostico.txt, no cartão)."""
import argparse, json, os, pathlib, subprocess, tempfile
ap = argparse.ArgumentParser()
ap.add_argument("bancada"), ap.add_argument("so", nargs="+")
ap.add_argument("--qemu"), ap.add_argument("--raiz"), ap.add_argument("--vezes", type=int, default=20)
A = ap.parse_args()
VOLTA = ["j CIMA", "j DIR", "j BAIXO", "j ESQ"]
# (nome, versão, ajustes, como chegar na tela, o que repetir)
CASOS = [
    ("Roda de 8: andar", "adulto", "modo=0", [], VOLTA),
    ("Roda de 8: pôr palavra", "adulto", "modo=0 falar_palavra=0", [], ["j CIMA", "b", "j DIR", "b"]),
    ("Prancha: andar", "adulto", "modo=2 figuras=1", [], VOLTA),
    ("Infantil, Roda de 4: andar", "infantil", "modo=1", [], VOLTA),
    ("Infantil, Prancha: andar", "infantil", "modo=2", [], VOLTA),
    ("Infantil, Carrossel: andar", "infantil", "modo=3", [], ["j DIR"] * 4),
    ("Frases: andar", "infantil", "modo=2", ["j DIR"] * 5 + ["j BAIXO", "j BAIXO", "j CIMA", "b"], VOLTA),
    ("Menu: andar", "adulto", "modo=2", ["j DIR"] * 5 + ["j BAIXO"] * 3 + ["b"], VOLTA),
]


def mede(so, versao, ajustes, chegar, repetir):
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        fim = "-infantil" if versao == "infantil" else ""
        (d / "versao.txt").write_text(versao + "\n")
        (d / f"ajustes{fim}.txt").write_text(ajustes.replace(" ", "\n") + "\n")
        cmd = ([A.qemu, "-cpu", "74Kf", "-L", A.raiz] if A.qemu else []) + [A.bancada, so]
        roteiro = ["w 20", "b", "w 200", *chegar, "e", *repetir * 3, "mede", *repetir * A.vezes, "mede"]
        r = subprocess.run(cmd, input="\n".join(roteiro) + "\n", text=True, capture_output=True, env={**os.environ, "COMUNICA_PASTA": str(d)})
        l = r.stdout.splitlines()
        assert len(l) == 3, r.stderr[-500:]
        return json.loads(l[0])["tela"], json.loads(l[2])


soma = [0.0] * len(A.so)
print(f"{'':32}" + "".join(f"{pathlib.Path(s).name[:18]:>20}" for s in A.so))
for nome, versao, aj, chegar, repetir in CASOS:
    t = [mede(s, versao, aj, chegar, repetir) for s in A.so]
    for i, (_, m) in enumerate(t):
        soma[i] += m["media_ms"]
    print(f"{nome:32}" + "".join(f"{m['media_ms']:>9.2f} ({m['maior_ms']:.2f}) ms" for _, m in t), t[0][0], (f"  {t[0][1]['media_ms'] / t[1][1]['media_ms']:.1f}x" if len(t) > 1 else ""))
print(f"{'média':32}" + "".join(f"{s / len(CASOS):>9.2f} ms        " for s in soma))

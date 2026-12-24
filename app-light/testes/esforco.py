#!/usr/bin/env python3
"""Mede quantos gestos (empurrar o joystick ou confirmar) custa cada fala de um dia comum.

Usa as falas de dia-a-dia.txt e uma pessoa que já conhece o caminho mais curto. Simula 30 dias com 10 pessoas
de hábitos diferentes, para ver também o efeito da página de frases rápidas, que aprende com o uso.
uso: esforco.py                      mede o vocabulário de dados/
     esforco.py --dados PASTA        mede outro (para comparar antes e depois de mudar as palavras)
     esforco.py --confere OBRA       faz os gestos no programa de verdade e confere se a fala sai com essa quantidade
"""
import argparse
import concurrent.futures as cf
import functools
import json
import os
import pathlib
import random
import re
import statistics as st
import subprocess
import sys
import tempfile
import unicodedata

AQUI = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent / "ferramentas"))
import gerar_vozes  # noqa: E402

chave = functools.lru_cache(None)(gerar_vozes.chave)
LADOS = ["CIMA", "DIR", "BAIXO", "ESQ", "CIMA+DIR", "BAIXO+DIR", "BAIXO+ESQ", "CIMA+ESQ"]
MARGEM, MAX_RAP = 2, 8  # iguais aos de aprende.c


def falas_do_dia():
    r, atual = {}, None
    for l in (AQUI / "dia-a-dia.txt").read_text(encoding="utf-8").splitlines():
        l = l.strip()
        if l.startswith("["):
            atual = r.setdefault(l[1:-1], [])
        elif l and l[0] != "#":
            vezes, *formas = [x.strip() for x in l.split("|")]
            formas = [formas[0]] + (formas[1].split(";") if len(formas) > 1 else [])
            atual.append((float(vezes), [[l.strip()] if l.startswith("Espere") else [w.strip() for w in l.split(",")] for l in formas if l.strip()]))
    return r


def escrever(palavra):
    """Gestos para pôr na frase uma palavra que não está em lista nenhuma. Estimativa por baixo: 3 por letra, já contando
    as sugestões do dicionário, mais o caminho até o teclado e de volta."""
    letras = [c for c in unicodedata.normalize("NFD", palavra) if c.isalpha() or c == " "]
    return 9 + 3 * len(letras)


class Pessoa:
    def __init__(self, arquivo, modo, aprende=True):
        self.cat, self.dep, self.frases, _, soltas = gerar_vozes.ler_vocabulario(arquivo)
        self.p = 8 if modo == 0 else 4
        self.resposta = {chave(x) for par in soltas.get("respostas", []) for x in par if x}
        self.rap = [p for p, _ in soltas.get("rapidas", [])][:MAX_RAP]
        self.usos, self.aprende = {}, aprende

    def inicio(self):
        l, q, b, r = [p for p, _ in self.dep["inicio"]], self.rap, 4 if self.p == 4 else 8, []
        for i in range(0, max(len(l), len(q)), b):
            r += [("palavra", x) for x in l[i:i + b]] + [("rapida", x) for x in q[i:i + b]]
        return r

    def lista(self, palavra):
        l = gerar_vozes.sugeridas(self.dep, palavra)
        return [("palavra", p) for p, _ in l] if l else [("falar", "Falar")] + [("palavra", p) for p, _ in self.dep["*"]]

    def aponta(self, i):
        """Do centro da roda até o item i: "Mais" até a página, aponta e confirma."""
        return ["b"] * (i // self.p) + ["j " + LADOS[i % self.p], "b"]

    def escolhe(self, lista, palavra):
        """[(gestos, escrita)] para pôr uma palavra na frase"""
        op = [self.aponta(i) for i, (t, x) in enumerate(lista) if t == "palavra" and chave(x) == chave(palavra)]
        antes = ["b"] * ((len(lista) + self.p - 1) // self.p)
        for k, l in enumerate(self.cat.values()):
            op += [antes + self.aponta(k) + self.aponta(i) for i, (x, _) in enumerate(l) if chave(x) == chave(palavra)]
        return (min(op, key=len), 0) if op else (["?"] * escrever(palavra), 1)

    def caminho(self, formas):
        """O jeito mais curto de dizer agora: (gestos, escrita, o que sai falado, na_hora)"""
        op, ini, alvos = [], self.inicio(), [chave(" ".join(f)) for f in formas]
        mesma = lambda x: any(x == a or " " in a and (x.startswith(a) or x.endswith(a)) for a in alvos)
        for i, (t, x) in enumerate(ini):
            if t == "rapida" and mesma(chave(x)):
                op.append((self.aponta(i), 0, x))
        for f in formas:
            if len(f) > 1 and chave(f[0]) in self.resposta:
                continue  # "Não" sai na hora: para "Não quero" há um cartão próprio
            g, escrita, l = [], 0, ini
            for i, w in enumerate(f):
                a, e = self.escolhe(l, w)
                g, escrita, l = g + a, escrita | e, self.lista(w)
                if len(f) == 1 and not e and chave(w) in self.resposta:
                    break
            else:
                g = g + (self.aponta(0) if l[0][0] == "falar" else ["j DIR", "j DIR", "b"])
            op.append((g, escrita, " ".join(f)))
        for i, (nome, m, _) in enumerate(self.frases):
            if mesma(chave(m)) or chave(nome) in alvos:
                pg, k = divmod(i, 11)
                vai = ["j DIR", "j DIR", "j BAIXO", "j BAIXO", "b"] + ["j BAIXO"] * 2 * (pg > 0) + ["j DIR"] * 3 * (pg > 0) + ["b"] * pg
                lin, col = (k // 4, k % 4) if not pg else (2 - k // 4, 3 - k % 4)
                op.append((vai + (["j BAIXO"] * lin + ["j DIR"] * col if not pg else ["j CIMA"] * lin + ["j ESQ"] * col) + ["b"], 0, m))
        return min(op, key=lambda x: len(x[0]))

    def fala(self, formas):
        g, escrita, dito = self.caminho(formas)
        perto = {chave(x) for _, x in self.inicio()[:self.p if self.p == 4 else 8]}
        k = chave(dito)
        if self.aprende and self.rap and k not in perto:
            n = self.usos[k] = self.usos.get(k, 0) + 1
            if n >= 40:
                self.usos = {a: b // 2 for a, b in self.usos.items()}
            pagina = [self.usos.get(chave(x), 0) for x in self.rap]
            if k not in map(chave, self.rap) and n >= min(pagina) + MARGEM:
                self.rap[max(i for i, v in enumerate(pagina) if v == min(pagina))] = dito
        return len(g), escrita


def pessoas(base, n=10):
    """A primeira segue a lista; as outras têm hábitos sorteados (algumas falas nunca, outras o triplo)."""
    yield base
    for i in range(1, n):
        r = random.Random(100 + i)
        yield [(q * r.choice([0, .3, 1, 1, 3]) if q < 6 else q, f) for q, f in base]


def mede(versao, dados):
    arquivo = dados / ("palavras.txt" if versao == "adulto" else "palavras-infantil.txt")
    total = []
    for i, pesos in enumerate(pessoas(falas_do_dia()[versao])):
        q, r, dias = Pessoa(arquivo, versao == "infantil"), random.Random(i), []
        for _ in range(30):
            v = [q.fala(f) for f in r.choices([f for _, f in pesos], [w for w, _ in pesos], k=65)]
            dias.append((st.mean(a for a, _ in v), st.mean(b for _, b in v)))
        total.append((dias[0][0], st.mean(d[0] for d in dias[25:]), st.mean(d[1] for d in dias)))
    a, b, c = (st.mean(x[k] for x in total) for k in range(3))
    return f"{versao:9} {a:5.1f} gestos por fala no primeiro dia, {b:4.1f} depois de um mês; {100 * c:.0f}% das falas são escritas letra por letra"


def no_programa(versao, obra, gestos):
    """Abre o programa, responde "Sim" (o mais comum é já ter dito alguma coisa) e faz os gestos."""
    with tempfile.TemporaryDirectory() as p:
        for f in (obra / "vozes").iterdir():
            os.symlink(f, f"{p}/{f.name}")
        pathlib.Path(p, "versao.txt").write_text(versao)
        r = subprocess.run([obra / "bancada-pc", obra / "comunica-pc.so"], input="\n".join(["w 20", "b", "j CIMA", "b", *gestos, "e"]) + "\n",
                           capture_output=True, text=True, env={**os.environ, "COMUNICA_PASTA": p, "ASAN_OPTIONS": "detect_leaks=0"})
        assert r.returncode == 0, r.stderr[-800:]
        return json.loads(r.stdout)


def confere(versao, obra):
    """Cada fala da lista, no programa de verdade."""
    q = Pessoa(AQUI.parent / ("dados/palavras.txt" if versao == "adulto" else "dados/palavras-infantil.txt"), versao == "infantil")
    planos = [(dito, g) for g, escrita, dito in (q.caminho(f) for _, f in falas_do_dia()[versao]) if not escrita]
    with cf.ThreadPoolExecutor(6) as ex:
        fins = list(ex.map(lambda x: no_programa(versao, obra, x[1]), planos))
    ruins = []
    for (dito, g), e in zip(planos, fins):
        saiu = e["dita"] or e["frase"]
        if chave(saiu) != chave(dito) or not (e["dita"] or e["falada"]):
            ruins.append(f"{dito!r} em {len(g)} gestos: o programa ficou em {saiu!r} (tela {e['tela']}, {e['nome']}) {g}")
    return f"{versao:9} {len(planos) - len(ruins)} de {len(planos)} falas saíram no programa de verdade com os gestos previstos", ruins


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dados", type=pathlib.Path, default=AQUI.parent / "dados")
    ap.add_argument("--confere", type=pathlib.Path, metavar="OBRA")
    a = ap.parse_args()
    if a.confere:
        falhas = 0
        for v in ("adulto", "infantil"):
            texto, ruins = confere(v, a.confere.expanduser().resolve())
            print(texto, *ruins, sep="\n   ")
            falhas += len(ruins)
        sys.exit(bool(falhas))
    with cf.ProcessPoolExecutor(2) as ex:
        print(*ex.map(mede, ("adulto", "infantil"), (a.dados, a.dados)), sep="\n")

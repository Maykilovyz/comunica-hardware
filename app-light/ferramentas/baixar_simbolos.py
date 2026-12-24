#!/usr/bin/env python3
"""Baixa os símbolos da tabela simbolos.txt (só os que faltam).

uso: baixar_simbolos.py PASTA
Adulto e botões: Material Symbols Rounded, do Google (Apache 2.0). Infantil: Fluent Emoji 3D, da Microsoft (MIT).
"""
import concurrent.futures as cf
import pathlib
import sys
import urllib.parse
import urllib.request

AQUI = pathlib.Path(__file__).resolve().parent
MATERIAL = "https://cdn.jsdelivr.net/npm/@material-symbols/svg-600@0.51.0/rounded/{}-fill.svg"
FLUENT = "https://raw.githubusercontent.com/microsoft/fluentui-emoji/main/assets/{}/{}{}_3d{}.png"


def tabela():
    """[(nome, tipo, símbolo do adulto, figura do infantil ou "")]"""
    r = []
    for l in (AQUI / "simbolos.txt").read_text(encoding="utf-8").splitlines():
        if l.strip() and not l.startswith("#"):
            p = [x.strip() for x in l.split("|")] + [""]
            r.append(tuple(p[:4]))
    return r


def pega(url):
    with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"}), timeout=30) as r:
        return r.read()


def baixa(tarefa):
    tipo, nome, destino = tarefa
    if destino.exists():
        return None
    try:
        if tipo == "material":
            destino.write_bytes(pega(MATERIAL.format(nome)))
            return None
        arq = nome.lower().replace(" ", "_")
        for meio, fim in (("3D/", ""), ("Default/3D/", "_default")):  # figuras com tom de pele ficam em Default
            try:
                destino.write_bytes(pega(FLUENT.format(urllib.parse.quote(nome), meio, urllib.parse.quote(arq), fim)))
                return None
            except urllib.error.HTTPError as e:
                if e.code != 404:
                    raise
        return f"não achei {nome}"
    except Exception as e:
        return f"{nome}: {e}"


def main():
    pasta = pathlib.Path(sys.argv[1])
    for p in ("material", "fluent"):
        (pasta / p).mkdir(parents=True, exist_ok=True)
    t = tabela()
    tarefas = {("material", m, pasta / "material" / f"{m}.svg") for _, _, m, _ in t if not m.startswith("@")}
    tarefas |= {("fluent", f, pasta / "fluent" / f"{f}.png") for _, _, _, fs in t if fs for f in fs.split(" + ")}
    with cf.ThreadPoolExecutor(8) as ex:
        erros = [e for e in ex.map(baixa, sorted(tarefas, key=str)) if e]
    print(len(t), "símbolos;", "faltou: " + "; ".join(erros) if erros else "todos baixados")
    sys.exit(bool(erros))


if __name__ == "__main__":
    main()

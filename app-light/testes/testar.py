#!/usr/bin/env python3
"""Bateria de testes do Comunica para o SF3000, sem precisar do aparelho.

uso: testar.py --obra PASTA [--qemu qemu-mipsel-static --raiz PASTA_COM_lib]
PASTA tem comunica-pc.so, bancada-pc, libemu_comunica.so, bancada-mips e vozes/.
"""
import argparse
import concurrent.futures as cf
import json
import os
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import traceback

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "ferramentas"))
from gerar_vozes import chave, ler_vocabulario, resumo  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("--obra", required=True)
ap.add_argument("--qemu")
ap.add_argument("--raiz")
ap.add_argument("--fotos", help="pasta para salvar as telas")
ap.add_argument("--so", default="", help="roda só os testes com este trecho no nome")
A = ap.parse_args()
OBRA = pathlib.Path(A.obra).resolve()
VOZES = OBRA / "vozes"
VERSOES = ("adulto", "infantil")


def gravadas(arquivo):
    b = (VOZES / arquivo).read_bytes()
    return {struct.unpack("<II", b[16 + 20 * i:24 + 20 * i]) for i in range(struct.unpack("<I", b[4:8])[0])}


GRAVADAS = {"adulto": gravadas("vozes.idx"), "infantil": gravadas("vozes-infantil.idx")}
DADOS = pathlib.Path(__file__).resolve().parent.parent / "dados"
VOCAB = {"adulto": ler_vocabulario(DADOS / "palavras.txt"), "infantil": ler_vocabulario(DADOS / "palavras-infantil.txt")}
OPOSTO = {"CIMA": "BAIXO", "BAIXO": "CIMA", "ESQ": "DIR", "DIR": "ESQ"}


class App:
    """Uma sessão do programa, comandada como se fosse o controle."""

    def __init__(self, ajustes="", mips=False, vozes=True, versao="adulto", pasta=None, **arquivos):
        """versao=None imita a primeira vez que o aparelho liga; pasta continua de onde outra sessão parou."""
        self.dir = pasta or pathlib.Path(tempfile.mkdtemp(prefix="comunica-teste-"))
        fim = "-infantil.txt" if versao == "infantil" else ".txt"
        if versao and not pasta:
            (self.dir / "versao.txt").write_text(versao + "\n")
        vozes = vozes and not pasta
        if vozes:
            for f in VOZES.iterdir():
                os.symlink(f, self.dir / f.name)
        if ajustes:
            (self.dir / ("ajustes" + fim)).write_bytes(ajustes if isinstance(ajustes, bytes) else ajustes.replace(" ", "\n").encode())
        for nome, conteudo in arquivos.items():
            f = self.dir / (nome.replace("_", "-") + (fim if nome in ("palavras", "ajustes", "favoritas", "minhas_palavras", "uso") else ".txt"))
            if f.is_symlink():
                f.unlink()
            f.write_bytes(conteudo if isinstance(conteudo, bytes) else conteudo.encode())
        cmd = ([A.qemu, "-cpu", "74Kf", "-L", A.raiz, str(OBRA / "bancada-mips"), str(OBRA / "libemu_comunica.so")] if mips
               else [str(OBRA / "bancada-pc"), str(OBRA / "comunica-pc.so")])
        self.erros = open(self.dir / "erros.log", "w+")
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self.erros, text=True,
                                  env={**os.environ, "COMUNICA_PASTA": str(self.dir), "ASAN_OPTIONS": "detect_leaks=0"})

    def faz(self, *cmds):
        for c in cmds:
            self.p.stdin.write(c + "\n")
        self.p.stdin.write("e\n")
        try:
            self.p.stdin.flush()
        except BrokenPipeError:
            pass
        l = self.p.stdout.readline()
        if not l:
            self.p.wait()
            self.erros.seek(0)
            raise AssertionError("o programa caiu: " + self.erros.read()[-1500:])
        self.e = json.loads(l)
        return self.e

    def tempo(self):
        self.p.stdin.write("tempo\n")
        self.p.stdin.flush()
        return json.loads(self.p.stdout.readline())

    def fim(self, guarda=False):
        self.p.stdin.close()
        assert self.p.wait(30) == 0, "saiu com erro"
        reg = (self.dir / "diagnostico.txt").read_text(errors="replace")
        cortados = {l.split(": ", 1)[1] for l in reg.splitlines() if "CORTADO: " in l or "PEQUENA: " in l}
        if not guarda:
            shutil.rmtree(self.dir)
        return {c for c in cortados if " " in c.split(" (")[0] or len(c.split(" (")[0]) < 18}  # letras ao acaso podem cortar

    def comeca(self):
        return self.faz("w 20", "b")

    def vai_a(self, alvo, limite=40):
        """Anda com o joystick até o alvo, descobrindo o caminho (busca em largura com volta)."""
        mapa = mapear(self, alvo)
        assert self.e["foco"] == alvo, f"não chega em {alvo} na tela {self.e['tela']}: viu {sorted(mapa)}"
        return self.e


def mapear(app, alvo=None):
    """Descobre tudo que o joystick alcança na tela atual."""
    viz, nomes = {}, {}
    e = app.e
    nomes[e["foco"]] = e["nome"]
    while e["foco"] != alvo:
        aqui = e["foco"]
        falta = [d for d in OPOSTO if (aqui, d) not in viz]
        if not falta:  # vai até o lugar conhecido mais perto com direção por testar
            fila, visto, achou = [(aqui, [])], {aqui}, None
            while fila:
                f, cam = fila.pop(0)
                if any((f, d) not in viz for d in OPOSTO):
                    achou = cam
                    break
                for d in OPOSTO:
                    v = viz.get((f, d))
                    if v is not None and v not in visto:
                        visto.add(v)
                        fila.append((v, cam + [d]))
            if achou is None:
                break
            for d in achou:
                e = app.faz("j " + d)
            continue
        e = app.faz("j " + falta[0])
        viz[(aqui, falta[0])] = e["foco"]
        nomes[e["foco"]] = e["nome"]
        assert len(viz) < 900
    return nomes


def foto(app, nome):
    if A.fotos:
        app.faz(f"f {pathlib.Path(A.fotos).resolve() / nome}.ppm")


TESTES = []


def teste(f):
    TESTES.append((f.__name__.replace("_", " "), f))
    return f


def para_cada(lista):
    def d(f):
        for x in lista:
            TESTES.append((f"{f.__name__.replace('_', ' ')} [{x}]", lambda x=x: f(x)))
        return f
    return d


def abre_tela(app, qual):
    """Vai do começo até uma tela, só com joystick e botão."""
    app.comeca()
    if qual == "comunicar":
        return app.e
    crianca = app.e["versao"] == 1
    for id_ in {"frases": (4,), "favoritas": (4, 31), "menu": (5,), "letras": (5, 100), "guri": (5, 101), "desafio": (5, 101, 13) if crianca else (5, 101),
                "ajustes": (5, 103), "ajuda": (5, 104), "quem": (5, 105)}[qual]:
        app.vai_a(id_)
        app.faz("b")
    assert app.e["tela"] == qual, app.e
    return app.e


def eu(a):
    """"Eu" fica na terceira página do começo da Roda de 8: centro, centro, em cima."""
    a.faz("b", "b", "j CIMA")
    assert a.e["nome"] == "Eu", a.e
    a.faz("b")
    assert a.e["frase"] == "Eu", a.e


@teste
def monta_e_fala_pela_roda():
    a = App()
    a.comeca()
    eu(a)
    a.faz("j CIMA", "b", "j BAIXO")
    assert a.e["nome"] == "Banheiro", a.e
    a.faz("b")
    assert a.e["frase"] == "Eu Quero Banheiro"
    a.faz("j CIMA", "b")
    assert a.e["exibindo"] == "Eu quero ir ao banheiro." and a.e["falando"], a.e
    a.faz("b")
    assert not a.e["exibindo"] and not a.e["falando"], "confirmar deve fechar e calar"
    a.faz("j DIR", "j DIR", "b")
    assert a.e["exibindo"] == "Eu quero ir ao banheiro.", ("FALAR de novo repete a frase", a.e)
    a.faz("w 400")
    assert not a.e["exibindo"], "a frase deve sair sozinha da tela"
    a.faz("j DIR", "b")
    assert a.e["frase"] == "Quero", "depois de falar, começa outra frase"
    a.fim()


@teste
def diagonais_e_soltar_torto():
    a = App()
    a.comeca()
    esperado = {"CIMA": 100, "DIR": 101, "BAIXO": 102, "ESQ": 103, "CIMA+DIR": 104, "BAIXO+DIR": 105, "BAIXO+ESQ": 106, "CIMA+ESQ": 107}
    for d, foco in esperado.items():
        a.faz("s " + d + " 8")
        assert a.e["foco"] == foco, (d, a.e)
        a.faz("s " + d + " 5", "s " + d + " 8")  # repetir logo em seguida é tremor: não pode mudar nada
        assert a.e["foco"] == foco, ("repetido", d, a.e)
    for d, sai in (("DIR", 4), ("CIMA", 18)):  # com calma, direita sai para os botões e cima vai para a campainha
        a.faz("w 20", "j BAIXO", "w 20", "j " + d, "w 20", "j " + d)
        assert a.e["foco"] == sai, (d, a.e)
        a.faz("w 20", "j " + ("ESQ" if d == "DIR" else "BAIXO"))
        assert a.e["foco"] == 17, ("deve voltar ao centro da roda", a.e)
    a.faz("j ESQ", "s CIMA+DIR 12")
    a.faz("j ESQ")
    a.p.stdin.write("s CIMA+DIR 12\n")
    a.fim()


@teste
def segurar_nao_repete():
    a = App("modo=2")
    a.comeca()
    ini = a.e["foco"]
    a.faz("s DIR 200")
    assert a.e["foco"] == ini + 1, a.e
    a.faz("m 300")
    assert a.e["frase"] == "Quero" and a.e["itens"] > 10, ("segurar o botão escolheu mais de uma vez", a.e)
    a.fim()
    a = App("modo=2 segurar=1")
    a.comeca()
    a.faz("s DIR 60")
    assert a.e["foco"] >= 102, ("deveria continuar andando", a.e)
    a.fim()


@teste
def tremor_no_botao():
    a = App("modo=2 pausa=3")
    a.comeca()
    a.faz("w 80", "m 2", "m 2")
    n1 = a.e["dita"]
    a.faz("w 80", "j DIR", "m 2", "m 2")
    assert n1 == "Sim" and a.e["frase"] == "Quero", (n1, a.e)
    a.fim()


@teste
def so_o_botao_a():
    a = App("botao=1")
    a.comeca()
    a.faz("j DIR", "b B", "b X", "b Y", "b START", "b L")
    assert a.e["frase"] == "", a.e
    a.faz("b A")
    assert a.e["frase"] == "Quero", a.e
    a.fim()


@teste
def select_nunca_confirma():
    a = App()
    a.comeca()
    a.faz("j DIR", "b SELECT", "b SELECT+A", "b L", "b R")
    assert a.e["frase"] == "" and a.e["dita"] == "", a.e
    a.fim()


@para_cada([f"{v} {t}" for v in VERSOES for t in ("comunicar 0", "comunicar 1", "comunicar 2", "comunicar 3", "frases", "favoritas", "letras",
                                                  "menu", "desafio", "ajustes", "ajuda", "quem", "guri") if (v, t) != ("adulto", "guri")])
def joystick_alcanca_tudo_e_tudo_tem_voz(qual):
    versao, qual, modo = (qual + " ").split(" ")[:3]
    for outro in (0, 1):
        a = App(f"modo={modo or 0} figuras={outro} claro={outro} xp=300", versao=versao, minhas_palavras="Tubarão\nPiscina\n",
                favoritas=f"Eu Quero Água\nEstou Com {'dor' if versao == 'adulto' else 'dodói'} Na cabeça\nObrigado\n")
        abre_tela(a, qual)
        foto(a, f"{versao}-{qual}{modo}-{outro}")
        if qual == "comunicar" and modo == "0":
            for d in ("CIMA+DIR", "BAIXO+DIR", "BAIXO+ESQ", "CIMA+ESQ"):
                a.faz("j " + d)
        if qual == "letras":  # com sugestões na tela
            a.vai_a(200)
            a.faz("b", "w 60")
        nomes = mapear(a)
        total = a.e["alvos"]
        if qual == "comunicar" and modo == "0":
            total -= 4  # as diagonais foram vistas acima
            total += sum(1 for i in range(104, 108) if i in nomes)
        if qual == "comunicar" and modo == "3":
            total += len([i for i in nomes if i >= 100]) - 1  # o carrossel mostra um alvo por vez
        if qual == "ajustes":
            assert len([i for i in nomes if i >= 100]) == (13 if versao == "infantil" else 12), nomes  # todas as abas
        assert len(nomes) >= total, f"{qual} {modo}: alcança {len(nomes)} de {total}: {nomes}"
        voz = GRAVADAS["adulto"] if qual == "letras" else GRAVADAS[versao]  # o dicionário só existe na voz adulta
        mudos = [v for v in nomes.values() if v and resumo(chave(v)) not in voz and len(v) > 2
                 and not v.startswith("Página") and "Tubarão" not in v and "Piscina" not in v]
        assert not mudos, f"sem voz: {mudos}"
        c = a.fim()
        assert not c, f"texto cortado: {c}"


@para_cada([f"{v} {m}" for v in VERSOES for m in range(4)])
def todas_as_listas(qual):
    """Passa por todas as páginas e categorias; nenhum texto cortado, nenhuma palavra muda."""
    versao, modo = qual.split()
    for fem in (0, 1):
        a = App(f"modo={modo} feminino={fem} figuras={fem} falar_palavra=0", versao=versao)
        a.comeca()
        vistos = set()
        for _ in range(14):
            a.vai_a(17 if int(modo) < 2 else 3)  # "Mais": no centro da roda ou no fim da prancha
            a.faz("b")
            vistos.add((a.e["cat"], a.e["pag"]))
            if a.e["cat"] == -1 and a.e["pag"] == 0:
                break
        assert any(c == -2 for c, _ in vistos) and a.e["cat"] == -1, (vistos, a.e)
        c = a.fim()
        assert not c, f"texto cortado: {c}"


@para_cada([f"{v} {m}" for v in VERSOES for m in range(4)])
def toda_sugestao_cabe_no_cartao(qual):
    """Todas as listas de sugestões, com e sem figuras: põe cada uma no lugar da lista de "Quero" e passa pelas páginas."""
    versao, modo = qual.split()
    texto = (DADOS / ("palavras-infantil.txt" if versao == "infantil" else "palavras.txt")).read_text(encoding="utf-8")
    listas = re.split(r"(?m)^(?=\[)", texto)
    quero = next(l for l in listas if l.startswith("[depois] quero\n"))
    todas = [l.split("\n", 1)[1].strip() for l in listas if re.match(r"\[(depois|categoria|rapidas|respostas)", l)]
    junto = "\n".join(dict.fromkeys(x for l in todas for x in l.split("\n")))  # sem repetir
    for fem, fig in ((0, 1), (1, 0)):
        a = App(f"modo={modo} figuras={fig} feminino={fem} falar_palavra=0", versao=versao, palavras=texto.replace(quero, "[depois] quero\n" + junto + "\n\n"))
        a.comeca()
        if modo == "2":
            a.vai_a(101)
        else:
            a.faz("j DIR")
        a.faz("b")
        assert a.e["frase"] == "Quero" and a.e["itens"] > 90, a.e
        n, p = a.e["itens"], (8, 4, 11, 1)[int(modo)]
        for k in range((n + p - 1) // p - 1):
            if modo == "2" and not k:
                a.vai_a(3)
            a.faz("j DIR" if modo == "3" else "b")
            assert a.e["pag"] == (0 if modo == "3" else k + 1), a.e
        c = a.fim()
        assert not c, f"texto cortado ou pequeno: {c}"


@para_cada([f"{v} {m}" for v in VERSOES for m in range(3)])
def cada_categoria_abre(qual):
    versao, resto = qual.split()
    for k in range(int(resto), len(VOCAB[versao][0]) + 1, 3):
        a = App("modo=2 falar_palavra=0", versao=versao)
        a.comeca()
        a.vai_a(3)
        while a.e["cat"] != -2:
            a.faz("b")
        while k >= 11 * (a.e["pag"] + 1):  # a segunda página de categorias
            a.vai_a(3)
            a.faz("b")
        a.vai_a(100 + k)
        nome = a.e["nome"]
        a.faz("b")
        assert a.e["tela"] == "letras" if nome == "Letras" else a.e["cat"] == k, (nome, a.e)
        if a.e["tela"] == "comunicar":
            a.faz("b")
            assert a.e["frase"] or a.e["dita"], a.e
        a.fim()


@para_cada(VERSOES)
def todas_as_palavras_tem_voz(versao):
    cat, dep, frases, desafios, soltas = VOCAB[versao]
    t = [p for l in [*cat.values(), *dep.values(), *soltas.values()] for par in l for p in par if p] + list(cat)
    t += [p for f in frases for p in f if p] + [d for d, _ in desafios] + [" ".join(a) for _, a in desafios]
    if versao == "infantil":
        t.append("guri ola")
    mudas = [p for p in t if resumo(chave(p)) not in GRAVADAS[versao]]
    assert not mudas, mudas


def ate(app, alvo, escolhe=True):
    app.vai_a(alvo)
    return app.faz("b", "w 20") if escolhe else app.e


@para_cada(VERSOES)
def primeira_vez_pergunta_quem_vai_usar(versao):
    a = App(versao=None)
    a.comeca()
    assert a.e["tela"] == "quem" and a.e["alvos"] == 2, a.e
    foto(a, "primeira-vez")
    a.faz("w 3000")
    assert a.e["tela"] == "quem", "não pode escolher sozinho"
    ate(a, 100 + VERSOES.index(versao))
    assert a.e["tela"] == "comunicar" and a.e["versao"] == VERSOES.index(versao), a.e
    assert (a.dir / "versao.txt").read_text().strip() == versao
    a.fim(guarda=True)
    a = App(versao=None, pasta=a.dir)  # desliga e liga: abre direto na mesma versão
    a.comeca()
    assert a.e["tela"] == "comunicar" and a.e["versao"] == VERSOES.index(versao), a.e
    a.fim()


@teste
def troca_de_versao_nao_mistura_nada():
    a = App("claro=1 modo=2")
    a.comeca()
    ate(a, 101)  # "Quero"
    assert a.e["frase"] == "Quero", a.e
    ate(a, 4), ate(a, 31), ate(a, 11)  # Frases, Guardadas, Guardar a atual
    assert (a.dir / "favoritas.txt").read_text() == "Quero\n"
    ate(a, 6), ate(a, 5), ate(a, 105, escolhe=False)
    a.faz("b", "w 20")
    assert a.e["tela"] == "quem" and a.e["foco"] == 101, ("deve apontar para a outra versão", a.e)
    ate(a, 101)
    assert (a.e["versao"], a.e["modo"], a.e["frase"], a.e["tela"]) == (1, 1, "", "comunicar"), a.e
    ate(a, 4), ate(a, 31)
    foto(a, "infantil-sem-favoritas")
    assert not any(100 <= i < 200 for i in mapear(a)), "favorita do adulto apareceu na criança"
    ate(a, 6)
    ate(a, 101)
    assert a.e["frase"], a.e
    da_crianca = a.e["frase"]
    ate(a, 5), ate(a, 105), ate(a, 100)
    assert (a.e["versao"], a.e["modo"], a.e["frase"]) == (0, 2, "Quero"), ("a frase do adulto tinha que voltar", a.e)
    ate(a, 5), ate(a, 105), ate(a, 101)
    assert (a.e["versao"], a.e["frase"]) == (1, da_crianca), a.e
    ate(a, 5), ate(a, 105), ate(a, 6)
    assert a.e["tela"] == "menu" and a.e["versao"] == 1, ("Voltar não troca", a.e)
    a.fim(guarda=True)
    s = (a.dir / "ajustes.txt").read_text()
    assert "claro=1" in s and "modo=2" in s, s
    assert "modo=1" in (a.dir / "ajustes-infantil.txt").read_text()
    shutil.rmtree(a.dir)


@teste
def troca_de_versao_so_com_um_botao():
    a = App("varredura=4 modo=2")
    a.comeca()
    for alvo, grupo in ((5, 2), (105, 2), (101, 2)):  # Menu, Trocar versão, Infantil
        for _ in range(3000):
            a.faz("w 6")
            if a.e["foco"] == alvo:
                break
            if a.e["nivel"] == 1 and a.e["grupo"] == grupo:
                a.faz("b")
        assert a.e["foco"] == alvo, (alvo, a.e)
        a.faz("b")
    assert a.e["versao"] == 1 and a.e["tela"] == "comunicar", a.e
    a.fim()


@teste
def guri_cresce_com_as_frases():
    a = App("xp=20", versao="infantil")
    a.comeca()
    a.faz("b", "b", "j DIR", "b", "j CIMA", "b", "j CIMA", "b")  # terceira página da Roda de 4
    assert a.e["frase"] == "Eu Quero Brincar", a.e
    ate(a, 1, escolhe=False)
    a.faz("b")
    assert a.e["exibindo"] == "Eu quero brincar." and (a.e["xp"], a.e["fase"]) == (31, 1), a.e
    foto(a, "guri-cresceu")
    a.faz("b", "w 20", "j DIR", "j DIR", "b")
    assert a.e["xp"] == 31, ("repetir a mesma frase logo depois não dá ponto", a.e)
    a.faz("b", "w 500")
    ate(a, 1, escolhe=False)
    a.faz("b")
    assert a.e["xp"] == 42, a.e
    a.faz("b", "w 200")
    s = (a.dir / "ajustes-infantil.txt").read_text()
    assert "xp=42" in s and "falas=2" in s, s
    a.fim()
    for xp, fase in ((0, 0), (29, 0), (30, 1), (1299, 8), (1300, 9), (99999, 9)):
        a = App(f"xp={xp}", versao="infantil")
        abre_tela(a, "guri")
        assert a.e["fase"] == fase, a.e
        foto(a, f"guri-{xp}")
        c = a.fim()
        assert not c, c


@teste
def adulto_nao_tem_guri():
    a = App()
    a.comeca()
    a.faz("j CIMA", "b", "j CIMA", "b", "j DIR", "j DIR", "j CIMA")
    ate(a, 1)
    assert a.e["xp"] == 0, a.e
    a.faz("b")
    ate(a, 5)
    assert "Meu Guri" not in mapear(a).values()
    a.fim()


@teste
def cada_versao_com_a_sua_voz():
    som = {}
    for nome, versao, ajuste in (("adulto", "adulto", ""), ("crianca", "infantil", ""), ("crianca com voz adulta", "infantil", "voz_adulta=1")):
        a = App(ajuste, versao=versao)
        a.comeca()
        a.faz("w 400")  # a saudação do Guri continua depois da abertura
        f = a.dir / "som.pcm"
        a.faz(f"som {f}", "j DIR", "b", "w 90", "som fim")
        assert a.e["frase"] == "Quero", a.e
        s = f.read_bytes()
        v = struct.unpack(f"<{len(s) // 2}h", s)[::2]
        assert max(map(abs, v)) > 9000, "mudo"
        som[nome] = bytes(struct.pack(f"<{len(v)}h", *v)).strip(b"\0")
        a.fim()
    assert som["adulto"] == som["crianca com voz adulta"] != som["crianca"]


@teste
def escreve_com_letras_e_guarda():
    a = App()
    abre_tela(a, "letras")
    for l in "ANA":
        a.vai_a(200 + ord(l) - 65)
        a.faz("b", "w 60")
    assert a.e["digitado"] == "ana", a.e
    a.vai_a(9)
    a.faz("b")
    assert "Guardada" in a.e["aviso"], a.e
    assert (a.dir / "minhas-palavras.txt").read_text() == "ana\n"
    a.vai_a(8)
    a.faz("b")
    assert a.e["tela"] == "comunicar" and a.e["frase"] == "ana", a.e
    a.fim()


@para_cada(VERSOES)
def respostas_saem_na_hora(versao):
    """Sim, Não e Sim outra vez: dois gestos cada, sem passar por Falar e sem a tela mudar de lugar."""
    a = App(versao=versao)
    a.comeca()
    for d, nome in (("CIMA", "Sim"), ("BAIXO", "Não"), ("CIMA", "Sim")):
        a.faz("j " + d, "b")
        assert (a.e["dita"], a.e["frase"], a.e["exibindo"], a.e["foco"]) == (nome, "", "", 17), a.e
    a.faz("j BAIXO", "b", "j DIR", "b")
    assert a.e["frase"] == "Quero", ("responder Não e depois pedir água não pode virar 'Não quero água'", a.e)
    a.fim()


@para_cada(VERSOES)
def rapidas_aprendem_sem_baguncar(versao):
    p = 8 if versao == "adulto" else 4
    a = App(versao=versao)
    a.comeca()

    def pagina():
        """Os nomes da página de frases rápidas, na ordem dos lugares."""
        a.faz("b")
        r = []
        for d in ("CIMA", "DIR", "BAIXO", "ESQ", "CIMA+DIR", "BAIXO+DIR", "BAIXO+ESQ", "CIMA+ESQ")[:p]:
            a.faz("j " + d)
            r.append(a.e["nome"])
        while a.e["pag"] or a.e["cat"] != -1 or a.e["foco"] != 17:
            a.vai_a(17)
            a.faz("b") if a.e["pag"] or a.e["cat"] != -1 else None
        return r

    def fala():  # Quero, Água, Falar
        a.faz("j DIR", "b", "j CIMA" if p == 8 else "j DIR", "b", "j CIMA", "b")
        assert a.e["exibindo"] == "Quero água.", a.e
        dita = a.e["exibindo"].rstrip(".")
        a.faz("b", "w 500")
        return dita

    antes = pagina()
    dita = fala()
    assert pagina() == antes, "uma vez só não pode mexer na página"
    fala()
    depois = pagina()
    mudou = [i for i in range(8 if p == 8 else 4) if antes[i] != depois[i]]
    if p == 8:
        assert mudou == [7] and depois[7] == dita, (antes, depois)
    fala(), fala()
    assert pagina() == depois, "quem já entrou não muda de lugar"
    a.faz("w 300")
    fim = "-infantil.txt" if versao == "infantil" else ".txt"
    s = (a.dir / ("uso" + fim)).read_text()
    assert s.startswith("4 | 7 | Quero "), s
    a.fim(guarda=True)
    a = App(versao=versao, pasta=a.dir)  # desliga e liga
    a.comeca()
    assert pagina() == depois
    a.fim()
    a = App("aprende=0", versao=versao, uso="9 | 0 | Quero Suco\n")
    a.comeca()
    assert pagina() == antes, "com 'Fixas', a página é a de fábrica"
    a.fim()


@teste
def campainha_chama_ate_alguem_vir():
    a = App()
    a.comeca()
    f = a.dir / "som.pcm"
    a.faz("w 20", "j CIMA", "w 20", "j CIMA", "w 5")
    assert a.e["nome"] == "Chamar alguém", a.e
    a.faz(f"som {f}", "b", "b", "w 600", "j DIR", "som fim")  # o segundo toque, logo depois, é tremor
    assert a.e["chamando"] and a.e["exibindo"], a.e
    s = f.read_bytes()
    v = struct.unpack(f"<{len(s) // 2}h", s)[::2]
    toques = [i for i in range(0, len(v) - 4410, 4410) if max(map(abs, v[i:i + 4410])) > 15000 and max(map(abs, v[max(0, i - 4410):i] or [0])) < 1500]
    assert len(toques) >= 2, ("tem que tocar de novo sozinha", toques)
    foto(a, "adulto-chamando")
    a.faz("b")
    assert not a.e["chamando"] and not a.e["falando"] and a.e["tela"] == "comunicar", a.e
    a.faz("w 20", "j CIMA", "w 20", "j CIMA", "w 5", "b", "w 13000")
    assert not a.e["chamando"], "desiste depois de 3 minutos"
    a.fim()


@teste
def joystick_repete_a_fala():
    a = App()
    a.comeca()
    a.faz("j DIR", "b", "j CIMA", "b", "j CIMA", "b")
    assert a.e["exibindo"] == "Quero água.", a.e
    while a.e["falando"]:
        a.faz("w 5")
    a.faz("w 20", "j BAIXO")
    assert a.e["falando"] and a.e["exibindo"], ("empurrar o joystick fala de novo", a.e)
    a.faz("b")
    assert not a.e["exibindo"] and not a.e["falando"], a.e
    a.faz("w 200")
    s = (a.dir / "uso.txt").read_text()
    assert s == "1 | -1 | Quero Água\n", ("ouvir de novo não conta como outra vez", s)
    a.fim()


@teste
def gravar_espera_o_silencio():
    """Gravar no cartão prende o som por um instante: não pode acontecer no meio de uma fala."""
    a = App()
    a.comeca()
    a.faz("j DIR", "b", "j CIMA", "b", "j CIMA", "b")
    while a.e["falando"]:
        assert not (a.dir / "uso.txt").exists(), "gravou com a voz falando"
        a.faz("w 3")
    a.faz("w 200")
    assert (a.dir / "uso.txt").exists()
    a.fim()


@teste
def cartao_com_as_palavras_da_versao_antiga():
    """Quem editou o palavras.txt da 0.3 não tem as seções novas: tudo continua funcionando."""
    velho = "[categoria] Básico | balao\nEu | eu\nQuero | quero\n[depois] inicio\nEu | eu\nQuero | quero\nSim | sim\n[depois] *\nAgora | agora\n[frases]\nSim | sim | Sim\n"
    a = App(palavras=velho)
    a.comeca()
    a.faz("j BAIXO", "b", "j CIMA", "b")
    assert a.e["exibindo"].startswith("Sim"), a.e
    a.faz("b", "w 20", "macaco 4000 5")
    a.fim()


@teste
def acentos():
    a = App()
    abre_tela(a, "letras")
    a.faz("b", "w 60")
    vistos = []
    for _ in range(6):
        a.vai_a(15)
        a.faz("b", "w 20")
        vistos.append(a.e["digitado"])
    assert vistos == ["á", "â", "ã", "à", "a", "á"], vistos
    a.vai_a(10)
    a.faz("b")
    assert a.e["digitado"] == "", a.e
    a.fim()


@teste
def favoritas_guarda_fala_e_apaga():
    a = App()
    a.comeca()
    a.faz("j DIR", "b", "j CIMA", "b")
    ate(a, 4), ate(a, 31)
    a.faz("b")
    assert (a.dir / "favoritas.txt").read_text() == "Quero Água\n", a.e
    a.vai_a(100)
    a.faz("b")
    assert a.e["exibindo"] == "Quero água.", a.e
    a.faz("b")
    assert a.e["tela"] == "comunicar" and a.e["dita"] == "Quero Água", ("depois de falar, a conversa segue na tela Comunicar", a.e)
    ate(a, 4), ate(a, 31), ate(a, 12)
    a.vai_a(100)
    a.faz("b")
    assert (a.dir / "favoritas.txt").read_text() == "", a.e
    a.fim()


@para_cada(VERSOES)
def desafio_ate_o_fim(versao):
    a = App(versao=versao)
    abre_tela(a, "desafio")
    certas = {p for _, alvo in VOCAB[versao][3] for p in alvo}
    for _ in range(3):
        for _ in range(12):
            for k in range(100, 106):
                if a.e["foco"] == 13:
                    break
                a.vai_a(k)
                if a.e["nome"] in certas:
                    a.faz("b", "w 20")
            if a.e["foco"] == 13:
                break
        assert a.e["foco"] == 13 and a.e["nome"] == "Outro desafio", a.e
        foto(a, f"{versao}-desafio-fim")
        a.faz("b", "w 20")
    a.faz("w 200")
    assert a.e["xp"] == (75 if versao == "infantil" else 0), a.e
    assert "estrelas=3" in (a.dir / ("ajustes-infantil.txt" if versao == "infantil" else "ajustes.txt")).read_text()
    a.fim()


@para_cada(VERSOES)
def ajustes_ficam_gravados(versao):
    crianca = versao == "infantil"
    a = App(versao=versao)
    abre_tela(a, "ajustes")
    for i in range(12):
        if i == 7 and not crianca:
            continue  # a escolha da voz só existe no infantil
        a.vai_a(100 + i)
        if i == 8:
            continue  # a varredura tira o joystick do comando; tem teste próprio
        a.faz("b")
    a.faz("w 200")
    s = (a.dir / ("ajustes-infantil.txt" if crianca else "ajustes.txt")).read_text()
    for c in (f"claro={1 - crianca}", f"modo={1 + crianca}", f"figuras={1 - crianca}", "feminino=1", "falar_palavra=0", "ler_ao_passar=1", "por_extenso=0",
              "botao=1", "segurar=1", "pausa=2", f"voz_adulta={int(crianca)}"):
        assert c in s, (c, s)
    assert not list(a.dir.glob("*.novo"))
    a.fim()


@teste
def contraste_das_cores():
    """Texto 4,5:1; símbolos, bordas e anel do escolhido 3:1. Vale para os quatro conjuntos de cores."""
    fonte = (DADOS.parent / "src/temas.c").read_text(encoding="utf-8")
    cores = [int(x, 16) for x in re.findall(r"0x([0-9a-f]{6})", fonte[fonte.index("TEMAS[4]"):])]
    assert len(cores) == 4 * 30, len(cores)

    def brilho(c):
        v = [(c >> k & 255) / 255 for k in (16, 8, 0)]
        r, g, b = (x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in v)
        return .2126 * r + .7152 * g + .0722 * b

    ruins = []
    for t in range(4):
        fundo, tinta, tinta2, prim, prim_tinta, sel, sel_tinta, anel, bom = cores[t * 30:t * 30 + 9]
        tipos = [cores[t * 30 + 9 + 3 * i:t * 30 + 12 + 3 * i] for i in range(7)]
        pares = [("texto", tinta, fundo, 4.5), ("texto fraco", tinta2, fundo, 4.5), ("texto fraco no balão", tinta2, tipos[0][0], 4.5), ("Falar", prim_tinta, prim, 4.5),
                 ("Falar no fundo", prim, fundo, 3), ("escolhido", sel_tinta, sel, 7), ("anel", anel, fundo, 3), ("barra", bom, tipos[0][0], 3)]
        for i, (f, b, s) in enumerate(tipos):
            pares += [(f"texto {i}", tinta, f, 7), (f"símbolo {i}", s, f, 4.5), (f"borda {i}", b, fundo, 3), (f"escolhido x {i}", sel, f, 3)]
        for nome, a, b, minimo in pares:
            x, y = sorted((brilho(a), brilho(b)), reverse=True)
            if (r := (x + .05) / (y + .05)) < minimo:
                ruins.append(f"tema {t} {nome}: {r:.2f} (mínimo {minimo})")
    assert not ruins, "\n".join(ruins)


@teste
def toda_palavra_tem_simbolo_nas_duas_versoes():
    from baixar_simbolos import tabela
    simbolos = {n: (tipo, crianca) for n, tipo, _, crianca in tabela()}
    for versao in VERSOES:
        parte = ""
        for l in (DADOS / ("palavras-infantil.txt" if versao == "infantil" else "palavras.txt")).read_text(encoding="utf-8").splitlines():
            if m := re.match(r"\[(\w+)\](.*)", l):
                parte = m[1]
                l = m[2] if parte == "categoria" else ""
            if l.strip() and l[0] != "#" and parte != "chamar":
                fig = l.split("|")[1].strip()
                assert fig in simbolos and simbolos[fig][1], (versao, l)


@para_cada(range(1, 5))
def varredura_so_com_um_botao(vel):
    """Monta e fala uma frase sem tocar no joystick."""
    a = App(f"varredura={vel} modo={vel - 1}")
    a.comeca()

    def espera(cond):
        for _ in range(4000):
            if cond(a.faz("w 6")):
                return a.faz("b")
        raise AssertionError(("a varredura não chegou", a.e))

    for _ in range(2):  # as palavras são o primeiro grupo
        espera(lambda e: e["nivel"] == 1 and e["foco"] == (100 if vel == 4 else -1))
        if a.e["nivel"] == 2:
            espera(lambda e: e["foco"] == 101)
    assert a.e["frase"] or a.e["dita"], a.e
    espera(lambda e: e["foco"] == 1)
    assert a.e["exibindo"], a.e
    a.fim()


@teste
def sem_voz_nenhuma():
    a = App(vozes=False)
    a.comeca()
    eu(a)
    a.faz("j CIMA", "b", "j CIMA", "b", "j CIMA", "b")
    assert a.e["exibindo"] == "Eu quero água", a.e
    a.faz("w 300")
    assert not a.e["exibindo"], a.e
    a.fim()


@teste
def arquivos_estragados():
    lixo = bytes(range(256)) * 40
    for f in ({"palavras": lixo}, {"palavras": "[categoria] X\n[depois] inicio\n"}, {"ajustes": lixo}, {"favoritas": lixo}, {"uso": lixo}, {"uso": "9 | 3 | \n-5 | 99 | oi\n7 | 2 | Quero Pão\n7 | 2 | Quero Suco\n"},
              {"palavras": lixo, "versao": "infantil"},
              {"minhas_palavras": b"\xff\xc3\n\xe2\x82\n" + b"a" * 3000 + b"\n"}, {"dicionario": lixo}):
        a = App(**f)
        a.comeca()
        a.faz("j DIR", "b")
        assert a.e["frase"] == "Quero", (f.keys(), a.e)
        a.faz("macaco 3000 7")
        a.fim()
    a = App()
    a.fim(guarda=True)
    for ruim in (lixo, b"", b"\n"):
        (a.dir / "versao.txt").write_bytes(ruim)
        a = App(versao=None, pasta=a.dir)
        a.comeca()
        assert a.e["tela"] == "quem", a.e
        a.fim(guarda=True)
    shutil.rmtree(a.dir)
    a = App("modo=99 figuras=-4 varredura=abc pausa=2")
    a.comeca()
    assert a.e["modo"] == 0
    a.fim()
    for corte in (0, 3, 15, 5000):  # cartão tirado no meio da cópia das vozes
        a = App(vozes=False)
        a.fim()
        a = App.__new__(App)
        d = pathlib.Path(tempfile.mkdtemp(prefix="comunica-corte-"))
        (d / "vozes.idx").write_bytes((VOZES / "vozes.idx").read_bytes()[:corte])
        (d / "vozes.dat").write_bytes(open(VOZES / "vozes.dat", "rb").read(corte))
        shutil.copy(d / "vozes.idx", d / "vozes-infantil.idx")
        r = subprocess.run([str(OBRA / "bancada-pc"), str(OBRA / "comunica-pc.so")], input="w 20\nb\nb\nj CIMA\nb\nw 60\nj CIMA\nb\nw 60\n",
                           text=True, capture_output=True, env={**os.environ, "COMUNICA_PASTA": str(d), "ASAN_OPTIONS": "detect_leaks=0"})
        assert r.returncode == 0, r.stderr[-800:]
        shutil.rmtree(d)


@para_cada(range(12))
def macaco(i):
    """Uso ao acaso, com verificação de memória."""
    a = App(versao=("adulto", "infantil", None, "infantil")[i % 4], ajustes=f"modo={i % 4} claro={i >> 1 & 1} varredura={(i % 5) if i > 4 else 0} ler_ao_passar={i >> 2 & 1} figuras={i & 1} segurar={i & 1} botao={i % 3}")
    a.comeca()
    for k in range(6):
        a.faz(f"macaco 9000 {i * 100 + k}")
    c = a.fim()
    c = {x for x in c if len(x) < 90}  # frase rápida enorme, montada ao acaso, termina em reticências
    assert not c, f"texto cortado: {c}"


@para_cada(range(3))
def no_processador_do_console(i):
    """O arquivo que vai para o cartão, num emulador de MIPS, com as bibliotecas do console."""
    if not A.qemu:
        return "pulado"
    aj, versao = f"modo={i}", "infantil" if i else "adulto"
    if i == 2:
        versao = None  # primeira vez, com a tela de escolha
    a, m = App(aj, versao=versao), App(aj, versao=versao, mips=True)
    for app in (a, m):
        app.comeca()
        app.faz("j CIMA", "b", "j CIMA", "b", "j DIR", "b", "macaco 6000 3")
        app.faz(f"f {app.dir}/x.ppm")
    assert a.e == m.e, (a.e, m.e)
    assert (a.dir / "x.ppm").read_bytes() == (m.dir / "x.ppm").read_bytes(), "imagem diferente"
    a.fim(), m.fim()


@teste
def som_sem_estouro():
    a = App()
    a.comeca()
    f = a.dir / "som.pcm"
    a.faz(f"som {f}", "j CIMA", "b", "w 60", "j CIMA", "b", "w 60", "j CIMA", "b", "w 60", "j CIMA", "b", "w 200", "som fim")
    s = f.read_bytes()
    v = struct.unpack(f"<{len(s) // 2}h", s)
    assert v[::2] == v[1::2], "os dois lados devem ser iguais"
    assert 9000 < max(map(abs, v)) < 32767, max(map(abs, v))
    assert a.tempo()["picos"] < 50
    a.fim()


def roda(t):
    nome, f = t
    try:
        r = f()
        return nome, r or "ok", ""
    except Exception as e:
        return nome, "FALHOU", f"{e}\n{traceback.format_exc(limit=3)}"


if __name__ == "__main__":
    if A.fotos:
        pathlib.Path(A.fotos).mkdir(parents=True, exist_ok=True)
    ruins = 0
    TESTES = [t for t in TESTES if A.so in t[0]]
    with cf.ThreadPoolExecutor(min(10, (os.cpu_count() or 4) // 2 + 1)) as ex:
        for nome, r, det in ex.map(roda, TESTES):
            print(("✓" if r == "ok" else "–" if r == "pulado" else "✗"), nome, "" if r == "ok" else r)
            if det:
                ruins += 1
                print("    " + det[:1500].replace("\n", "\n    "))
    print(f"{len(TESTES) - ruins} de {len(TESTES)} testes passaram")
    sys.exit(bool(ruins))

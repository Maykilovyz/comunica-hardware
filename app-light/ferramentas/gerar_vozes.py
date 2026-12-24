#!/usr/bin/env python3
"""Grava, no computador, todas as falas que o console vai tocar (voz Piper, sem internet).

O SF3000 não tem força para gerar voz. Então cada frase provável ("Eu quero ir ao banheiro, por favor.")
é gravada inteira, e um dicionário cobre as palavras escritas letra por letra.

uso: gerar_vozes.py --modelo voz.onnx --saida PASTA [--frequencia pt_br_50k.txt --palavras 9000]
Gera em PASTA a voz adulta (vozes.idx, vozes.dat), com tudo das duas versões, a voz de criança
(vozes-infantil.idx, vozes-infantil.dat), com as palavras da versão infantil, e dicionario.txt.
Rode de novo depois de mudar dados/palavras.txt ou palavras-infantil.txt: o que já foi gravado fica
guardado em --cache e só o que é novo é refeito.
"""
import argparse
import ctypes
import hashlib
import multiprocessing as mp
import os
import pathlib
import re
import struct
import subprocess
import tempfile

AQUI = pathlib.Path(__file__).resolve().parent
TAXA = 22050

LETRAS = dict(a="á", b="bê", c="cê", d="dê", e="é", f="éfe", g="gê", h="agá", i="i", j="jóta", k="cá", l="éle", m="ême",
              n="êne", o="ó", p="pê", q="quê", r="érre", s="ésse", t="tê", u="u", v="vê", w="dáblio", x="xis", y="ípsilon",
              z="zê", ç="cê cedilha")
NUMEROS = "zero um dois três quatro cinco seis sete oito nove".split()

PARA = {"casa": "para casa", "escola": "para a escola", "quarto": "para o quarto", "hospital": "para o hospital",
        "parque": "ao parque", "banheiro": "ao banheiro", "rua": "para a rua", "mercado": "ao mercado", "trabalho": "para o trabalho"}
QUEM = {"mãe": "a minha mãe", "pai": "o meu pai", "amigo": "o meu amigo", "professor": "o professor", "médico": "o médico",
        "enfermeiro": "o enfermeiro", "família": "a minha família", "mamãe": "a mamãe", "papai": "o papai", "vovó": "a vovó",
        "vovô": "o vovô", "professora": "a professora", "irmão": "o meu irmão", "irmã": "a minha irmã"}
JUNTO = {"abraço": "um abraço", "colo": "colo"}
COISAS = {"celular": "o celular", "televisão": "a televisão", "óculos": "os meus óculos", "cobertor": "o cobertor", "travesseiro": "o travesseiro",
          "roupa": "a minha roupa", "cadeira": "a cadeira", "ventilador": "o ventilador", "remédio": "o remédio"}  # "quero o celular", "preciso do celular"
FAZER = {"xixi": "fazer xixi", "cocô": "fazer cocô"}
VERBOS = {"brincar", "passear", "ouvir música", "assistir", "desenhar", "dormir", "comer", "sair", "descansar", "jogar",
          "tomar banho", "ler um livro", "ler", "conversar", "deitar", "sentar", "dançar", "ficar sozinho", "ficar sozinha"}
COMIDAS = ["Pão", "Fruta", "Suco", "Leite", "Maçã", "Banana", "Café", "Arroz", "Feijão", "Carne", "Doce", "Água"]
PESSOAS, LUGARES = "Mãe Pai Amigo Professor Médico Enfermeiro Família".split(), ["Casa", "Escola", "Quarto", "Hospital", "Parque", "Banheiro"]
RUA = ["Rua", "Mercado", "Trabalho"]
CUIDADOS = ["Tomar banho", "Escovar os dentes", "Trocar de roupa", "Sentar", "Deitar", "Levantar"]
OBJETOS = ["Celular", "Televisão", "Óculos", "Cobertor", "Travesseiro", "Roupa", "Cadeira", "Ventilador"]
EXTRAS = {  # o que a pessoa pode pegar nas categorias, além do que o app sugere
    "quero": COMIDAS + PESSOAS + LUGARES + RUA + CUIDADOS + OBJETOS + ["Remédio", "Ajuda", "Mais", "Jogar", "Ler"],
    "quer": COMIDAS + ["Banheiro", "Dormir", "Descansar", "Ouvir música", "Assistir", "Desenhar", "Ajuda", "Mais"],
    "preciso": COMIDAS + PESSOAS + LUGARES + CUIDADOS + OBJETOS + ["Dormir", "Comer", "Sair", "Conversar", "Ficar sozinho"],
    "gosto": COMIDAS[:-1] + PESSOAS + ["Dormir", "Comer", "Sair", "Conversar", "Jogar", "Ler", "Ficar sozinho"],
    "gosta": COMIDAS[:-1] + ["Dormir", "Desenhar", "Sair"],
    "vou": LUGARES + RUA + CUIDADOS + ["Comer", "Brincar", "Descansar", "Assistir", "Conversar", "Ler"], "está": ["Com dor", "Com fome", "Com sede", "Com medo", "Com frio", "Com calor"],
}
COMIDAS_INF = ["Suco", "Leite", "Fruta", "Pão", "Banana", "Maçã", "Comida", "Biscoito", "Sorvete", "Doce", "Água"]
PESSOAS_INF = ["Mamãe", "Papai", "Vovó", "Vovô", "Irmão", "Irmã", "Amigo", "Professora"]
CUIDADOS_INF = ["Tomar banho", "Escovar os dentes", "Trocar de roupa", "Xixi", "Cocô"]
BRINQUEDOS = ["Bola", "Boneca", "Carrinho", "Celular", "Dançar"]
EXTRAS_INF = {
    "quero": COMIDAS_INF + PESSOAS_INF + LUGARES + ["Remédio", "Ajuda", "Mais", "Descansar", "Jogar", "Ler um livro", "Sair"] + CUIDADOS_INF + BRINQUEDOS,
    "quer": COMIDAS_INF + ["Dormir", "Descansar", "Ouvir música", "Assistir", "Jogar", "Ler um livro", "Colo", "Abraço", "Ajuda", "Mais"],
    "preciso": COMIDAS_INF + PESSOAS_INF + LUGARES + CUIDADOS_INF + ["Descansar", "Abraço", "Sair"],
    "gosto": COMIDAS_INF + PESSOAS_INF + ["Dormir", "Jogar", "Ler um livro", "Tomar banho", "Colo", "Abraço", "Escola", "Dançar", "Bola", "Boneca"],
    "gosta": COMIDAS_INF + ["Dormir", "Assistir", "Jogar", "Ler um livro", "Colo", "Abraço"],
    "vou": LUGARES + ["Descansar", "Desenhar", "Tomar banho", "Jogar", "Assistir", "Ouvir música", "Ler um livro", "Sair"],
    "está": ["Com dodói", "Com fome", "Com sede", "Com sono", "Com medo", "Cansado", "Cansada"],
    "oi": ["Vovó", "Vovô"],
}
INTERFACE = """Falar|Mais palavras|Mais|Apagar|Frases|Menu|Voltar|Prontas|Guardadas|Guardar a atual|Apagar uma|Qual apagar?|
Pôr na frase|Ouvir|Guardar|Espaço|Escrever|Letras|Desafio|Fazer desafio|Outro desafio|Limpar a frase|Ajustes|Tela|Voz|Controle|Ajuda|
Testar o controle|Chamar alguém|Trocar versão|Versão adulta|Versão infantil|Meu Guri|Minhas palavras|muito bem|tente outra palavra|acento""".replace("\n", "").split("|")
AJUSTES = {"Voz": "De criança|De adulto", "Cores": "Escuras|Claras", "Escolher palavras": "Roda de 8|Roda de 4|Prancha|Carrossel",
           "Figuras nas palavras": "Não|Sim", "Quem fala diz": "obrigado|obrigada",
           "Falar cada palavra": "Não|Sim", "Ler ao passar": "Não|Sim", "Completar a frase": "Não|Sim",
           "Varredura": "Desligada|Muito lenta|Lenta|Média|Rápida", "Confirmar com": "A B X Y|Só o A|Qualquer botão",
           "Frases rápidas": "Fixas|Aprendem", "Joystick segurado": "Anda 1 vez|Continua", "Pausa ao confirmar": "Nenhuma|Curta|Média|Longa"}
# Não aparecem como sugestão (mas são faladas, se a pessoa escrever tudo).
SEM_SUGERIR = set("""merda merdas porra caralho puta putas puto putos foder fode foda fodido fodida foda-se fodeu buceta boceta cu cuzão
bosta bostas cacete viado viados vadia vadias vagabunda vagabundo vagabundos cona rabo pau pinto piroca bunda bundas cagar cagada mijar
mijo arrombado escroto escrota otário otária babaca babacas idiota idiotas imbecil imbecis retardado retardada estuprar estupro transar
transa transando nazista drogas cocaína heroína maconha matar matou matei mate mata matando matá-lo assassino assassinato assassinos
assassina cadáver cadáveres suicídio sexo sexual pornô prostituta prostitutas""".split())


def chave(s):
    """Igual a t_chave() do programa: minúsculas, sem pontuação, um espaço entre palavras."""
    return " ".join("".join(c if re.match(r"[a-z0-9ß-öø-ÿ-]", c) else " " for c in s.lower()).split())


def ler_vocabulario(caminho):
    """(categorias, sugestões, frases, desafios, soltas): soltas são as respostas, as frases rápidas e o que a campainha diz."""
    cat, dep, frases, desafios, soltas, atual, tipo = {}, {}, [], [], {}, None, None
    for linha in pathlib.Path(caminho).read_text(encoding="utf-8-sig").splitlines():
        linha = linha.strip()
        if not linha or linha.startswith("#"):
            continue
        m = re.match(r"\[(\w+)\]\s*(.*)", linha)
        if m:
            tipo, nome = m[1], m[2].split("|")[0].strip()
            atual = {"categoria": cat, "depois": dep}.get(tipo, {}).setdefault(nome.lower() if tipo == "depois" else nome, [])
            continue
        p = [x.strip() for x in linha.split("|")] + ["", "", ""]
        if tipo in ("respostas", "rapidas", "chamar"):
            soltas.setdefault(tipo, []).append((p[0], p[2]))
        elif tipo in ("categoria", "depois"):
            atual.append((p[0], p[2]))
        elif tipo == "frases":
            frases.append((p[0], p[2] or p[0], p[3]))
        elif tipo == "desafios":
            desafios.append((p[0], [a.strip() for a in p[2].split(",")]))
    return cat, dep, frases, desafios, soltas


def sugeridas(dep, palavra):
    """Igual a dados_depois() do programa, menos a lista "*": "Não quero" sugere o mesmo que "quero"."""
    return dep.get(re.sub("^não ", "", palavra.lower()))


def completa(palavras):
    """["Eu","Quero","Banheiro","Por favor"] -> "Eu quero ir ao banheiro, por favor." """
    palavras = [p for x in palavras for p in (["Não", x[4:]] if x.lower().startswith("não ") else [x])]
    pergunta = palavras[0].lower() in ("você", "pode") and len(palavras) > 1
    s, antes = "", ""
    for i, original in enumerate(palavras):
        p = t = original.lower().rstrip("?")
        if antes in ("quero", "quer", "preciso") and p in PARA:
            t = "ir " + PARA[p]
        elif antes == "vou" and p in PARA:
            t = PARA[p]
        elif p in FAZER:
            t = FAZER[p]
        elif antes in ("quero", "quer"):
            t = "assistir televisão" if p == "televisão" else QUEM.get(p) or JUNTO.get(p) or COISAS.get(p) or p
        elif antes in ("preciso", "gosto", "gosta"):
            if p in QUEM or p in COISAS:
                t = "d" + (QUEM.get(p) or COISAS[p])
            elif p == "você":
                t = "de você"
            elif p in JUNTO:
                t = "de " + JUNTO[p]
            elif p == "escola":
                t = "da escola"
            elif antes != "preciso" and p in VERBOS or p in map(str.lower, COMIDAS + COMIDAS_INF + BRINQUEDOS[:3]) or p == "ajuda":
                t = "de " + p
        elif p == "me virar":
            t = "me virar de lado"
        if pergunta and p in ("obrigado", "obrigada"):
            return s[0].upper() + s[1:] + "? " + p.capitalize() + "."
        virgula = p in ("por favor", "obrigado", "obrigada") or (i == 1 and antes in ("sim", "oi", "tchau"))
        s += (", " if virgula else " ") * bool(s) + t
        antes = p
    fim = "?" if pergunta else "!" if palavras[0].lower() == "oi" and len(palavras) > 1 else "."
    return s[0].upper() + s[1:] + fim


def frases_provaveis(dep, extras, na_hora=()):
    achadas = {}
    fim = dep["*"]

    def segue(caminho, fem):
        if len(caminho) > 1:
            achadas.setdefault(chave(" ".join(caminho)), completa(caminho))
        if len(caminho) >= 6:
            return
        ultima = caminho[-1].lower()
        proximas = sugeridas(dep, ultima)
        ultima = re.sub("^não ", "", ultima)
        for p, f in proximas or []:
            segue(caminho + [f if fem and f else p], fem)
        if proximas and ultima != "comer" and not ultima.startswith("com dor"):
            for p in extras.get(ultima, []):
                segue(caminho + [p], fem)
        else:  # frase pronta: pode levar "por favor", "agora"...
            for p, f in fim:
                c = caminho + [f if fem and f else p]
                achadas.setdefault(chave(" ".join(c)), completa(c))

    for fem in (False, True):
        for p, f in dep["inicio"]:
            if chave(p) in na_hora:  # "Sim" é falado na hora: nada vem depois
                continue
            segue([f if fem and f else p], fem)
    return achadas


def dicionario(arquivo, quantas):
    from spylls.hunspell import Dictionary
    d = Dictionary.from_files("/usr/share/hunspell/pt_BR")
    boas = []
    for linha in open(arquivo, encoding="utf-8"):
        p = linha.split()[0].lower()
        if not re.fullmatch(r"[a-zà-öø-ÿ]+(-[a-zà-öø-ÿ]+)*", p) or (len(p) == 1 and p not in "aeoéà"):
            continue
        if d.lookup(p):
            boas.append(p)
        elif d.lookup(p.capitalize()):
            boas.append(p.capitalize())  # nome próprio
        if len(boas) >= quantas:
            break
    return boas


# ---- gravação ----
def ritmo(texto, infantil=False):
    """Frases saem mais devagar que o normal da voz, para quem ouve entender bem."""
    return (1.3 if " " in texto else 1.12) if infantil else 1.22 if " " in texto else 1.0


TOM, GARGANTA = 1.95, 1.2  # voz de criança: quase uma oitava acima e com a "caixa de som" da boca 20% menor


def de_crianca(som):
    """Transforma a voz adulta em voz de criança. Só acelerar o som deixaria a fala rápida e com efeito de esquilo;
    aqui o tom e o timbre mudam separados e a duração fica igual."""
    import numpy as np
    import pyworld
    x = som.astype(np.float64) / 32768
    f0, tempo = pyworld.harvest(x, TAXA, f0_floor=60, f0_ceil=400)
    f0 = pyworld.stonemask(x, f0, tempo, TAXA)
    timbre, ar = pyworld.cheaptrick(x, f0, tempo, TAXA), pyworld.d4c(x, f0, tempo, TAXA)
    n = timbre.shape[1]
    de = np.minimum(np.arange(n) / GARGANTA, n - 1)
    a, resto = de.astype(int), de % 1
    b = np.minimum(a + 1, n - 1)
    estica = lambda m: np.ascontiguousarray(m[:, a] * (1 - resto) + m[:, b] * resto)
    y = pyworld.synthesize(f0 * TOM, np.exp(estica(np.log(timbre + 1e-16))), np.clip(estica(ar), 0, 1), TAXA)
    return (np.clip(y, -1, 1) * 32767).astype(np.int32)


ALVO, TETO = 10 ** (-14 / 20), 28000 / 32768  # volume médio que toda fala deve ter e o pico máximo


def nivela(som):
    """Deixa todas as falas com o mesmo volume. Só igualar o pico não basta: o ouvido percebe a média, e uma
    palavra com um estalo forte ficava até 7 dB mais baixa que as outras. O que passaria do teto é abaixado
    aos poucos, 5 ms antes e depois, sem distorcer."""
    import numpy as np
    x = som.astype(np.float64) / 32768
    n = len(x) // 441
    if not n:
        return som
    e = (x[:n * 441].reshape(n, 441) ** 2).mean(1)  # energia a cada 20 ms; as pausas não contam
    x *= min(ALVO / np.sqrt(e[e > e.max() / 100].mean() + 1e-12), 4)
    preciso = np.minimum(1, TETO / np.maximum(np.abs(x), 1e-9))
    j = np.lib.stride_tricks.sliding_window_view(np.pad(preciso, 110, constant_values=1), 221).min(1)
    peso = np.hanning(113)[1:-1]
    g = np.convolve(np.pad(j, 55, mode="edge"), peso / peso.sum(), "valid")
    return (x * np.minimum(g, preciso) * 32767).astype(np.int32)


_voz = _lib = None


def _prepara(modelo, lib):
    global _voz, _lib
    os.nice(15)
    import onnxruntime
    normal = onnxruntime.InferenceSession

    def uma_linha(*a, **k):  # cada processo usa um núcleo só
        o = k.get("sess_options") or onnxruntime.SessionOptions()
        o.intra_op_num_threads = o.inter_op_num_threads = 1
        k["sess_options"] = o
        return normal(*a, **k)

    onnxruntime.InferenceSession = uma_linha
    from piper import PiperVoice
    _voz = PiperVoice.load(modelo)
    _lib = ctypes.CDLL(lib)


def _grava(tarefa):
    import numpy as np
    from piper import SynthesisConfig
    texto, destino, infantil = tarefa
    if texto.endswith(".mp3"):  # gravação pronta
        som = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", texto, "-ac", "1", "-ar", str(TAXA), "-f", "s16le", "-"],
                                           check=True, capture_output=True).stdout, dtype=np.int16).astype(np.int32)
    else:
        som = np.concatenate([c.audio_int16_array for c in _voz.synthesize(texto, SynthesisConfig(length_scale=ritmo(texto, infantil)))]).astype(np.int32)
        if infantil:
            som = de_crianca(som)
    forte = np.flatnonzero(np.abs(som) > 260)
    if len(forte):  # tira o silêncio das pontas
        som = som[max(0, forte[0] - 330): forte[-1] + 1100]
    som = nivela(som)
    n = min(200, len(som) // 4)
    som[:n] = som[:n] * np.arange(n) // n
    som[-n:] = som[-n:] * np.arange(n, 0, -1) // n
    som = np.ascontiguousarray(som, dtype=np.int16)
    saida = ctypes.create_string_buffer((len(som) + 1) // 2)
    _lib.comprime(som.ctypes.data_as(ctypes.c_void_p), len(som), saida)
    tmp = destino + f".{os.getpid()}"
    with open(tmp, "wb") as f:
        f.write(struct.pack("<I", len(som)) + saida.raw)
    os.replace(tmp, destino)


def resumo(k):
    a, b = 2166136261, 3735928559
    for c in k.encode():
        a, b = (a ^ c) * 16777619 & 0xFFFFFFFF, (b ^ c) * 16777619 & 0xFFFFFFFF
    return a, b


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--modelo", required=True)
    ap.add_argument("--saida", required=True)
    ap.add_argument("--vocabulario", default=AQUI.parent / "dados/palavras.txt")
    ap.add_argument("--infantil", default=AQUI.parent / "dados/palavras-infantil.txt")
    ap.add_argument("--guri", default=AQUI.parent.parent / "historico/light-raspberry/assets/audio/fala-guri.mp3", help="a fala do Guri na abertura")
    ap.add_argument("--minhas", nargs="*", default=[], help="minhas-palavras.txt e minhas-palavras-infantil.txt do cartão, para gravar também as palavras da pessoa")
    ap.add_argument("--frequencia")
    ap.add_argument("--palavras", type=int, default=9000)
    ap.add_argument("--cache", default=os.path.expanduser("~/.cache/comunica-vozes"))
    ap.add_argument("--processos", type=int, default=4)
    a = ap.parse_args()
    saida, cache = pathlib.Path(a.saida), pathlib.Path(a.cache)
    saida.mkdir(parents=True, exist_ok=True)

    adulto, infantil = ler_vocabulario(a.vocabulario), ler_vocabulario(a.infantil)
    palavras = dicionario(a.frequencia, a.palavras) if a.frequencia else []
    if palavras:
        (saida / "dicionario.txt").write_text("\n".join(p for p in palavras if p not in SEM_SUGERIR) + "\n", encoding="utf-8")
    minhas = [p.strip() for f in a.minhas if os.path.exists(f) for p in pathlib.Path(f).read_text(encoding="utf-8").split("\n") if p.strip()]
    marca = hashlib.sha256(pathlib.Path(a.modelo).read_bytes()).hexdigest()[:12]
    pasta = cache / marca
    pasta.mkdir(parents=True, exist_ok=True)

    vozes = [("vozes", False, junta_falas([(adulto, EXTRAS), (infantil, EXTRAS_INF)], minhas, palavras)),
             ("vozes-infantil", True, junta_falas([(infantil, EXTRAS_INF)], minhas, []))]
    if os.path.exists(a.guri):
        vozes[1][2]["guri ola"] = (str(a.guri), "")
    faltam = {}
    for nome, crianca, falas in vozes:
        print(f"{nome}: {len(falas)} falas", flush=True)
        for texto, _ in falas.values():
            d = lugar_no_cache(pasta, texto, crianca)
            if not os.path.exists(d):
                faltam[d] = (texto, d, crianca)
    with tempfile.TemporaryDirectory() as tmp:
        lib = os.path.join(tmp, "adpcm.so")
        subprocess.run(["gcc", "-O2", "-shared", "-fPIC", "-o", lib, str(AQUI / "adpcm.c")], check=True)
        print(f"{len(faltam)} para gravar agora", flush=True)
        if faltam:
            with mp.get_context("spawn").Pool(a.processos, _prepara, (a.modelo, lib)) as p:
                for i, _ in enumerate(p.imap_unordered(_grava, faltam.values(), chunksize=8), 1):
                    if i % 1000 == 0:
                        print(f"  {i} de {len(faltam)}", flush=True)
    for nome, crianca, falas in vozes:
        escreve_banco(saida / nome, falas, pasta, crianca)


def junta_falas(vocabularios, minhas, palavras):
    """Tudo que uma voz precisa dizer: chave -> (texto falado, por extenso ou "")."""
    falas = {}

    def poe(k, texto, escrito=""):
        falas.setdefault(chave(k), (texto, escrito))

    for (_, dep, _, _, soltas), extras in vocabularios:
        for k, t in frases_provaveis(dep, extras, {chave(p) for p, _ in soltas.get("respostas", [])}).items():
            poe(k, t, t)
    for (cat, dep, frases, desafios, soltas), _ in vocabularios:
        for lista in soltas.values():
            for p, f in lista:
                for x in (p, f):
                    if x:
                        poe(x, x if x[-1] in "?!" else x + ".")
        for lista in [*cat.values(), *dep.values()]:
            for p, f in lista:
                poe(p, p if p[-1] in "?!" else p + ".")
                if f:
                    poe(f, f + ".")
        for nome, m, f in frases:
            for t in (nome, m, f):
                if t:
                    poe(t, t if t[-1] in "?!" else t.rstrip(".") + ".")
        for p, alvo in desafios:
            poe(p, p)
            poe(" ".join(alvo), completa(alvo), completa(alvo))
        for t in cat:
            poe(t, t + ".")
    for t in [*INTERFACE, *(f"{n}: {o}" for n, ops in AJUSTES.items() for o in ops.split("|"))]:
        poe(t, t if t.endswith("?") else t + ".")
    for l, nome in LETRAS.items():
        poe("letra " + l, nome + ".")
    for i, nome in enumerate(NUMEROS):
        poe(f"letra {i}", nome + ".")
        poe(str(i), nome + ".")
    for p in [*minhas, *palavras]:
        poe(p, p + ".")
    falas.pop("", None)
    return falas


def lugar_no_cache(pasta, texto, crianca):
    if texto.endswith(".mp3"):
        return str(pasta / hashlib.sha256(pathlib.Path(texto).read_bytes()).hexdigest()[:24])
    r = ritmo(texto, crianca)
    texto = "nivelado " + texto
    marca = f"crianca {TOM} {GARGANTA} {r} {texto}" if crianca else texto if r == 1 else f"{r} {texto}"
    return str(pasta / hashlib.sha256(marca.encode()).hexdigest()[:24])


def escreve_banco(caminho, falas, pasta, crianca):
    """caminho.idx (chaves em ordem, posições e frases por extenso) e caminho.dat (o som)."""
    indice, textos, pos, lugar = [], bytearray(b"\0"), 0, {}
    with open(f"{caminho}.dat", "wb") as f:
        for k, (texto, escrito) in falas.items():
            onde = lugar_no_cache(pasta, texto, crianca)
            if onde not in lugar:
                b = pathlib.Path(onde).read_bytes()
                lugar[onde] = (pos, struct.unpack("<I", b[:4])[0])
                f.write(b[4:])
                pos += len(b) - 4
            t = 0
            if escrito:
                t = len(textos)
                textos += escrito.encode() + b"\0"
            indice.append((*resumo(k), *lugar[onde], t))
    indice.sort()
    assert all(x[:2] != y[:2] for x, y in zip(indice, indice[1:])), "duas falas com o mesmo resumo"
    with open(f"{caminho}.idx", "wb") as f:
        f.write(struct.pack("<4sIII", b"CMV1", len(indice), len(textos), TAXA))
        for i in indice:
            f.write(struct.pack("<5I", *i))
        f.write(textos)
    print(f"pronto: {len(indice)} falas, {pos / 1e6:.0f} MB em {caminho}.dat", flush=True)


if __name__ == "__main__":
    main()

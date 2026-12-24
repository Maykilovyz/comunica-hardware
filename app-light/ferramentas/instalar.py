#!/usr/bin/env python3
"""Instala o Comunica em um cartão do SF3000 que já tem o sistema do console.

  python3 instalar.py CARTAO                       instala ou atualiza
  python3 instalar.py CARTAO --sem-abrir-sozinho   o Comunica fica como único item do menu, sem abrir ao ligar
  python3 instalar.py CARTAO --desfazer            volta o cartão como era

CARTAO é onde o cartão está montado, por exemplo /media/usuario/ABCD-1234.
As palavras, favoritas e ajustes das duas versões (adulta e infantil) continuam no cartão ao atualizar.
Só troca 4 arquivos do sistema (nenhum da lista protegida) e guarda os originais em comunica/original/.
Nunca apaga jogos: eles só deixam de aparecer no menu. NUNCA use o cartão original do console.
"""
import argparse
import hashlib
import os
import pathlib
import re
import shutil
import sys

AQUI = pathlib.Path(__file__).resolve().parent
SDCARD = "/mnt/sdcard"
JOGO = "ATARI/Comunica.A26"
NUCLEO = "cubegm/cores/libemu_stella.so"  # o único programa que o console usa para abrir arquivos .A26
TROCADOS = [NUCLEO, "ATARI/filelist.csv", "cubegm/setting.xml", "cubegm/xgame-logo.bmp"]
PASTAS_DE_JOGOS = "ATARI FC SFC GB GBA GBC GG MAME MD NGPC PCE PS SMS WSC".split()


def erro(m):
    sys.exit("ERRO: " + m)


def checar_cartao(cartao, teste):
    cartao = pathlib.Path(os.path.realpath(cartao))
    if not teste:
        for m in (l.split() for l in open("/proc/mounts")):
            if m[1].encode().decode("unicode_escape") == str(cartao):
                break
        else:
            erro(f"{cartao} não é um cartão montado")
        if m[2] != "vfat":
            erro(f"o cartão está em {m[2]}; precisa ser FAT32")
        if "ro" in m[3].split(","):
            erro("o cartão está montado só para leitura")
        real = os.path.realpath(f"/sys/class/block/{os.path.basename(m[0])}")
        disco = os.path.dirname(real) if os.path.exists(real + "/partition") else real
        if open(disco + "/removable").read().strip() != "1" and "/mmc" not in real:
            erro(f"{m[0]} não é um cartão removível; nada foi gravado")
    for f in ("cubegm/rkgame", "cubegm/vmlinux.uImage", "cubegm/setting.xml", NUCLEO):
        if not (cartao / f).is_file():
            erro(f"falta {f}. Copie antes para ele o sistema do seu console; veja o README")
    jogos = sum(1 for p in PASTAS_DE_JOGOS if (cartao / p).is_dir() for f in (cartao / p).iterdir() if f.is_file())
    if jogos > 100:
        erro(f"este cartão tem {jogos} arquivos de jogos e parece ser o ORIGINAL do console. Use outro cartão.")
    return cartao


def sha(c, do_cartao=False):
    h = hashlib.sha256()
    with open(c, "rb") as f:
        if do_cartao:  # lê do cartão de verdade, não da memória do PC
            os.posix_fadvise(f.fileno(), 0, 0, os.POSIX_FADV_DONTNEED)
        while b := f.read(1 << 20):
            h.update(b)
    return h.digest()


def ajusta_xml(x, sozinho):
    alvo = f"{SDCARD}/{JOGO}" if sozinho else ""
    x, n = re.subn(r'<autorun file="[^"]*" driver="[^"]*" />', f'<autorun file="{alvo}" driver="" />', x)
    if n != 1:
        erro("não reconheci o setting.xml deste cartão; nada foi gravado")
    # sem atalhos: SELECT+START e parecidos não tiram a pessoa do Comunica
    return re.sub(r"<(gamemenuhotkey|quicksavehotkey|quickloadhotkey|quicksnaphotkey|savestatehotkey|selectcoreskey)>[^<]*<",
                  r"<\1>DISABLE<", x)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cartao")
    ap.add_argument("--obra", default=os.path.expanduser("~/Projetos/sf3000/construcao"), help="pasta com o programa compilado e as vozes")
    ap.add_argument("--sem-abrir-sozinho", action="store_true")
    ap.add_argument("--desfazer", action="store_true")
    ap.add_argument("--teste", action="store_true", help=argparse.SUPPRESS)
    a = ap.parse_args()
    cartao, obra = checar_cartao(a.cartao, a.teste), pathlib.Path(a.obra)
    original = cartao / "comunica/original"

    if a.desfazer:
        if not original.is_dir():
            erro("não achei comunica/original neste cartão")
        for f in TROCADOS:
            shutil.copyfile(original / f.replace("/", "__"), cartao / f)
        for f in (JOGO, "ATARI/images/Comunica.png"):
            (cartao / f).unlink(missing_ok=True)
        os.sync()
        print("O cartão voltou a ser como antes. A pasta comunica/ ficou, com as palavras e favoritas da pessoa.")
        return

    tarefas = [(obra / "libemu_comunica.so", NUCLEO), (obra / "imagens/xgame-logo.bmp", "cubegm/xgame-logo.bmp"),
               (obra / "imagens/Comunica.png", "ATARI/images/Comunica.png"), (AQUI.parent / "dados/palavras.txt", "comunica/palavras.txt"),
               (AQUI.parent / "dados/palavras-infantil.txt", "comunica/palavras-infantil.txt")]
    tarefas += [(obra / "vozes" / f, "comunica/" + f) for f in ("vozes.idx", "vozes.dat", "vozes-infantil.idx", "vozes-infantil.dat", "dicionario.txt")]
    for o, _ in tarefas:
        if not o.is_file():
            erro(f"falta {o}; veja o README")
    xml = (cartao / "cubegm/setting.xml").read_text(encoding="utf-8")
    novo_xml = ajusta_xml(xml, not a.sem_abrir_sozinho)
    if shutil.disk_usage(cartao).free < sum(o.stat().st_size for o, _ in tarefas) + 20 * 2**20:
        erro("não há espaço livre no cartão")

    original.mkdir(parents=True, exist_ok=True)
    for f in TROCADOS:
        guardado = original / f.replace("/", "__")
        if not guardado.exists():
            shutil.copyfile(cartao / f, guardado)
            if sha(guardado) != sha(cartao / f):
                erro("a cópia de segurança não ficou igual; nada foi trocado")
    os.sync()

    gravados = []
    for o, d in tarefas:
        destino = cartao / d
        destino.parent.mkdir(parents=True, exist_ok=True)
        if destino.exists() and destino.stat().st_size == o.stat().st_size and sha(destino) == sha(o):
            continue
        if destino.exists() and destino.name.startswith("palavras"):  # alguém pode ter mudado as palavras no cartão: guarda antes de trocar
            n, copias = 1, [f.read_bytes() for f in destino.parent.glob(destino.stem + "-anterior*.txt")]
            while (guarda := destino.with_name(f"{destino.stem}-anterior{n if n > 1 else ''}.txt")).exists():
                n += 1
            if destino.read_bytes() not in copias:
                shutil.copyfile(destino, guarda)
                print(f"as palavras que estavam no cartão ficaram em comunica/{guarda.name}")
        print(f"gravando {d} ({o.stat().st_size / 1e6:.1f} MB)", flush=True)
        shutil.copyfile(o, destino)
        gravados.append((o, destino))
    (cartao / JOGO).write_bytes(bytes(4096))  # arquivo de enfeite: o menu só precisa que ele exista
    (cartao / "ATARI/filelist.csv").write_bytes("\ufeffComunica.A26,Comunica,Comunica\n".encode())
    (cartao / "cubegm/setting.xml").write_text(novo_xml, encoding="utf-8")
    os.sync()
    print("relendo o cartão para conferir...", flush=True)
    for o, d in gravados:
        if sha(o) != sha(d, True):
            erro(f"{d} não ficou igual ao original; tente de novo ou troque de cartão")
    print("OK. Ejete o cartão com segurança antes de tirar.")


if __name__ == "__main__":
    main()

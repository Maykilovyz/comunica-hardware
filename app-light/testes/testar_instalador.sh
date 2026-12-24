#!/bin/sh
# Testa o instalador numa pasta que imita o cartão. uso: testar_instalador.sh PASTA_sf3000 OBRA
set -e
AQUI=$(cd "$(dirname "$0")/.." && pwd); SF=$1; OBRA=$2; C=$(mktemp -d); trap 'rm -rf "$C"' EXIT
cp -a "$SF/sistema-sf3000/cubegm" "$SF/sistema-sf3000/ATARI" "$C/"; mkdir -p "$C/rootfs/usr/bin"; cp -a "$SF/sistema-sf3000/rootfs/usr/bin/cubevol" "$C/rootfs/usr/bin/"
cp -a "$C" "$C.antes"; trap 'rm -rf "$C" "$C.antes"' EXIT
python3 "$AQUI/ferramentas/instalar.py" "$C" --obra "$OBRA" --teste
python3 "$SF/sf3000.py" conferir "$C"
grep -q 'autorun file="/mnt/sdcard/ATARI/Comunica.A26" driver=""' "$C/cubegm/setting.xml"; grep -c DISABLE "$C/cubegm/setting.xml"
python3 -c "import sys,xml.dom.minidom as x; x.parseString('<r>'+open(sys.argv[1],encoding='utf-8').read().split('?>',1)[1]+'</r>')" "$C/cubegm/setting.xml"
test -s "$C/comunica/palavras-infantil.txt" && test -s "$C/comunica/vozes-infantil.dat"
echo "claro=1" > "$C/comunica/ajustes.txt"; echo "xp=300" > "$C/comunica/ajustes-infantil.txt"; echo infantil > "$C/comunica/versao.txt"
python3 "$AQUI/ferramentas/instalar.py" "$C" --obra "$OBRA" --teste --sem-abrir-sozinho | grep -q gravando && { echo "regravou sem precisar"; exit 1; }
grep -q 'autorun file="" driver=""' "$C/cubegm/setting.xml"; grep -q claro=1 "$C/comunica/ajustes.txt"; grep -q xp=300 "$C/comunica/ajustes-infantil.txt"; grep -q infantil "$C/comunica/versao.txt"
echo "# mudei aqui" >> "$C/comunica/palavras.txt"; echo "1 | 0 | Oi" > "$C/comunica/uso.txt"
python3 "$AQUI/ferramentas/instalar.py" "$C" --obra "$OBRA" --teste > /dev/null; grep -q "mudei aqui" "$C/comunica/palavras-anterior.txt"; ! grep -q "mudei aqui" "$C/comunica/palavras.txt"; grep -q Oi "$C/comunica/uso.txt" && echo "palavras mudadas no cartão ficam guardadas"
python3 "$AQUI/ferramentas/instalar.py" "$C" --desfazer --teste
rm -rf "$C/comunica"; diff -r "$C" "$C.antes" && echo "desfazer devolve o cartão idêntico"
mkdir -p "$C/FC"; for i in $(seq 120); do echo x > "$C/FC/$i.nes"; done
python3 "$AQUI/ferramentas/instalar.py" "$C" --obra "$OBRA" --teste && { echo "aceitou o cartão original!"; exit 1; } || echo "recusa cartão cheio de jogos"

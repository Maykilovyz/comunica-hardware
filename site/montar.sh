#!/bin/sh
# Monta o site do GitHub Pages. uso: sh site/montar.sh PASTA_DE_SAIDA
# Cada pasta do projeto que abre no navegador fica no mesmo caminho dentro do site.
set -e
cd "$(dirname "$0")/.."
S=${1:?diga a pasta de saída}; G=https://github.com/Maykilovyz/comunica-hardware
[ ! -e "$S" ] || { echo "a pasta $S já existe; escolha outra"; exit 1; }
mkdir -p "$S"; S=$(cd "$S" && pwd)

# Protótipo da interface: é a página inicial
cp -r interface/index.html interface/pictogramas.js interface/img interface/docs "$S/"
# Visualizador 3D
mkdir -p "$S/controle-3d"; cp controle-3d/index.html controle-3d/controle.glb controle-3d/controle-aberto.webp "$S/controle-3d/"
# Apps que também funcionam sem o servidor local. Só vai o que o navegador usa.
for p in app-com-controle historico/light-raspberry historico/primeira-versao; do
  mkdir -p "$S/$p"; (cd "$p" && cp -r -- *.html $(ls -d *.js *.css img assets mediapipe 2>/dev/null) "$S/$p/")
  rm -f "$S/$p/server.js"
done
cp site/404.html "$S/404.html"

# Pastas que não são páginas: levam para o lugar certo
leva() { mkdir -p "$S/$1"; sed "s#DESTINO#$2#g" site/redireciona.html > "$S/$1/index.html"; }
leva interface ../
leva app-light "$G/blob/main/app-light/docs/MANUAL.md"
leva controle "$G/tree/main/controle"
leva historico "$G/tree/main/historico"
leva docs "$G/blob/main/docs/ANDAMENTO.md"

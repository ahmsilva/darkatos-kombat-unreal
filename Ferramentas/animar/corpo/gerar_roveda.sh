#!/bin/bash
# Refaz Fonte/Modelos/SK_Roveda.glb, a capa, o capacete e o ferro dele. Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb DK_CAPACETE=C:/pasta/magneto_helmet bash Ferramentas/animar/corpo/gerar_roveda.sh C:/pasta/de/trabalho
# DK_GLB: o modelo original. DK_CAPACETE: a pasta aberta do "Magneto Helmet" (Fonte/Arena/CREDITOS.md diz de onde vem); sem ela, o capacete fica como está. Os dois ficam fora do repositório.
# As animações das cenas gravadas vêm do modelo antigo do Boris (sem dedos), do commit 96469a2. Depois, importe: importar.py roveda roveda_formas
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Roveda DK_QUEIXO=1.53
passo() { echo "== $1"; "$B" -b --factory-startup -P $A/$1.py -- "${@:2}" | grep -E 'LOG|rror' || true; }
conta() { echo "== $1"; uv run --no-project --with numpy --with scipy --with pillow --with matplotlib --with pymeshlab python $A/$1.py "${@:2}"; }
troca() { [ ! -f "$2" ] || chmod u+w "$2"; cp "$1" "$2"; }
: "${DK_GLB:?diga onde está o modelo original, em DK_GLB}"
[ -f "$T/SK_velho.glb" ] || git show 96469a2:Fonte/Modelos/SK_Boris.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
# separa o corpo da capa e refaz o que ela cobria
conta roveda/1_separa "$DK_GLB" "$T"; mkdir -p "$T/capa/tex"; cp "$T"/tex/* "$T/capa/tex/"
for p in roveda/3_reduz 4_uv 5_assa roveda/6_esqueleto roveda/7_pesos; do passo $p "$T"; done
conta roveda/8_texturas "$T"
passo 9_junta "$T" "$T/SK_velho.glb" "$T/SK_Roveda.glb"
# olhos, pálpebras, boca, pelos, pele e as 38 expressões; o cabelo em mechas; por onde a luz passa
conta roveda/13_rosto "$T/SK_Roveda.glb" "$T/SK_Roveda_rosto.glb" Fonte/Arena "$T/rosto"; conta roveda/15_cabelo "$T/SK_Roveda_rosto.glb" "$T/SK_Roveda_cabelo.glb"
passo raff/16_luz "$T/SK_Roveda_cabelo.glb" "$T/SK_Roveda_pronto.glb"; troca "$T/SK_Roveda_pronto.glb" Fonte/Modelos/SK_Roveda.glb
uv run --no-project python $A/roveda/18_repouso.py Fonte/Modelos/SK_Roveda.glb; uv run --no-project --with numpy python Ferramentas/animar/bracos.py Roveda Repouso repouso_roveda # o descanso dos menus
# a capa
conta roveda/2_grade "$T/capa"; passo mario/3_capa "$T/capa"; DK_PECA=capa passo 4_uv "$T/capa"; passo 5_assa "$T/capa"
passo roveda/9_capa "$T/capa" "$PWD/Content/Dados/capa_roveda.malha" "$PWD/Fonte/Arena"; node Ferramentas/animar/capa.mjs Roveda "$T/capa/gola.json"
# o capacete, em vinte placas, e as peças de ferro
if [ -n "$DK_CAPACETE" ]; then passo roveda/17_capacete "$DK_CAPACETE" "$PWD/Fonte/Modelos/SK_Roveda.glb" "$PWD/Fonte/Arena"; conta roveda/17_cores "$DK_CAPACETE" Fonte/Arena; fi
"$B" -b --factory-startup -P Ferramentas/cenas/ferro.py -- "$PWD/Fonte/Arena" | grep -E 'rror' || true; uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/cenas/ferro_foto.py Fonte/Arena
# as feridas e a musculatura
uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/arena/desgaste.py Roveda
echo "Falta a musculatura: veja o uso no começo de Ferramentas/animar/musculos/gerar.py (gerar.py Roveda, e depois capas.py Roveda)"

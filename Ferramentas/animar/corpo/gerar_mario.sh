#!/bin/bash
# Refaz Fonte/Modelos/SK_Mario.glb. Uso, no Git Bash, na raiz do projeto:
#   bash Ferramentas/animar/corpo/gerar_mario.sh C:/pasta/de/trabalho                                   # só a cabeça: rosto, pele, expressões, barba e cabelo (2 minutos)
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar_mario.sh C:/pasta/de/trabalho      # tudo, com a capa e a espada, a partir do modelo original (fora do repositório)
# Sem o original, o corpo, os ossos e as animações são os do commit 967cfc6, de antes do rosto novo.
# As animações das cenas gravadas vêm do modelo antigo do Boris (sem dedos), do commit 96469a2. A capa modelada sai do corpo e vira pano: Content/Dados/capa_mario.malha e capa_mario.json. Depois disso, importe: importar.py mario
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Mario DK_QUEIXO=1.53
passo() { echo "== $1"; "$B" -b --factory-startup -P $A/$1.py -- "${@:2}" | grep -E 'LOG|rror' || true; }
conta() { echo "== $1"; uv run --no-project --with numpy --with scipy --with pillow --with matplotlib --with pymeshlab python $A/$1.py "${@:2}"; }
troca() { [ ! -f "$2" ] || chmod u+w "$2"; cp "$1" "$2"; }
cabeca() { # olhos, pálpebras, boca, pelos, pele e as 38 expressões; o cabelo em mechas; por onde a luz passa e o arquivo enxuto
  conta mario/13_rosto "$T/SK_Mario.glb" "$T/SK_Mario_rosto.glb" Fonte/Arena "$T/rosto"; conta mario/15_cabelo "$T/SK_Mario_rosto.glb" "$T/SK_Mario_cabelo.glb"
  passo raff/16_luz "$T/SK_Mario_cabelo.glb" "$T/SK_Mario_pronto.glb"; troca "$T/SK_Mario_pronto.glb" Fonte/Modelos/SK_Mario.glb
}
if [ -z "$DK_GLB" ]; then git show 967cfc6:Fonte/Modelos/SK_Mario.glb | git lfs smudge > "$T/SK_Mario.glb"; cabeca; exit; fi
[ -f "$T/SK_velho.glb" ] || git show 96469a2:Fonte/Modelos/SK_Boris.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
# separa o corpo da capa, sem os óculos, e refaz o que ela cobria
conta mario/1_separa "$DK_GLB" "$T"; mkdir -p "$T/capa/tex"; cp "$T"/tex/* "$T/capa/tex/"
for p in mario/3_reduz 4_uv 5_assa mario/6_esqueleto mario/7_pesos; do passo $p "$T"; done
conta mario/8_texturas "$T"
passo 9_junta "$T" "$T/SK_velho.glb" "$T/SK_Mario.glb"; cabeca
uv run --no-project --with numpy python Ferramentas/animar/bracos.py Mario Repouso repouso_mario # o Boris descansa com a mão na bainha; o Mario, com a espada na mão
# a capa
passo mario/3_capa "$T/capa"; DK_PECA=capa passo 4_uv "$T/capa"; passo 5_assa "$T/capa"; passo mario/9_folha "$T/capa"
conta mario/9_capa "$T/capa" "$PWD/Content/Dados" "$PWD/Fonte/Arena"
# a espada e a bainha
conta mario/espada_textura "$T"; for x in "" _N _ARM _E; do troca "$T/T_Espada_Mario$x.png" "Fonte/Arena/T_Espada_Mario$x.png"; done
passo mario/espada "$T" "$T"; for x in Espada Bainha; do troca "$T/SM_$x.glb" "Fonte/Modelos/SM_${x}_Mario.glb"; done

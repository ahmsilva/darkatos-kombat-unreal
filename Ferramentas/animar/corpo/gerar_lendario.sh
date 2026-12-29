#!/bin/bash
# Refaz Fonte/Modelos/SK_Lendario.glb, o corpo do Raff transformado, a partir do modelo original (fora do repositório). Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar_lendario.sh C:/pasta/de/trabalho
# 1_separa tira os óculos do modelo e fecha a pele embaixo deles. As animações vêm do modelo antigo do Marcão, como as do Raff. Depois disso, importe: importar.py lendario
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Lendario DK_QUEIXO=1.48
[ -f "$T/SK_velho.glb" ] || git show a0902ac:Fonte/Modelos/SK_Marcao.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
passo() { echo "== $1"; "$B" -b --factory-startup -P $A/$1.py -- "${@:2}" | grep -E 'LOG|rror' || true; }
uv run --no-project --with numpy --with scipy --with pillow --with matplotlib python -I -W ignore $A/lendario/1_separa.py "$DK_GLB" "$T"
for p in lendario/3_reduz 4_uv 5_assa lendario/6_esqueleto lendario/7_pesos lendario/8_texturas; do passo $p "$T"; done
passo 9_junta "$T" "$T/SK_velho.glb" "$T/SK_Lendario.glb"
passo lendario/14_pele "$T/SK_Lendario.glb" "$PWD/Fonte/Arena"
"$(dirname "$B")"/5.3/python/bin/python.exe $A/lendario/13_rosto.py "$T/SK_Lendario.glb" "$T/SK_Lendario_rosto.glb" # olhos brancos, boca, barba e expressões
[ ! -f Fonte/Modelos/SK_Lendario.glb ] || chmod u+w Fonte/Modelos/SK_Lendario.glb; cp "$T/SK_Lendario_rosto.glb" Fonte/Modelos/SK_Lendario.glb
uv run --no-project --with numpy python Ferramentas/animar/bracos.py Lendario Repouso repouso_raff # de braços soltos, como o Raff

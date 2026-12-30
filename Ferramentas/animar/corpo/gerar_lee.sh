#!/bin/bash
# Refaz Fonte/Modelos/SK_Lee.glb, SK_Lee6.glb e SK_Lee8.glb (o Marcão do Mal e os portões 6 e 8) com o rosto que se mexe, as mãos com dedos e os ossos novos. Uso, no Git Bash, na raiz do projeto:
#   bash Ferramentas/animar/corpo/gerar_lee.sh C:/pasta/de/trabalho
# Parte sempre dos modelos de antes do rosto novo, que estão no git (commit 08b05c7). Depois disso, importe: importar.py lee
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo/lee; mkdir -p "$T"
py() { uv run --no-project --with numpy --with scipy --with pillow python -W ignore "$@"; }
bl() { "$B" -b --factory-startup -P "$@" 2>&1 | grep -E 'LOG|rror' || true; }
for q in Lee Lee6 Lee8; do [ -f "$T/velho_$q.glb" ] || git show 08b05c7:Fonte/Modelos/SK_$q.glb | git lfs smudge > "$T/velho_$q.glb"; done
[ -f "$T/maos.npz" ] || bl $A/maos.py -- Marcao_Character/Blender/Marcao_Master.blend "$T/maos.npz"
py $A/1_separa.py "$T/velho_Lee.glb" "$T"
bl $A/2_reduz.py -- "$T"
py $A/13_rosto.py "$T" "$T/velho_Lee.glb"
P=(); for q in Lee Lee6 Lee8; do py $A/15_junta.py "$T" "$T/velho_Lee.glb" "$T/velho_$q.glb" "$T/SK_$q.glb" & P+=($!); done; for p in "${P[@]}"; do wait $p; done
for q in Lee Lee6 Lee8; do [ ! -f Fonte/Modelos/SK_$q.glb ] || chmod u+w Fonte/Modelos/SK_$q.glb; cp "$T/SK_$q.glb" Fonte/Modelos/SK_$q.glb; done

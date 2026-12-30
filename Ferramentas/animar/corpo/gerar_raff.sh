#!/bin/bash
# Refaz Fonte/Modelos/SK_Raff.glb a partir do modelo original (fora do repositório). Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar_raff.sh C:/pasta/de/trabalho
# As animações das cenas e do menu vêm do modelo antigo do Marcão (sem dedos), do commit a0902ac. Depois disso, importe: importar.py raff
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Raff DK_QUEIXO=1.50
[ -f "$T/SK_velho.glb" ] || git show a0902ac:Fonte/Modelos/SK_Marcao.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
for p in 1_malha raff/3_reduz 4_uv 5_assa raff/6_esqueleto raff/7_pesos raff/8_texturas; do echo "== $p"; "$B" -b --factory-startup -P $A/$p.py -- "$T" | grep -E 'LOG|rror' || true; done
"$B" -b --factory-startup -P $A/9_junta.py -- "$T" "$T/SK_velho.glb" "$T/SK_Raff.glb" | grep -E 'LOG|rror'
uv run --no-project --with numpy --with pillow python $A/raff/13_rosto.py "$T/SK_Raff.glb" "$T/SK_Raff_rosto.glb" Fonte/Arena "$T/rosto" # olhos castanhos, boca, barba e expressões, de óculos
uv run --no-project --with numpy --with pillow python $A/raff/15_cabelo.py "$T/SK_Raff_rosto.glb" "$T/SK_Raff_cabelo.glb" # os cachos em fios
[ ! -f Fonte/Modelos/SK_Raff.glb ] || chmod u+w Fonte/Modelos/SK_Raff.glb; cp "$T/SK_Raff_cabelo.glb" Fonte/Modelos/SK_Raff.glb
uv run --no-project --with numpy python Ferramentas/animar/bracos.py Raff Repouso repouso_raff # o Marcão descansa de braços cruzados; o Raff, de braços soltos

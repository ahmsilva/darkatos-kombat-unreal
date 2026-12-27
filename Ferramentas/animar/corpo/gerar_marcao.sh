#!/bin/bash
# Refaz Fonte/Modelos/SK_Marcao.glb a partir do modelo original (47 MB, fora do repositório). Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar_marcao.sh C:/pasta/de/trabalho
# As animações vêm do modelo antigo (sem dedos), do commit a0902ac. Depois disso, importe: importar.py marcao
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Marcao DK_QUEIXO=1.51
[ -f "$T/SK_velho.glb" ] || git show a0902ac:Fonte/Modelos/SK_Marcao.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
for p in 1_malha marcao/2_maos marcao/3_reduz 4_uv 5_assa marcao/6_esqueleto marcao/7_pesos marcao/8_texturas; do echo "== $p"; "$B" -b --factory-startup -P $A/$p.py -- "$T" | grep -E 'LOG|rror' || true; done
"$B" -b --factory-startup -P $A/9_junta.py -- "$T" "$T/SK_velho.glb" "$T/SK_Marcao.glb" | grep -E 'LOG|rror'
chmod u+w Fonte/Modelos/SK_Marcao.glb; cp "$T/SK_Marcao.glb" Fonte/Modelos/SK_Marcao.glb
uv run --no-project --with numpy python Ferramentas/animar/bracos.py Marcao Cena_flash_Final repouso_marcao 5.6 # desce de braços cruzados no fim

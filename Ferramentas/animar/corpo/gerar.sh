#!/bin/bash
# Refaz Fonte/Modelos/SK_Boris.glb a partir do modelo original (181 MB, fora do repositório). Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar.sh C:/pasta/de/trabalho
# O modelo que já está em Fonte/Modelos dá as animações; ele precisa ser o antigo (sem dedos), do commit 96469a2.
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"
[ -f "$T/SK_velho.glb" ] || git show 96469a2:Fonte/Modelos/SK_Boris.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
for p in 1_malha 2_maos 3_reduz 4_uv 5_assa 6_esqueleto 7_pesos 8_texturas; do echo "== $p"; "$B" -b --factory-startup -P $A/$p.py -- "$T" | grep -E 'LOG|rror' || true; done
"$B" -b --factory-startup -P $A/9_junta.py -- "$T" "$T/SK_velho.glb" "$T/SK_Boris.glb" | grep -E 'LOG|rror'
# o rosto: a pele de perto 4K, os olhos, a boca, pelos faciais, expressões e cabelo cacheado em fitas
"$B" -b --factory-startup -P $A/boris/14_pele.py -- "$T/SK_Boris.glb" "$PWD/Fonte/Arena" | grep -E 'LOG|rror'
"$(dirname "$B")"/5.3/python/bin/python.exe $A/boris/13_rosto.py "$T/SK_Boris.glb" "$T/SK_Boris_rosto.glb"
chmod u+w Fonte/Modelos/SK_Boris.glb 2>/dev/null || true; cp "$T/SK_Boris_rosto.glb" Fonte/Modelos/SK_Boris.glb

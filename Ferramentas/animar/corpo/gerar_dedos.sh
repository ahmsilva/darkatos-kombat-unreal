#!/bin/bash
# Refaz Fonte/Modelos/SK_Dedos.glb a partir do modelo original (fora do repositório; o pedaço de capa que vem nele é tirado, porque a capa é do jogo). Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar_dedos.sh C:/pasta/de/trabalho
# As animações vêm do modelo antigo (sem dedos), do commit 9812ec2. No fim refaz as medidas da capa e o mapa do calor nos olhos; depois disso, importe: importar.py dedos
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Dedos DK_QUEIXO=1.52
[ -f "$T/SK_velho.glb" ] || git show 9812ec2:Fonte/Modelos/SK_Dedos.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
for p in 1_malha dedos/2_capa dedos/3_reduz 4_uv 5_assa dedos/6_esqueleto dedos/7_pesos dedos/8_texturas; do echo "== $p"; "$B" -b --factory-startup -P $A/$p.py -- "$T" | grep -E 'LOG|rror' || true; done
"$B" -b --factory-startup -P $A/9_junta.py -- "$T" "$T/SK_velho.glb" "$T/SK_Dedos.glb" | grep -E 'LOG|rror'
"$(dirname "$B")"/5.3/python/bin/python.exe $A/dedos/12_ombros.py "$T/SK_Dedos.glb" # o escudo anda com o peito, não com os ombros
# o rosto: a pele de perto, os olhos, a boca e as expressões
"$B" -b --factory-startup -P $A/dedos/14_pele.py -- "$T/SK_Dedos.glb" "$PWD/Fonte/Arena" | grep -E 'LOG|rror'
"$(dirname "$B")"/5.3/python/bin/python.exe $A/dedos/13_rosto.py "$T/SK_Dedos.glb" "$T/SK_Dedos_rosto.glb"
chmod u+w Fonte/Modelos/SK_Dedos.glb; cp "$T/SK_Dedos_rosto.glb" Fonte/Modelos/SK_Dedos.glb
"$B" -b --factory-startup -P $A/dedos/10_olhos.py -- "$PWD/Fonte/Arena/T_Olhos.png" | grep -E 'LOG|rror'
node Ferramentas/animar/capa.mjs

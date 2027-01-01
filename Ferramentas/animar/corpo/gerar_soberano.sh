#!/bin/bash
# Refaz Fonte/Modelos/SK_Soberano.glb, a transformação do Dedos, e a capa dela, a partir do modelo original (fora do repositório). Uso, no Git Bash, na raiz do projeto:
#   DK_GLB=C:/pasta/original.glb bash Ferramentas/animar/corpo/gerar_soberano.sh C:/pasta/de/trabalho
# As animações são as mesmas do Dedos, do commit 9812ec2. A capa modelada sai do corpo e vira pano: Content/Dados/capa_soberano.malha e capa_soberano.json. Depois disso, importe: importar.py soberano
set -e
T=$1; B="${BLENDER:-/c/Program Files/Blender Foundation/Blender 5.3/blender.exe}"; A=Ferramentas/animar/corpo; mkdir -p "$T"; export DK_QUEM=Soberano DK_QUEIXO=1.50
passo() { echo "== $1"; "$B" -b --factory-startup -P $A/$1.py -- "${@:2}" | grep -E 'LOG|rror' || true; }
[ -f "$T/SK_velho.glb" ] || git show 9812ec2:Fonte/Modelos/SK_Dedos.glb | git lfs smudge > "$T/SK_velho.glb"
cp Content/Dados/maos.json "$T/maos.json"
for p in 1_malha dedos/2_capa dedos/3_reduz 4_uv 5_assa dedos/6_esqueleto dedos/7_pesos dedos/8_texturas; do passo $p "$T"; done
passo 9_junta "$T" "$T/SK_velho.glb" "$T/SK_corpo.glb"
# a cabeça é a do Dedos, com os lados do cabelo e o bigode grisalhos
passo dedos/11_cabeca "$T/SK_corpo.glb" "${DK_DEDOS:?diga em DK_DEDOS onde está o SK_Dedos.glb de antes de 13_rosto.py: gerar_dedos.sh o deixa na pasta de trabalho}" "$T/SK_Soberano.glb" "$PWD/Fonte/Arena/T_Rosto_Soberano.png"
"$(dirname "$B")"/5.3/python/bin/python.exe $A/dedos/12_ombros.py "$T/SK_Soberano.glb" # o escudo anda com o peito, não com os ombros
"$(dirname "$B")"/5.3/python/bin/python.exe $A/dedos/13_rosto.py "$T/SK_Soberano.glb" "$DK_DEDOS" "$T/SK_Soberano_rosto.glb" # olhos, boca e expressões
uv run --no-project --python 3.12 --with numpy --with scipy --with pillow --with shapely --with triangle python $A/dedos/15_emblema.py "$T/SK_Soberano_rosto.glb" Fonte/Modelos/SK_Dedos.glb "$T/SK_Soberano_A.glb" # o S do modelo vira o A do Dedos
[ ! -f Fonte/Modelos/SK_Soberano.glb ] || chmod u+w Fonte/Modelos/SK_Soberano.glb; cp "$T/SK_Soberano_A.glb" Fonte/Modelos/SK_Soberano.glb
uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/arena/desgaste.py Soberano # a placa mudou de lugar na folha
# a capa, que 2_capa deixou em <pasta>/capa
passo dedos/3_capa "$T/capa"; DK_PECA=capa passo 4_uv "$T/capa"; passo 5_assa "$T/capa"
passo dedos/9_capa "$T/capa" "$PWD/Content/Dados/capa_soberano.malha" "$PWD/Fonte/Arena"
node Ferramentas/animar/capa.mjs Soberano "$T/capa/gola.json"

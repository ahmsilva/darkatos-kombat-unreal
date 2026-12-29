#!/bin/bash
# As texturas da Praça Sete, cada material numa imagem só: vermelho = claro e escuro (média 0,5: a cor vem do modelo), verde e azul = relevo, alfa = aspereza.
# Uso: praca_texturas.sh <pasta com os originais da Poly Haven, um por pasta: Diffuse.jpg, nor_gl.jpg e arm.jpg> <pasta com cor.png e alfa.png da folhagem>
set -e
DE="$1"; COPA="$2"; PARA="$(dirname "$0")/../../Fonte/Arena"
junta() { # original, nome, tamanho
  local M; M=$(ffmpeg -v info -i "$DE/$1/Diffuse.jpg" -vf "format=gray,signalstats,metadata=print" -f null - 2>&1 | sed -n 's/.*YAVG=//p' | head -1)
  ffmpeg -v error -y -i "$DE/$1/Diffuse.jpg" -i "$DE/$1/nor_gl.jpg" -i "$DE/$1/arm.jpg" -filter_complex "[0]scale=$3:$3:flags=area,format=gray,lut=y='clip(val*127.5/$M,0,255)'[l];[1]scale=$3:$3:flags=area,format=gbrp,extractplanes=r+g[x][y];[2]scale=$3:$3:flags=area,format=gbrp,extractplanes=g[a];[x][y][l][a]mergeplanes=0x00102030:gbrap[o]" -map '[o]' "$PARA/T_Praca_$2_ARM.png"
}
junta asphalt_04 Asfalto 1024; junta concrete_wall_008 Concreto 1024; junta concrete_tile_facade Placas 1024; junta grey_plaster_02 Reboco 1024; junta granite_tile_02 Piso 1024
ffmpeg -v error -y -i "$COPA/cor.png" -i "$COPA/alfa.png" -filter_complex "[0]scale=1024:1024:flags=area,format=gbrp[c];[1]scale=1024:1024:flags=area,format=gray[a];[c][a]alphamerge,format=rgba[o]" -map '[o]' "$PARA/T_Praca_Folha.png"
for P in Diffuse: nor_gl:_N arm:_ARM; do ffmpeg -v error -y -i "$DE/granite_wall/${P%%:*}.jpg" -vf scale=1024:1024:flags=area -q:v 3 "$PARA/T_Granito${P##*:}.jpg"; done

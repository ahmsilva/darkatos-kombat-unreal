"""Faz as texturas da cena final do Raff: Saturno, os anéis e a galáxia. Os endereços estão em Fonte/Arena/CREDITOS.md.
Uso: uv run --no-project --with numpy --with pillow python galaxia.py <pasta baixada> <Fonte/Arena>
T_Saturno: cor do planeta, em mapa que dá a volta | T_Saturno_Anel: do anel de dentro (esquerda) ao de fora, com a transparência | T_Galaxia: a Via Láctea vista de cima, com as bordas em preto"""
import sys
import numpy as np
from PIL import Image

DE, PARA = sys.argv[1] + '/', sys.argv[2] + '/'


def grava(nome, a):
    a = (np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)
    if a.shape[2] == 4:
        a[..., 3] = np.maximum(a[..., 3], 1)  # onde a transparência é zero o Unreal troca a cor
    Image.fromarray(a).save(PARA + nome + '.png')
    print(nome, a.shape, a.reshape(-1, a.shape[2]).mean(0).round(1))


grava('T_Saturno', np.asarray(Image.open(DE + 'saturno.jpg').convert('RGB').resize((4096, 2048), Image.LANCZOS), np.float32) / 255)
anel = np.asarray(Image.open(DE + 'anel.png').convert('RGBA'), np.float32)[200:300].mean(0)  # o original é o mesmo risco de cima a baixo
grava('T_Saturno_Anel', np.repeat(anel.reshape(4096, 2, 4).mean(1)[None], 64, 0) / 255)
g = np.asarray(Image.open(DE + 'galaxia.jpg').convert('RGB').resize((4096, 4096), Image.LANCZOS), np.float32) / 255
y, x = np.mgrid[-1:1:4096j, -1:1:4096j]
beira = np.clip((1 - np.maximum(abs(x), abs(y))) / 0.06, 0, 1)  # o quadro não pode aparecer
grava('T_Galaxia', np.clip((g - 0.012) / 0.988, 0, 1) * (beira * beira * (3 - 2 * beira))[..., None])

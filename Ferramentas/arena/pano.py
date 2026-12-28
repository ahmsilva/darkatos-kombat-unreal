# Faz o tecido das capas do Dedos e do Soberano a partir de dois panos fotografados da Poly Haven (CC0): T_Pano_N, T_Pano_ARM e T_Pano_Gasto_N.
# Baixe, em PNG ou JPG de 2k, os mapas diff, nor_gl e arm de rough_linen e denmin_fabric_02 para uma pasta, com os nomes ITEM_cor.jpg, ITEM_nor.png e ITEM_arm.jpg, e rode:
# uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/arena/pano.py PASTA_BAIXADA Fonte/Arena      Depois: importar.py capa
# T_Pano_N: relevo dos fios | T_Pano_ARM: vermelho = oclusão, verde = aspereza, azul = claro e escuro de cada fio | T_Pano_Gasto_N: vermelho e verde = relevo dos amassados, azul = onde o pano desbotou
import sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
DE, SAI = sys.argv[1:3]; N = 1024


def le(nome):
    a = np.asarray(Image.open(f'{DE}/{nome}')); a = a[..., :3].astype(np.float32) / (65535 if a.dtype == np.uint16 else 255)
    return np.dstack([np.asarray(Image.fromarray(a[..., i]).resize((N, N), Image.BOX)) for i in range(3)])


def borra(a, s): return gaussian_filter(a, (s, s, 0) if a.ndim == 3 else s, mode='wrap')
def contraste(a, forca): return np.clip(0.5 + (a - a.mean()) / a.std() * forca, 0, 1)
def grava(nome, *canais): Image.fromarray((np.clip(np.dstack(canais), 0, 1) * 255 + 0.5).astype(np.uint8)).save(f'{SAI}/{nome}.png'); print(nome, [round(float(c.std()), 3) for c in canais])


def rumo(a, fator):
    """aumenta a inclinação do relevo, já sem a que o pano inteiro tinha na foto"""
    n = a * 2 - 1; t = n[..., :2] / np.maximum(n[..., 2:], 0.2); t = (t - t.mean((0, 1))) * fator
    z = 1 / np.sqrt(1 + (t ** 2).sum(-1)); return t[..., 0] * z * 0.5 + 0.5, t[..., 1] * z * 0.5 + 0.5, z * 0.5 + 0.5


cor, nor, arm = (le('rough_linen_' + x) for x in ('cor.jpg', 'nor.png', 'arm.jpg')); luz = cor.mean(-1)
grava('T_Pano_N', *rumo(nor, 1.8))
grava('T_Pano_ARM', arm[..., 0], arm[..., 1], contraste(luz - borra(luz, 60), 0.17))
cor, nor = le('denmin_fabric_02_cor.jpg'), le('denmin_fabric_02_nor.png'); luz = cor.mean(-1)
x, y, _ = rumo(borra(nor, 2.5) - borra(nor, 90) + np.array([0.5, 0.5, 1.0], np.float32), 3.2)  # só os amassados: os fios já vêm do outro pano
grava('T_Pano_Gasto_N', x, y, contraste(borra(luz, 1.2), 0.2))

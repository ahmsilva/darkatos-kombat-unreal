# Faz o relevo miúdo que a câmera de perto mostra no corpo dos lutadores: T_Detalhe_Pele_N (poros e vincos, 3 cm de pele) e T_Detalhe_Pano_N (fios trançados, 2,4 cm de pano).
# Tudo é calculado, nada vem de foto. Vermelho e verde = relevo, com o verde para baixo, como o Unreal usa; azul = altura (1 = topo, 0 = fundo do poro ou vão entre os fios).
# uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/arena/detalhe.py Fonte/Arena      Depois: importar.py acabamento
import sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree
SAI = sys.argv[1]; N = 1024; sorte = np.random.default_rng(7)


def ruido(s): a = gaussian_filter(sorte.standard_normal((N, N)), s, mode='wrap'); return a / a.std()


def grava(nome, h, forca):
    """h: altura; forca: inclinação média do relevo"""
    dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / 2
    k = forca / np.sqrt((dx ** 2 + dy ** 2).mean()); x, y = -dx * k, -dy * k; z = 1 / np.sqrt(1 + x * x + y * y)
    de, ate = np.percentile(h, [1, 99]); alto = np.clip((h - de) / (ate - de), 0, 1)
    Image.fromarray((np.clip(np.dstack([x * z * 0.5 + 0.5, y * z * 0.5 + 0.5, alto]), 0, 1) * 255 + 0.5).astype(np.uint8)).save(f'{SAI}/{nome}.png'); print(nome, 'altura média', round(float(alto.mean()), 3))


# pele: pontos espalhados numa grade torta; cada um é um poro, e a divisa entre vizinhos é um vinco
L = 42; g = np.stack(np.meshgrid(np.arange(L), np.arange(L)), -1).reshape(-1, 2) + 0.5 + sorte.uniform(-0.42, 0.42, (L * L, 2)); fundo = sorte.uniform(0.35, 1.0, L * L)
todos = np.concatenate([g + (i * L, j * L) for i in (-1, 0, 1) for j in (-1, 0, 1)]); eixo = (np.arange(N) + 0.5) * L / N
onde = np.stack(np.meshgrid(eixo, eixo), -1).reshape(-1, 2) + np.stack([ruido(14).ravel(), ruido(14).ravel()], -1) * 0.10
d, i = cKDTree(todos).query(onde, k=2, workers=-1); vinco = np.exp(-((d[:, 1] - d[:, 0]) / 0.20) ** 2).reshape(N, N); poro = (np.exp(-(d[:, 0] / 0.17) ** 2) * fundo[i[:, 0] % (L * L)]).reshape(N, N)
grava('T_Detalhe_Pele_N', gaussian_filter(-0.34 * vinco * np.clip(0.6 + 0.5 * ruido(34), 0, 1) - 1.0 * poro + 0.09 * ruido(4) + 0.10 * ruido(26), 2.0, mode='wrap'), 0.28)

# pano: 32 fios em cada rumo, um por cima e outro por baixo, com a grossura e o caminho de cada fio um pouco diferentes
F = 32; u, v = np.meshgrid((np.arange(N) + 0.5) * F / N, (np.arange(N) + 0.5) * F / N); u = u + 0.07 * ruido(22); v = v + 0.07 * ruido(22)
def fio(a, b): # a: de um lado ao outro do fio; b: ao longo dele
    redondo = np.sqrt(np.clip(1 - (2 * (a % 1) - 1) ** 2, 0, 1)); sobe = np.cos(np.pi * (np.floor(a) + b)); torce = np.sin(2 * np.pi * (3 * b + 1.5 * a))
    return redondo * (0.62 + 0.38 * sobe) + 0.045 * torce * redondo
grava('T_Detalhe_Pano_N', gaussian_filter(np.maximum(fio(u, v - 0.5), fio(v, u + 0.5)) + 0.035 * ruido(1.6) + 0.05 * ruido(24), 0.9, mode='wrap'), 0.42)

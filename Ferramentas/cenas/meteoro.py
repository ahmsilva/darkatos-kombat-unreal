"""O meteoro do Tengai Shinsei (o especial do Boris transformado): a forma dele e o relevo de perto, feitos aqui uma vez só.
A mesma altura, calculada em 3D na superfície de uma bola (sem emenda nem polo esticado), vira duas coisas:
  Content/Dados/meteoro.alto   1024 x 512 números: a malha que DKCena.cpp levanta (FazerMeteoros)
  Fonte/Arena/T_Meteoro_N.png  4096 x 2048: R e G = para onde a pedra inclina; B = fendas, onde a brasa aparece; A = quanto cada ponto fica escondido (fundo de cratera e fenda)
Um ponto do mapa cobre 46 cm da pedra de 300 m de raio. O que é menor que isso vem das fotos de rocha, em Ferramentas/materiais/meteoro.hlsl.
Os eixos são os do Unreal: x para a frente, y para o lado, z para cima. O mapa dá a volta em torno de y, então o lado de baixo, onde o rival põe as mãos, não cai num polo.
Uso: uv run --with numpy --with scipy --with pillow python Ferramentas/cenas/meteoro.py [pasta para uma imagem de conferência]"""
import os
import sys
from multiprocessing import Pool
import numpy as np
from scipy.ndimage import gaussian_filter, zoom
from scipy.spatial import cKDTree
from PIL import Image

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
L, A = 4096, 2048
sorte = np.random.default_rng(41)


def na_bola(n):
    v = sorte.normal(size=(n, 3))
    return v / np.linalg.norm(v, axis=1, keepdims=True)


PERM = np.tile(sorte.permutation(256), 3)
GRAD = na_bola(256).astype(np.float32)


def perlin(p):
    """ruído de gradiente em 3D, de -1 a 1 mais ou menos"""
    i = np.floor(p).astype(np.int32)
    f = (p - i).astype(np.float32)
    i &= 255
    u = f * f * f * (f * (f * 6 - 15) + 10)
    total = 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                g = GRAD[PERM[PERM[PERM[i[..., 0] + dx] + i[..., 1] + dy] + i[..., 2] + dz]]
                d = g[..., 0] * (f[..., 0] - dx) + g[..., 1] * (f[..., 1] - dy) + g[..., 2] * (f[..., 2] - dz)
                total = total + d * (u[..., 0] if dx else 1 - u[..., 0]) * (u[..., 1] if dy else 1 - u[..., 1]) * (u[..., 2] if dz else 1 - u[..., 2])
    return total * 1.5


def soma(p, oitavas, crista=False, perde=0.5):
    s, a = 0, 1
    for k in range(oitavas):
        n = perlin(p * 2.07 ** k + 7.3 * k + 3.1)
        s = s + a * ((0.5 - np.abs(n)) if crista else n)
        a *= perde
    return s


def sv(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


# as crateras: muitas pequenas e poucas grandes, como em todo corpo velho do espaço. Meio, raio (em raios da pedra) e quão gastas
N = 1500
COVA_D = na_bola(N)
COVA_R = np.clip(0.0075 * sorte.random(N) ** (-1 / 1.75), 0.0075, 0.34)
COVA_V = sorte.uniform(0.35, 1.0, N)  # 1 = nova, com a beira viva
ORDEM = np.argsort(-COVA_R)
COVA_D, COVA_R, COVA_V = COVA_D[ORDEM], COVA_R[ORDEM], COVA_V[ORDEM]
PLACAS, MIUDAS = cKDTree(na_bola(210)), cKDTree(na_bola(2600))


def beira(arvore, d):
    """distância até a divisa das duas células mais perto"""
    _, k = arvore.query(d, k=2, workers=2)
    a, b = arvore.data[k[:, 0]], arvore.data[k[:, 1]]
    e = b - a
    return np.abs(np.einsum('ij,ij->i', (a + b) / 2 - d, e)) / np.linalg.norm(e, axis=1)


def faixa(j0, j1):
    lat = (0.5 - (np.arange(j0, j1) + 0.5) / A) * np.pi
    lon = ((np.arange(L) + 0.5) / L - 0.5) * 2 * np.pi
    lat, lon = np.meshgrid(lat, lon, indexing='ij')
    d = np.stack([np.cos(lat) * np.cos(lon), np.sin(lat), np.cos(lat) * np.sin(lon)], -1)
    return d.reshape(-1, 3)


def conta(d):
    f = d.astype(np.float32)
    h = 0.21 * soma(f * 1.15, 3) + 0.055 * soma(f * 3.1 + 19, 4, True) + 0.016 * soma(f * 11, 5, True) + 0.0035 * soma(f * 60, 4)
    torto = 1 + 0.16 * perlin(f * 9 + 50)
    for D, R, V in zip(COVA_D, COVA_R, COVA_V):
        perto = d @ D > 1 - 2.9 * R * R
        if not perto.any():
            continue
        x = np.linalg.norm(d[perto] - D, axis=1) / R * torto[perto]
        fundo = 0.20 * R * V
        tigela = np.where(x < 1, fundo * (np.maximum(x, 0.34) ** 2 * 1.28 - 1), 0)
        aba = np.where(x < 1, fundo * 0.28 * sv(0.72, 1, x), fundo * 0.28 * np.maximum(0, (1.75 - x) / 0.75) ** 2.2)
        if R > 0.16:
            tigela = tigela + np.where(x < 0.3, fundo * 0.24 * (1 - (x / 0.3) ** 2), 0)  # o morro no meio das maiores
        h[perto] = h[perto] * (1 - 0.35 * V * sv(1.0, 0.6, x)) + tigela + aba
    w = d + 0.050 * np.stack([perlin(f * 5 + o) for o in (3, 31, 67)], -1) + 0.012 * np.stack([perlin(f * 21 + o) for o in (5, 37, 71)], -1)
    onde = sv(-0.10, 0.30, perlin(f * 1.7 + 11))
    g, m = beira(PLACAS, w), beira(MIUDAS, w)
    aberta = sv(-0.02, 0.42, perlin(f * 2.3 + 23) + 0.45 * perlin(f * 7 + 61))  # a fenda abre e fecha no caminho: na maior parte é só um sulco escuro, e a brasa aparece onde ela abre
    larga = 0.0022 + 0.0085 * aberta * (0.55 + 0.9 * np.abs(perlin(f * 34 + 13)))  # de 70 cm a 4 m, com a beira comida
    grande, fina = (1 - sv(0.15, 1.0, g / larga)) * sv(0.02, 0.35, aberta), (1 - sv(0.1, 1.0, m / 0.0021)) * onde * (0.25 + 0.75 * aberta)
    h = h - 0.011 * (1 - sv(0, 2.4, g / np.maximum(larga, 0.004))) - 0.0032 * (1 - sv(0.1, 1.2, m / 0.0026)) * onde
    brasa = np.clip(grande + 0.26 * aberta * np.exp(-g / (larga * 2.1)) + 0.60 * fina, 0, 1)
    liso = sv(-0.985, -0.80, d[:, 2])  # embaixo, onde o rival segura: quase lisa, e é ali que as fendas mais ardem
    return h * (0.005 + 0.995 * liso), brasa


def pedaco(j):
    h, b = conta(faixa(j, j + 64))
    return j, h.reshape(64, L).astype(np.float32), b.reshape(64, L).astype(np.float32)


def faz():
    alto, brasa = np.zeros((A, L), np.float32), np.zeros((A, L), np.float32)
    with Pool(7) as trabalho:
        for j, h, b in trabalho.imap_unordered(pedaco, range(0, A, 64)):
            alto[j:j + 64], brasa[j:j + 64] = h, b
    return alto, brasa


def escondido(alto):
    """quanto cada ponto fica abaixo do que há em volta, em três tamanhos"""
    o = 0
    for s, k in ((3, 130), (12, 42), (48, 13)):
        o = o + np.maximum(0, gaussian_filter(alto, s, mode=('nearest', 'wrap')) - alto) * k
    return np.exp(-o * 0.9)


def confere(pasta, rg, brasa, oc):
    """uma bola iluminada de lado, para olhar sem abrir o jogo: as mesmas contas de meteoro.hlsl, sem as fotos"""
    n = 900
    y, x = np.mgrid[1:-1:n * 1j, -1:1:n * 1j][0], np.mgrid[1:-1:n * 1j, -1:1:n * 1j][1]
    r2 = x * x + y * y
    z = np.sqrt(np.maximum(0, 1 - r2))
    d = np.stack([z, x, y], -1)
    u = ((np.arctan2(d[..., 2], d[..., 0]) / (2 * np.pi) + 0.5) * L).astype(int) % L
    v = np.clip((0.5 - np.arcsin(np.clip(d[..., 1], -1, 1)) / np.pi) * A, 0, A - 1).astype(int)
    leste = np.stack([-d[..., 2], 0 * x, d[..., 0]], -1)
    leste /= np.maximum(np.linalg.norm(leste, axis=-1, keepdims=True), 1e-6)
    norte = np.cross(d, leste) * -1
    norte = np.where(norte[..., 1:2] < 0, -norte, norte)
    q = rg[v, u]
    nn = leste * q[..., :1] + norte * q[..., 1:2] + d * np.sqrt(np.maximum(0, 1 - (q ** 2).sum(-1)))[..., None]
    luz = np.array([0.45, -0.62, 0.64])
    cor = (np.maximum(0, nn @ luz) * 1.25 + 0.04)[..., None] * oc[v, u][..., None] * np.array([0.30, 0.27, 0.25])
    cor += (brasa[v, u] ** 2)[..., None] * np.array([1.6, 0.34, 0.04])
    cor[r2 > 1] = 0
    Image.fromarray((np.clip(cor, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).save(os.path.join(pasta, 'meteoro.png'))


if __name__ == '__main__':
    alto, brasa = faz()
    dlat, dlon = np.pi / A, 2 * np.pi / L
    cos = np.maximum(np.cos((0.5 - (np.arange(A) + 0.5) / A) * np.pi), 0.02)[:, None]
    gx = (np.roll(alto, -1, 1) - np.roll(alto, 1, 1)) / (2 * dlon * cos)
    gy = -np.gradient(alto, dlat, axis=0)  # a linha de cima do mapa é o norte
    k = 1 / np.sqrt(1 + gx * gx + gy * gy)
    rg = np.stack([-gx * k, -gy * k], -1)
    oc = escondido(alto)
    fora = np.concatenate([rg * 0.5 + 0.5, brasa[..., None], oc[..., None]], -1)
    Image.fromarray((np.clip(fora, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGBA').save(os.path.join(RAIZ, 'Fonte', 'Arena', 'T_Meteoro_N.png'))
    menor = gaussian_filter(alto, 2, mode=('nearest', 'wrap')).reshape(512, 4, 1024, 4).mean((1, 3)).astype('<f4')
    menor.tofile(os.path.join(RAIZ, 'Content', 'Dados', 'meteoro.alto'))
    print('\naltura de', round(float(alto.min()), 3), 'a', round(float(alto.max()), 3), 'raios; brasa em', round(float((brasa > 0.5).mean() * 100), 1), '% da pedra')
    if len(sys.argv) > 1:
        confere(sys.argv[1], rg, brasa, oc)

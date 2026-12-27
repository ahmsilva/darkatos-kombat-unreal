"""Faz as texturas do sol da cena final do Marcão com fotos da sonda SDO, da NASA. Os endereços estão em Fonte/Arena/CREDITOS.md.
Uso: uv run --no-project --with numpy --with pillow --with scipy python sol.py <pasta baixada> <Fonte/Arena>
A sonda só vê um lado por vez, mas o sol gira em 27 dias: 14 dias de fotos, de dois em dois, dão a volta inteira. De cada uma fica a fatia do meio, onde a imagem não está achatada.
T_Sol: vermelho = superfície (luz de 304 Å, gás a 50 mil graus), verde = arcos e coroa baixa (171 Å), azul = luz visível, onde as manchas são escuras
T_Sol_Borda: o que sai para fora do disco, aberto numa faixa (deitado = volta inteira, em pé = de 0,98 a 1,27 raio): vermelho = labaredas (304 Å), verde = coroa (171 Å)"""
import datetime
import sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter1d, map_coordinates

DE, PARA = sys.argv[1] + '/', sys.argv[2] + '/'
LARG, ALTO = 8192, 4096
MEIO = 2047.5
DIAS = [datetime.date(2014, 10, 11) + datetime.timedelta(2 * k) for k in range(14)]
FRENTE = -13.0  # longitude, contada do meio da foto de 23/10, que fica virada para a câmera: a mancha gigante cai um pouco à direita


def raio(dia):
    """raio do sol na foto, em pontos de 0,6 segundo de arco: muda com a distância da Terra"""
    n = (dia - datetime.date(2014, 1, 4)).days
    return 959.63 / (1 - 0.01671 * np.cos(2 * np.pi * n / 365.25)) / 0.6


def tomba(dia):
    """quanto o polo norte do sol está virado para nós"""
    return np.radians(7.23 * np.cos(2 * np.pi * ((dia - datetime.date(2014, 9, 8)).days) / 365.25))


def intensidade(dia, canal):
    """desfaz as cores postiças da foto e devolve a força da luz, de 0 a 1"""
    a = np.asarray(Image.open(f'{DE}{dia:%Y%m%d}_{canal}.jpg').convert('RGB'), np.float32)
    if canal == 'f0304':  # tabela de cor: o vermelho enche primeiro, depois o verde, depois o azul
        r, g, b = a[..., 0], a[..., 1], a[..., 2]
        i = r * 176 / 255  # cada cor só conta depois que a anterior encheu: o resto é sujeira do JPEG
        i = np.where(r > 185, np.maximum(i, 120 + g * 135 / 255), i)
        i = np.where((g > 140) & (b > 8), np.maximum(i, 190 + b * 65 / 255), i)
    else:
        i = a[..., 1]
    return i / 255


def perfil(i, R, cheio):
    """tira o escuro ou o claro da beirada: divide pela luz comum de cada distância ao meio"""
    y, x = np.mgrid[0:4096:4, 0:4096:4]
    d = np.hypot(x - MEIO, y - MEIO) / R
    v = i[::4, ::4]
    q = np.array([np.median(v[(d >= k / 60) & (d < (k + 1) / 60)]) for k in range(59)])
    q = gaussian_filter1d(q, 2)
    return lambda r: cheio / np.maximum(np.interp(r, (np.arange(59) + 0.5) / 60, q), 0.02)


def pega(i, x, y):
    return map_coordinates(i, [y, x], order=1, mode='nearest')


def superficie():
    lon0 = [(d - DIAS[6]).days * 13.199 for d in DIAS]  # o meio de cada foto anda para trás na longitude
    soma, peso = np.zeros((ALTO, LARG, 3), np.float32), np.zeros((ALTO, LARG), np.float32)
    lat = (0.5 - (np.arange(ALTO) + 0.5) / ALTO) * np.pi
    lon = ((np.arange(LARG) + 0.5) / LARG - 0.5) * 360 + FRENTE
    f, z = np.random.default_rng(3), np.linspace(0, 1, ALTO)
    torto = sum(3.2 / k * np.sin(2 * np.pi * (k * 2.3 * z + f.random())) for k in range(1, 9))  # emenda sinuosa, para não virar uma linha reta
    for dia, l0 in zip(DIAS, lon0):
        d = (lon[None, :] + l0 + torto[:, None] + 180) % 360 - 180  # quanto cada ponto está longe do meio desta foto
        w = np.clip((15.6 - np.abs(d)) / 4.5, 0, 1).astype(np.float32)
        w = w * w * (3 - 2 * w)
        cols = np.where(w.max(0) > 0)[0]
        dl, La = np.radians(d[:, cols] - torto[:, None]), lat[:, None]
        B, R = tomba(dia), raio(dia)
        X = np.cos(La) * np.sin(dl)
        Y = np.sin(La) * np.cos(B) - np.cos(La) * np.cos(dl) * np.sin(B)
        r = np.minimum(np.hypot(X, Y), 0.985)
        for k, (canal, cheio, alto) in enumerate((('f0304', 0.30, 1.003), ('f0171', 0.26, 1.004), ('f_HMI_cont_aiascale', 0.86, 1.0))):
            i = intensidade(dia, canal)
            p = perfil(i, R, cheio)
            soma[:, cols, k] += pega(i, MEIO + X * R * alto, MEIO - Y * R * alto) * p(r) * w[:, cols]
        peso[:, cols] += w[:, cols]
        print(dia, len(cols), flush=True)
    m = soma / np.maximum(peso, 1e-3)[..., None]
    # as calotas dos polos vêm sempre achatadas: entra no lugar um pedaço calmo do meio do mapa, virado para cima
    lo = np.radians(lon - FRENTE)
    for s in (1, -1):
        linhas = np.where(lat * s > np.radians(58))[0]
        La = lat[linhas][:, None]
        px, py, pz = np.cos(La) * np.sin(lo), np.cos(La) * np.cos(lo), np.sin(La) * s * np.ones_like(lo)
        u = ((np.arctan2(px, pz) + np.radians(150 if s > 0 else -120)) / (2 * np.pi) + 0.5) % 1 * LARG
        v = (0.5 - np.arcsin(np.clip(py * 0.96 + (0.12 if s > 0 else -0.1), -1, 1)) / np.pi) * ALTO
        k = np.clip((np.degrees(np.abs(La)) - 60) / 9, 0, 1)
        k = k * k * (3 - 2 * k)
        for c in range(3):
            novo = map_coordinates(m[..., c], [v, u], order=1, mode='wrap')
            novo *= np.median(m[linhas[0] if s < 0 else linhas[-1], :, c]) / np.median(novo)
            m[linhas, :, c] = m[linhas, :, c] * (1 - k) + np.minimum(novo, 1) * k
    m[..., 2] = np.clip(m[..., 2], 0, 1)
    grava('T_Sol', m)


def borda():
    """junta as labaredas de vários dias: em cada direção fica a mais forte, com as emendas macias"""
    L, A = 4096, 512
    g, r = (np.arange(L) + 0.5) / L * 2 * np.pi, 0.98 + 0.29 * (np.arange(A) + 0.5) / A
    camadas = []
    for canal in ('f0304', 'f0171'):
        tudo = []
        for dia in DIAS[::2] if canal == 'f0304' else DIAS[3:4]:
            i, R = intensidade(dia, canal), raio(dia)
            if canal == 'f0304':
                i[3480:3640, :1120] = 0  # a data escrita na foto
            x, y = MEIO + np.sin(g)[None] * r[:, None] * R, MEIO - np.cos(g)[None] * r[:, None] * R
            tudo.append(pega(i, x, y))
        camadas.append(np.max(tudo, 0))
    grava('T_Sol_Borda', np.dstack([camadas[0][::-1], camadas[1][::-1], camadas[0][::-1] * 0]))


def grava(nome, a):
    a = (np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(a).save(PARA + nome + '.png')
    print(nome, a.shape, a.reshape(-1, a.shape[2]).mean(0).round(1))


{'superficie': superficie, 'borda': borda}[sys.argv[3]]() if len(sys.argv) > 3 else (superficie(), borda())

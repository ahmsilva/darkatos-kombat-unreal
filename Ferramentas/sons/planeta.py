"""Monta os sons de um planeta explodindo: `astro_terra_1.ogg` (a Terra, 9 s) e `astro_planeta_1.ogg` (lua, Marte e os outros, 6 s).
Uso: uv run --with numpy --with scipy --with soundfile python Ferramentas/sons/planeta.py
Depois apague os dois de Content/Sons e rode importar.py com `sons`: ele só importa os que faltam.

Como é feito: um golpe seco, a crosta se soltando um instante depois (o segundo tranco, maior), e uma cauda longa que vai ficando abafada, como quem ouve do espaço.
O grave fica no meio (igual nos dois lados) e é saturado de leve: os harmônicos fazem ele aparecer também em caixa pequena.
"""
import os
import numpy as np
import soundfile as sf
from scipy import signal

SR = 44100
SONS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Fonte', 'Sons'))
sorte = np.random.default_rng(12)


def abre(nome, vel=1.0):
    """camada em estéreo, com pico 1; vel menor que 1 = mais grave e mais lenta"""
    x, sr = sf.read(os.path.join(SONS, 'planeta', nome + '.mp3'), always_2d=True)
    assert sr == SR and x.shape[1] == 2, nome
    x = signal.resample_poly(x, 1000, int(round(vel * 1000)), axis=0)
    return x / np.abs(x).max()


def filtra(x, tipo, f, ordem=2):
    return signal.sosfilt(signal.butter(ordem, f, tipo, fs=SR, output='sos'), x, axis=0)


def um_lado(x):
    """só o canal esquerdo, nos dois lados: na `onda` os canais vêm invertidos, e somados se anulariam"""
    return np.repeat(x[:, :1], 2, 1)


def mistura(saida, x, em, ganho, solta=None):
    """soma x em `em` segundos; solta = em quantos segundos ele cai a um terço"""
    if solta:
        x = x * np.exp(-np.arange(len(x)) / SR / solta)[:, None]
    i = int(em * SR); n = min(len(x), len(saida) - i)
    saida[i:i + n] += x[:n] * ganho


def tombo(de, ate, dura, cai):
    """o grave que despenca: começa em `de` Hz e desce até `ate`"""
    t = np.arange(int(dura * SR)) / SR; f = ate + (de - ate) * np.exp(-t / 0.22)
    x = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / cai) * np.minimum(1, t / 0.004)
    return np.repeat(x[:, None], 2, 1)


def sopro(dura, corte, cai):
    """o corpo do estouro: ruído grave, um pouco diferente em cada lado"""
    n = int(dura * SR); t = np.arange(n) / SR; x = filtra(sorte.standard_normal((n, 2)), 'low', corte); x = filtra(x, 'high', 45)
    return x / np.abs(x).max() * (np.exp(-t / cai) * np.minimum(1, t / 0.006))[:, None]


def fecha(x, de, ate, dura):
    """o agudo some aos poucos: mistura cinco versões cada vez mais abafadas"""
    cortes = np.geomspace(de, ate, 5); t = np.clip(np.arange(len(x)) / SR / dura, 0, 1) * 4; y = np.zeros_like(x)
    for i, c in enumerate(cortes):
        y += filtra(x, 'low', c) * np.clip(1 - np.abs(t - i), 0, 1)[:, None]
    return y


def monta(nome, dura, tranco, cauda):
    y = np.zeros((int(dura * SR), 2))
    # o golpe
    mistura(y, tombo(120, 31, 2.5, 0.75), 0, 1.0)
    mistura(y, sopro(1.6, 900, 0.22), 0, 0.85)
    mistura(y, um_lado(abre('onda', 0.9)), 0, 0.55, 1.6)
    mistura(y, abre('crosta', 0.72), 0, 0.75, 1.5)
    # a crosta se solta: o segundo tranco, mais largo e mais grave
    mistura(y, tombo(85, 24, 4, 1.5), tranco, 1.0)
    mistura(y, sopro(4, 420, 0.9), tranco, 0.95)
    mistura(y, abre('crosta', 0.5), tranco, 0.95, cauda * 0.6)
    mistura(y, abre('detonacao', 0.8), tranco, 0.6, cauda)
    # a cauda: o ronco do que sobrou, e pedaços do tamanho de continentes se partindo longe
    mistura(y, abre('ronco', 0.6), tranco + 0.2, 0.55, cauda)
    mistura(y, filtra(abre('crosta', 0.38), 'low', 700), tranco + 1.1, 0.6, cauda)
    y = fecha(y, 7000, 420, dura * 0.8)
    # o espaço em volta: um eco enorme e escuro, só acima do grave, para não embolar
    n = int(4 * SR); t = np.arange(n) / SR; eco = filtra(sorte.standard_normal((n, 2)) * np.exp(-t / 1.1)[:, None], 'low', 900); eco /= np.sqrt((eco ** 2).sum(0))
    seco = filtra(y, 'high', 90); y += 0.42 * np.stack([signal.fftconvolve(seco[:, c], eco[:, c])[:len(y)] for c in (0, 1)], 1)
    y = filtra(y, 'high', 22)
    grave = filtra(y, 'low', 110).mean(1, keepdims=True); y = y - filtra(y, 'low', 110) + grave # o grave no meio
    y = np.tanh(y / np.abs(y).max() * 3.0)
    n = int(1.6 * SR); y[-n:] *= (np.cos(np.linspace(0, np.pi, n)) * 0.5 + 0.5)[:, None]
    y *= 0.86 / np.abs(y).max()
    with sf.SoundFile(os.path.join(SONS, nome + '.ogg'), 'w', SR, 2, format='OGG', subtype='VORBIS') as f: # aos poucos: de uma vez só, o libsndfile derruba o Python em arquivo comprido
        for i in range(0, len(y), 4096):
            f.write(y[i:i + 4096])


monta('astro_terra_1', 9.0, 0.95, 5.5)
monta('astro_planeta_1', 6.0, 0.55, 1.7)

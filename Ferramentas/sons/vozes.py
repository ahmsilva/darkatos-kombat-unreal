"""Masteriza as vozes: lê as gravações de Fonte/Vozes/gravadas (nunca mexe nelas) e escreve as prontas em Fonte/Vozes.
Uso: python Ferramentas/sons/vozes.py [começo do nome ...]   (precisa de numpy, scipy e soundfile; sem nome, faz todas)
Gravação nova entra em gravadas. Depois apague de Content/Sons as que mudaram e rode importar.py com `sons`: ele só importa as que faltam.

A ordem: tira o ronco, abaixa o chiado entre as palavras, equaliza cada faixa na direção de uma voz clara, devolve o brilho que o
celular cortou, segura os "s", comprime, leva ao volume do tipo de fala e limita o pico em -1 dB. A duração não muda (a legenda e a boca
contam com ela), menos nas que têm ECO, que ganham a cauda.
"""
import glob
import os
import re
import sys
import time
from math import gcd
from multiprocessing import Pool
import numpy as np
import soundfile as sf
from scipy import signal
from scipy.ndimage import maximum_filter1d, uniform_filter1d

SR = 48000
VOZES = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Fonte', 'Vozes'))

# o desenho médio, em terços de oitava, das vozes do Boris, do Marcão e do narrador, que saem claras na mesa do jogo
BANDAS = np.array([80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000])
FALA = np.array([-16, -11, -12, -14, -13, -14, -12, -12, -12, -14, -16, -17, -18, -17, -18, -16, -16, -15, -16, -19, -21, -25, -30, -40.])
GRITO = np.array([-32, -22, -22, -18, -18, -20, -16, -16, -13, -9, -9, -10, -11, -15, -17, -14, -17, -20, -25, -25, -27, -30, -36, -45.])
FORCA_EQ, SOBE, DESCE = 0.75, 10.0, 7.0  # quanto do caminho até o desenho, e o máximo de dB para cima e para baixo

# volume de cada tipo de fala, em dB percebidos (ponderação K, só onde há voz); o primeiro que casar vale
VOLUME = [(r'transforma_sol', -14.0), (r'angustia|especial_grito', -11.5), (r'transforma|vinganca|especial|raio_fogo|palma', -12.5), (r'ataque|tiro|defesa|esquiva', -15.5), (r'dano$|dano_\d', -15.5), (r'dano|forte|gelo|ki', -14.5), (r'', -13.5)]
# repetições (segundos, ganho) somadas à voz seca, cada vez mais escuras. O grito do Sem Escolha ecoa no mapa vazio
ECO = {'dedos_angustia': [(0.09, 0.26), (0.21, 0.24), (0.42, 0.22), (0.70, 0.15), (1.05, 0.09)]}

# gritos dos Ultimates do Dedos: valem as versões de antes da redublagem, que ficaram melhores. As gravações novas seguem em gravadas, mas não são masterizadas
ANTIGAS = {'dedos_angustia', 'dedos_especial_grito', 'dedos_especial_grito_1'}

db = lambda x: 20 * np.log10(np.maximum(x, 1e-9))
ganho = lambda d: 10 ** (d / 20)


def abre(p):
    x, s = sf.read(p, always_2d=True)
    x = x.mean(1)
    g = gcd(s, SR)
    return x if s == SR else signal.resample_poly(x, SR // g, s // g)


def corte(x, tipo, f, ordem=2):
    return signal.sosfiltfilt(signal.butter(ordem, f, tipo, fs=SR, output='sos'), x)


def nivel(x, ms):
    return np.sqrt(np.maximum(uniform_filter1d(x * x, max(1, int(SR * ms / 1000)), mode='constant'), 1e-12))


def solta(alvo, ataque, volta):
    """segue uma curva de ganho em dB (0 ou menos): desce em `ataque` ms, volta em `volta` ms. A cada 16 amostras, que basta"""
    c = alvo[::16]
    a, b = np.exp(-16 / (SR * ataque / 1000)), np.exp(-16 / (SR * volta / 1000))
    y = np.empty(len(c))
    v = 0.0
    for i, q in enumerate(c):
        k = a if q < v else b
        v = q + (v - q) * k
        y[i] = v
    return np.interp(np.arange(len(alvo)), np.arange(len(c)) * 16, y)


def volume(x):
    """dB percebidos: ponderação K da BS.1770, em blocos de 0,1 s, só os que ficam a menos de 15 dB do mais forte"""
    y = signal.lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, 0.73248077421585], x)
    y = signal.lfilter([1, -2, 1], [1, -1.99004745483398, 0.99007225036621], y)
    n = int(0.1 * SR)
    y = np.r_[y, np.zeros(max(0, n - len(y)))]
    e = np.array([np.mean(y[i:i + n] ** 2) for i in range(0, len(y) - n + 1, n // 4)]) + 1e-12
    return -0.691 + 10 * np.log10(e[e > e.max() * 10 ** -1.5].mean())


def desenho(x):
    n = 4096
    w = np.hanning(n)
    x = np.r_[x, np.zeros(max(0, n - len(x)))]
    F = np.array([np.abs(np.fft.rfft(x[i:i + n] * w)) ** 2 for i in range(0, len(x) - n + 1, n // 2)])
    e = F.sum(1)
    P = (F / (e[:, None] + 1e-20))[e > e.max() * 0.01].mean(0)
    f = np.fft.rfftfreq(n, 1 / SR)
    return np.array([10 * np.log10(P[(f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6))].sum() + 1e-9) for c in BANDAS])


def eh_grito(d):
    return d[(BANDAS >= 800) & (BANDAS <= 1250)].max() > d[(BANDAS >= 160) & (BANDAS <= 500)].max()


def equaliza(x):
    d = desenho(x)
    falta = (GRITO if eh_grito(d) else FALA) - d
    falta = np.convolve(np.pad(falta, 2, 'edge'), [0.12, 0.23, 0.3, 0.23, 0.12], 'valid')  # curva larga: muda o tom, não a voz
    q = np.clip(falta * FORCA_EQ, -DESCE, SOBE)
    q[BANDAS < 160] = np.minimum(q[BANDAS < 160], 1.5)  # grave que não foi gravado é só ronco
    q[d < -45] = np.minimum(q[d < -45], 4)  # onde não há voz, só haveria chiado para subir
    f = np.r_[0, 40, BANDAS, SR / 2]
    h = signal.firwin2(2047, f, ganho(np.r_[q[0], q[0], q, q[-1]]), fs=SR)
    return signal.fftconvolve(np.pad(x, 1023), h, 'valid')


def brilho(x):
    """harmônicos da própria voz acima de 5 kHz, só no que falta para o desenho, e nunca mais que 14 dB abaixo do corpo dela"""
    d = desenho(x)
    alto = (BANDAS >= 6300) & (BANDAS <= 12500)
    alvo = GRITO if eh_grito(d) else FALA
    soma = lambda v: 10 * np.log10((10 ** (v[alto] / 10)).sum())
    quer, tem = soma(alvo) - 3, soma(d)
    if tem >= quer:
        return x
    b = corte(x, 'bandpass', [2200, 5200])
    e = nivel(b, 8) + 1e-5
    h = corte(np.tanh(2.2 * b / e + 0.5) * e, 'bandpass', [5500, 13000], 3)
    falta = 10 ** (quer / 10) - 10 ** (tem / 10)
    r = np.sqrt(np.mean(x * x) * falta / (np.mean(h * h) + 1e-12))
    return x + h * min(r, ganho(-14) * np.sqrt(np.mean(x * x) / (np.mean(h * h) + 1e-12)))


def chiado(x):
    """entre as palavras, o fundo desce até 10 dB: o equalizador ia subi-lo junto"""
    n = db(nivel(x, 25))
    chao = np.percentile(n, 99) - 34
    q = np.clip((n - chao) * 0.8, -10, 0)
    return x * ganho(uniform_filter1d(q, int(0.03 * SR)))


def segura_s(x):
    b = corte(x, 'bandpass', [5000, 10500])
    passa = db(nivel(b, 6)) - db(nivel(x, 60)) + 9  # o "s" que passa de 9 dB abaixo da voz
    q = solta(-np.clip(passa * 0.7, 0, 10), 2, 45)
    return x + b * (ganho(q) - 1)


def comprime(x, razao=2.8, joelho=8):
    n = db(nivel(x, 12))
    limiar = db(np.sqrt(np.mean(x[n > n.max() - 25] ** 2))) - 5
    d = n - limiar
    corta = np.where(d <= -joelho / 2, 0, np.where(d >= joelho / 2, d, (d + joelho / 2) ** 2 / (2 * joelho)))
    return x * ganho(solta(-corta * (1 - 1 / razao), 6, 110))


def limita(x, teto=-1.0):
    """o pico entre as amostras também conta: mede quatro vezes mais fino e olha 2 ms à frente"""
    p = np.abs(signal.resample_poly(x, 4, 1)).reshape(-1, 4).max(1)
    n = int(0.002 * SR) | 1
    q = np.minimum(0, teto - 0.1 - db(p))
    q = -maximum_filter1d(-q, 2 * n + 1)
    volta = solta(q, 0.05, 60)
    return x * ganho(uniform_filter1d(np.minimum(q, volta), n))


def ecoa(x, voltas):
    y = np.r_[x, np.zeros(int((voltas[-1][0] + 0.15) * SR))]
    for i, (s, g) in enumerate(voltas):
        r = corte(corte(x, 'highpass', 220), 'lowpass', 5200 * 0.78 ** i)
        k = int(s * SR)
        y[k:k + len(x)] += r * g
    f = int(0.25 * SR)
    y[-f:] *= np.linspace(1, 0, f) ** 1.5
    return y


def masteriza(nome, x):
    x = corte(x - x.mean(), 'highpass', 75)
    x = segura_s(brilho(equaliza(chiado(x / np.abs(x).max()))))
    x = comprime(x)
    if nome in ECO:
        x = ecoa(x, ECO[nome])
    alvo = next(v for r, v in VOLUME if re.search(r, nome.split('_', 1)[1]))
    y = x
    g = 0.0
    for _ in range(4):  # o limitador tira um pouco do volume; pede de novo, sem passar de 7 dB de aperto
        g += alvo - volume(y)
        g = min(g, 7 - 1 - db(np.abs(x).max()))
        y = limita(x * ganho(g))
    a, f = int(0.004 * SR), int(0.025 * SR)
    y[:a] *= np.linspace(0, 1, a)
    y[-f:] *= np.linspace(1, 0, f)
    return y


def faz(p):
    nome = os.path.basename(p)[:-4]
    x = abre(p)
    y = masteriza(nome, x)
    for vez in range(20):  # outro programa pode estar lendo o arquivo
        try:
            sf.write(os.path.join(VOZES, nome + '.wav'), y, SR, subtype='PCM_16')
            break
        except sf.LibsndfileError:
            if vez == 19:
                raise
            time.sleep(0.3)
    return f'{nome:28} volume {volume(x):6.1f} -> {volume(y):6.1f}   pico {db(np.abs(y).max()):5.1f}   {len(x) / SR:.2f} -> {len(y) / SR:.2f} s'


if __name__ == '__main__':
    quais = tuple(sys.argv[1:]) or ('',)
    todas = [p for p in sorted(glob.glob(os.path.join(VOZES, 'gravadas', '*.wav'))) if os.path.basename(p).startswith(quais) and os.path.basename(p)[:-4] not in ANTIGAS]
    with Pool(4) as grupo:
        for linha in grupo.imap(faz, todas):
            print(linha)

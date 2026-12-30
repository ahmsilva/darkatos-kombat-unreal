"""Monta os sons de destruição (entulho, blocos, lajes, paredes, vidraças, lataria, carro que explode, prédio que desaba e o laço de escombros) com as gravações CC0 de Fonte/Sons.
Uso: uv run --no-project --with numpy --with scipy --with soundfile python Ferramentas/sons/destruicao.py [pasta de saída]
Depois, importar.py com `sons`: ele só importa os que faltam, então apague antes de Content/Sons os que mudaram. As quantidades têm de bater com "sons" em Content/Dados/sons.json; quem toca é UDKSom::Quebra.
Cada som é um corpo grave (a massa que bate) e uma chuva de grãos: pedacinhos cortados das gravações de pedra, terra e vidro quebrando, cada um no seu tom, no seu tempo e no seu volume. Por isso as versões são diferentes de verdade, e não a mesma em outro tom.
"""
import os
import sys
import numpy as np
import soundfile as sf
from scipy import signal

SR = 44100
SONS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Fonte', 'Sons'))
PARA = sys.argv[1] if len(sys.argv) > 1 else SONS
sorte = np.random.default_rng(1970)
guardadas = {}


def abre(nome, vel=1.0):
    """gravação em mono; vel menor que 1 = mais grave e mais lenta"""
    if nome not in guardadas:
        x, sr = sf.read(os.path.join(SONS, nome + '.ogg'), always_2d=True)
        assert sr == SR, nome
        x = x.mean(1)
        guardadas[nome] = x / np.abs(x).max()
    return muda(guardadas[nome], vel)


def muda(x, vel):
    n = max(8, int(len(x) / vel))
    return np.interp(np.arange(n) * vel, np.arange(len(x)), signal.sosfilt(signal.butter(6, min(0.98, 0.95 / vel), 'low', output='sos'), x) if vel > 1.02 else x)


def filtra(x, tipo, f, ordem=2):
    return signal.sosfilt(signal.butter(ordem, f, tipo, fs=SR, output='sos'), x, axis=0)


def pontas(x, entra=0.002, sai=0.03):
    x = x.copy()
    a, b = min(len(x), int(entra * SR)), min(len(x), int(sai * SR))
    x[:a] *= np.linspace(0, 1, a)
    x[len(x) - b:] *= np.linspace(1, 0, b) ** 1.6
    return x


def corta_graos(nome, vao=0.045):
    """parte a gravação em cada estalo dela: do ataque até o próximo"""
    x = filtra(abre(nome), 'high', 90)
    h = int(0.004 * SR)
    e = np.sqrt(np.convolve(x * x, np.ones(h) / h, 'same'))[::h]
    sobe = np.maximum(0, np.diff(np.log(e + 2e-3), prepend=np.log(2e-3)))
    onde, ultimo = [], -99
    for i in np.argsort(-sobe):
        if sobe[i] < 0.25 or len(onde) > 24:
            break
        if all(abs(i - j) * h > vao * SR for j in onde):
            onde.append(i)
    onde = sorted(onde) + [len(e)]
    fora = []
    for a, b in zip(onde, onde[1:]):
        g = x[max(0, a * h - h):min(b * h, a * h + int(0.26 * SR))]
        if len(g) > 0.03 * SR and np.abs(g).max() > 0.02:
            fora.append(pontas(g / np.abs(g).max(), 0.001, min(0.05, len(g) / SR * 0.5)))
    return fora


PEDRA = corta_graos('gelo_1') + corta_graos('tremor_3') + corta_graos('tremor_1') + corta_graos('tremor_2')
VIDRO = corta_graos('gelo_2') + corta_graos('gelo_3') + corta_graos('gelo_1')


def mesa(s):
    return np.zeros((int(s * SR), 2))


def poe(m, x, onde=0.0, ganho=1.0, lado=0.0):
    i = int(onde * SR)
    n = min(len(x), len(m) - i)
    if n > 0:
        m[i:i + n, 0] += x[:n] * ganho * np.cos((lado + 1) * np.pi / 4) * 1.414
        m[i:i + n, 1] += x[:n] * ganho * np.sin((lado + 1) * np.pi / 4) * 1.414


def chuva(m, graos, de, ate, quantos, vel, lp, ganho=1.0, cai=1.5, largo=0.7, fim=0.12):
    """grãos espalhados de `de` a `ate`: muitos no começo e poucos no fim (cai), quase todos baixos e alguns altos; no fim, mais agudos e fracos, como o cascalho que sobra"""
    ultimo = -1
    for u in np.sort(sorte.random(quantos) ** cai):
        k = int(sorte.integers(len(graos)))
        k = (k + 1) % len(graos) if k == ultimo else k
        ultimo = k
        v = vel[0] * (vel[1] / vel[0]) ** min(1.0, max(0.0, sorte.random() * 0.75 + 0.35 * u))
        g = muda(graos[k], v)
        g = filtra(g, 'low', min(18000, lp * (0.6 + 0.8 * sorte.random())))
        forte = (0.10 + 0.90 * sorte.random() ** 3.2) * (1 - (1 - fim) * u ** 0.8)
        poe(m, g, de + (ate - de) * u, ganho * forte, largo * sorte.uniform(-1, 1))


def corpo(nome, vel, lp, dur, hp=38):
    """a massa que bate: só o grave de uma gravação, do ataque em diante"""
    x = abre(nome, vel)
    x = x[max(0, int(np.argmax(np.abs(x) > 0.25)) - int(0.004 * SR)):][:int(dur * SR)]
    return pontas(filtra(filtra(x, 'low', lp), 'high', hp), 0.002, dur * 0.55)


def ronco(s, pontos, nomes=('tremor_1', 'tremor_2', 'explosao_2'), vel=0.42, lp=240):
    """o chão que treme: gravações esticadas, cada pedaço de um ponto diferente, só o grave"""
    m = mesa(s)
    t = 0.0
    while t < s:
        x = abre(nomes[int(sorte.integers(len(nomes)))], vel * sorte.uniform(0.85, 1.18))
        a = int(sorte.uniform(0.02, 0.35) * len(x))
        x = x[a:a + int(sorte.uniform(0.7, 1.2) * SR)]
        x = pontas(filtra(x, 'low', lp), 0.22, 0.30)
        poe(m, x / (np.abs(x).max() + 1e-9), t, 1.0, sorte.uniform(-0.4, 0.4))
        t += sorte.uniform(0.22, 0.42)
    k = np.interp(np.arange(len(m)) / SR, [p[0] for p in pontos], [p[1] for p in pontos])
    return filtra(m, 'high', 32) * k[:, None] / (np.sqrt((m * m).mean()) + 1e-9) * 0.25


def rua(m, s=0.9, v=0.16):
    """a resposta da rua, entre os prédios: um rabo curto e escuro"""
    n = int(s * SR)
    r = sorte.standard_normal((n, 2)) * np.exp(-np.arange(n) / SR * 5.5 / s)[:, None]
    r[:int(0.018 * SR)] = 0
    r = filtra(filtra(r, 'low', 2600), 'high', 140)
    w = np.stack([signal.fftconvolve(m[:, c], r[:, c]) for c in (0, 1)], 1)
    fora = np.zeros_like(w)
    fora[:len(m)] = m
    return fora + w * (v * np.abs(m).max() / (np.abs(w).max() + 1e-9))


def forca(x):
    """volume que se percebe: o trecho mais forte de 60 ms, sem os graves que caixa pequena não toca (a mesma medida dos outros sons do jogo)"""
    y = x.mean(1)
    F = np.fft.rfft(y)
    f = np.fft.rfftfreq(len(y), 1 / SR)
    b = np.fft.irfft(F * (f ** 2 / (f ** 2 + 220 ** 2)), len(y))
    h = int(0.06 * SR)
    return 10 * np.log10(np.convolve(b * b, np.ones(h) / h, 'same').max() + 1e-12)


def grava(nome, x, alvo, laco=False):
    x = filtra(x, 'high', 30) if not laco else x
    x = x * 10 ** ((alvo - forca(x)) / 20)
    x = np.where(np.abs(x) > 0.6, np.sign(x) * (0.6 + 0.33 * np.tanh((np.abs(x) - 0.6) / 0.33)), x)
    if not laco:
        alto = np.abs(x).max(1)
        fim = len(x) - int(np.argmax(alto[::-1] > alto.max() * 0.006))
        x = x[:fim]
        k = min(len(x), int(0.06 * SR))
        x[len(x) - k:] *= np.linspace(1, 0, k)[:, None] ** 1.5
    sf.write(os.path.join(PARA, nome + '.ogg'), x.astype(np.float32), SR, format='OGG', subtype='VORBIS')
    print(f'{nome:16} {len(x) / SR:5.2f} s  força {forca(x):6.1f}  pico {np.abs(x).max():.2f}')


def u(a, b):
    return sorte.uniform(a, b)


BATE = ['defesa_1', 'defesa_2', 'defesa_3']
TERRA = ['tremor_1', 'tremor_2', 'tremor_3']
FOGO = ['explosao_1', 'explosao_2', 'explosao_3', 'explosao_4']

# um caco de concreto do tamanho da mão: seco, curto, com um ou dois quiques
for i in range(8):
    m = mesa(0.8)
    t = 0.0
    for q in range(int(sorte.integers(2, 5))):
        g = PEDRA[int(sorte.integers(len(PEDRA)))]
        poe(m, filtra(muda(g, u(0.55, 0.95)), 'low', u(3200, 6000)), t, 0.95 * 0.55 ** q, u(-0.3, 0.3))
        poe(m, corpo(BATE[(i + q) % 3], u(0.62, 0.95), u(700, 1300), 0.12), t, 0.55 * 0.5 ** q)
        t += u(0.07, 0.15) * 0.85 ** q
    chuva(m, PEDRA, 0.02, u(0.30, 0.55), 9, (0.8, 1.6), 7000, 0.28)
    grava(f'entulho_{i + 1}', rua(m, 0.5, 0.10), -21.5)

# um bloco que dois homens carregam: baque surdo e o que se esfarela
for i in range(7):
    m = mesa(1.4)
    poe(m, corpo(TERRA[i % 3], u(0.62, 0.85), u(380, 620), 0.5), 0, 1.0)
    poe(m, corpo(BATE[(i + 1) % 3], u(0.40, 0.55), 520, 0.35), 0.004, 0.9)
    poe(m, filtra(muda(PEDRA[int(sorte.integers(len(PEDRA)))], u(0.42, 0.62)), 'low', 3400), 0.0, 0.8)
    if i % 2:
        poe(m, corpo(BATE[i % 3], u(0.5, 0.65), 640, 0.25), u(0.16, 0.27), 0.45, u(-0.4, 0.4))
    chuva(m, PEDRA, 0.03, u(0.6, 1.0), 30, (0.5, 1.4), 5200, 0.42)
    grava(f'bloco_{i + 1}', rua(m, 0.8, 0.14), -17.5)

# uma laje inteira: o chão sente, ela se parte e o pó de pedra escorre
for i in range(5):
    m = mesa(2.6)
    poe(m, corpo(FOGO[i % 4], u(0.42, 0.55), 210, 1.1), 0, 1.15)
    poe(m, corpo(TERRA[i % 3], u(0.42, 0.55), 420, 0.9), 0.006, 0.9)
    for q in range(4):
        poe(m, filtra(muda(PEDRA[int(sorte.integers(len(PEDRA)))], u(0.30, 0.48)), 'low', 2800), u(0, 0.16), 0.8, u(-0.5, 0.5))
    poe(m, corpo(BATE[i % 3], u(0.34, 0.45), 460, 0.4), u(0.14, 0.30), 0.65, u(-0.4, 0.4))
    chuva(m, PEDRA, 0.04, u(1.4, 2.0), 85, (0.38, 1.3), 4600, 0.50)
    grava(f'laje_{i + 1}', rua(m, 1.2, 0.17), -14.5)

# a parede que leva o golpe: estala, abre e solta tijolo
for i in range(7):
    m = mesa(2.0)
    poe(m, corpo(FOGO[(i + 2) % 4], u(0.60, 0.80), u(420, 700), 0.6), 0, 0.85)
    poe(m, corpo(BATE[i % 3], u(0.5, 0.7), 1100, 0.3), 0, 0.7)
    for q in range(5):
        poe(m, filtra(muda(PEDRA[int(sorte.integers(len(PEDRA)))], u(0.45, 0.8)), 'low', 5200), u(0, 0.09), 0.85, u(-0.5, 0.5))
    chuva(m, PEDRA, 0.05, u(0.9, 1.5), 60, (0.45, 1.5), 6000, 0.50)
    if i % 3 == 1:
        chuva(m, VIDRO, 0.08, 0.9, 12, (0.9, 1.5), 12000, 0.22)
    grava(f'parede_{i + 1}', rua(m, 1.0, 0.15), -15.5)

# a vidraça que cai: o estouro, os cacos grandes e o tilintar no chão
for i in range(6):
    m = mesa(2.2)
    for q in range(3):
        poe(m, abre(f'gelo_{(i + q) % 3 + 1}', u(0.85, 1.3)), u(0, 0.10) * q, 0.75 - 0.15 * q, u(-0.5, 0.5))
    m = filtra(m, 'high', 420)
    chuva(m, VIDRO, 0.06, u(0.6, 0.9), 30, (0.9, 1.7), 15000, 0.45, 1.2)
    chuva(m, VIDRO, 0.5, u(1.2, 1.7), 16, (1.2, 2.1), 16000, 0.22, 1.1)
    grava(f'vidraca_{i + 1}', rua(m, 0.7, 0.10), -19.0)


def chapa(vel, dur, dobra=1.0):
    """a lataria: as batidas de metal, com os tons da chapa dobrando para baixo enquanto ela amassa"""
    n = int(dur * SR)
    t = np.arange(n) / SR
    x = np.zeros(n)
    soco = np.zeros(n)
    b = abre(BATE[int(sorte.integers(3))], vel)[:n]
    soco[:len(b)] = b
    for f in sorted(sorte.uniform(170, 2600, 11)):  # cada painel ressoa num punhado de tons, que não combinam entre si
        f *= vel
        q = u(9, 26)
        x += signal.sosfilt(signal.tf2sos(*signal.iirpeak(min(f, 9000), q, fs=SR)), soco) * u(0.5, 1.2)
    return pontas((soco * 0.8 + x * 1.1) * np.exp(-t * 5.0 / dur * dobra), 0.001, dur * 0.4)


# a lataria que leva pancada
for i in range(7):
    m = mesa(1.1)
    poe(m, chapa(u(0.55, 0.85), 0.5), 0, 1.0)
    poe(m, chapa(u(0.8, 1.2), 0.3), u(0.03, 0.08), 0.5, u(-0.4, 0.4))
    poe(m, corpo(BATE[i % 3], u(0.45, 0.6), 380, 0.3), 0, 0.8)
    chuva(m, VIDRO, 0.03, u(0.35, 0.7), 10, (0.7, 1.3), 9000, 0.20)
    grava(f'lata_{i + 1}', rua(m, 0.6, 0.12), -17.5)

# a batida de verdade: massa, metal que dobra em três tempos e vidro
for i in range(5):
    m = mesa(2.2)
    poe(m, corpo(FOGO[i % 4], u(0.55, 0.7), 300, 0.7), 0, 0.9)
    for q in range(5):
        poe(m, chapa(u(0.42, 0.95), u(0.35, 0.7)), q * u(0.035, 0.085), 1.0 * 0.8 ** q, u(-0.6, 0.6))
    chuva(m, VIDRO, 0.05, u(1.0, 1.5), 36, (0.8, 1.6), 13000, 0.34)
    chuva(m, PEDRA, 0.10, 1.0, 14, (0.5, 1.1), 5000, 0.26)
    grava(f'batida_{i + 1}', rua(m, 1.0, 0.16), -14.5)

# o tanque que estoura: o soco da gasolina, a bola de fogo que respira e o que cai depois
for i in range(4):
    m = mesa(4.2)
    poe(m, corpo(FOGO[i], u(0.40, 0.50), 170, 1.8), 0, 1.5)
    x = abre(FOGO[i], u(0.66, 0.80))
    poe(m, pontas(filtra(x, 'low', 5200), 0.001, 0.8), 0, 0.95, -0.15)
    poe(m, pontas(filtra(abre(FOGO[(i + 1) % 4], u(0.55, 0.68)), 'low', 3000), 0.001, 0.9), u(0.05, 0.11), 0.6, 0.25)
    poe(m, pontas(filtra(abre('fogao_1', u(0.42, 0.55)), 'low', 2400), 0.12, 1.2), 0.16, 0.65, 0.1)
    for q in range(3):
        poe(m, chapa(u(0.45, 0.8), 0.45), u(0.03, 0.2), 0.32, u(-0.7, 0.7))
    chuva(m, VIDRO, 0.3, 1.8, 18, (0.8, 1.5), 9000, 0.12, 1.1)
    for q in range(5):
        poe(m, chapa(u(0.7, 1.2), 0.3), u(0.9, 2.6), 0.10, u(-0.9, 0.9))
    chuva(m, PEDRA, 0.6, 3.0, 40, (0.5, 1.3), 4200, 0.20, 1.0)
    grava(f'estouro_{i + 1}', rua(m, 1.8, 0.20), -12.0)

# o prédio que vem abaixo: range, desce como um trem e assenta
for i in range(3):
    s = u(5.6, 6.6)
    m = mesa(s + 0.6)
    m[:int(s * SR)] += ronco(s, [(0, 0.15), (0.35, 0.9), (s * 0.55, 1.25), (s * 0.72, 1.0), (s, 0)], vel=u(0.38, 0.46))[:int(s * SR)] * 1.5
    poe(m, corpo(FOGO[i], 0.45, 260, 1.2), 0.02, 0.9)
    chuva(m, PEDRA, 0.05, s * 0.72, 260, (0.32, 0.9), 3400, 0.60, 0.85, 0.9, 0.9)
    chuva(m, PEDRA, s * 0.45, s, 130, (0.5, 1.5), 4600, 0.34, 1.3, 0.9, 0.08)
    t = 0.3
    while t < s * 0.74:  # as lajes, uma sobre a outra, sem compasso
        poe(m, corpo(FOGO[int(sorte.integers(4))], u(0.40, 0.62), u(230, 420), 0.8), t, u(0.35, 0.85), u(-0.5, 0.5))
        poe(m, filtra(muda(PEDRA[int(sorte.integers(len(PEDRA)))], u(0.28, 0.45)), 'low', 2200), t, u(0.4, 0.9), u(-0.7, 0.7))
        t += u(0.17, 0.62)
    chuva(m, VIDRO, 0.1, s * 0.6, 34, (0.7, 1.4), 9000, 0.10, 1.0)
    grava(f'desmorona_{i + 1}', rua(m, 2.0, 0.18), -14.0)

# o laço: entulho miúdo caindo sem parar, para ficar por baixo de tudo enquanto houver pedaço no ar
s, j = 9.0, 1.2
m = mesa(s + j + 0.05)
chuva(m, PEDRA, 0, s + j - 0.3, 1000, (0.65, 1.7), 9000, 0.50, 1.0, 0.9, 1.0)
chuva(m, PEDRA + VIDRO[:12], 0, s + j - 0.3, 700, (1.0, 1.9), 14000, 0.30, 1.0, 1.0, 1.0)
m = filtra(m, 'high', 190)  # sem o grave dos grãos, que juntos viravam galope
m += ronco(s + j + 0.05, [(0, 1), (s + j, 1)], vel=0.5, lp=320) * 0.12
n, k = int(s * SR), int(j * SR)
w = np.sqrt(np.linspace(0, 1, k))[:, None]
fora = m[:n].copy()
fora[:k] = m[:k] * w + m[n:n + k] * w[::-1]
grava('escombros_laco', fora, -21.0, True)

"""Monta os sons de quem não usa ki (concentração no chão e no ar, barreira do som) a partir das gravações de Fonte/Sons.
Uso: python Ferramentas/sons/concentracao.py   (precisa de numpy, scipy e soundfile)
Depois apague de Content/Sons os que mudaram e rode importar.py com `sons`: ele só importa os que faltam.
"""
import os
import numpy as np
import soundfile as sf
from scipy import signal

SR = 44100
SONS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Fonte', 'Sons'))
sorte = np.random.default_rng(7)


def abre(nome, vel=1.0):
    """gravação em estéreo; vel menor que 1 = mais grave e mais lenta"""
    x, sr = sf.read(os.path.join(SONS, nome + '.ogg'), always_2d=True)
    assert sr == SR, nome
    if x.shape[1] == 1:
        x = np.repeat(x, 2, 1)
    if vel != 1.0:
        x = signal.resample_poly(x, 1000, int(round(vel * 1000)), axis=0)
    return x


def filtra(x, tipo, f, ordem=2):
    return signal.sosfilt(signal.butter(ordem, f, tipo, fs=SR, output='sos'), x, axis=0)


def nivel(x, pico):
    return x * (pico / max(1e-9, np.abs(x).max()))


def tempo(s):
    return np.arange(int(s * SR)) / SR


def curva(s, pontos):
    t = tempo(s)
    return np.interp(t, [p[0] for p in pontos], [p[1] for p in pontos])[:, None]


def poe(mesa, x, onde=0.0, ganho=1.0):
    i = int(onde * SR)
    n = min(len(x), len(mesa) - i)
    if n > 0:
        mesa[i:i + n] += x[:n] * ganho


def cama(nome, s, vel, junta=0.35):
    """estica uma gravação curta: cópias emendadas com passagem suave, cada uma de um ponto diferente"""
    x = abre(nome, vel)
    n = int(s * SR)
    j = min(int(junta * SR), len(x) // 3)
    x = x[int(len(x) * 0.08):int(len(x) * 0.92)]
    env = np.ones(len(x))
    env[:j] = np.sin(np.linspace(0, np.pi / 2, j))
    env[-j:] = env[:j][::-1]
    fora = np.zeros((n + len(x), 2))
    i, vira = 0, False
    while i < n:
        fora[i:i + len(x)] += (x[:, ::-1] if vira else x) * env[:, None]
        i += len(x) - j
        vira = not vira
    return fora[:n]


def grave(s, de, ate, forma=1.0):
    """tom bem baixo que desliza"""
    t = tempo(s)
    f = ate + (de - ate) * np.exp(-t / (s * 0.22 * forma))
    x = np.sin(2 * np.pi * np.cumsum(f) / SR)
    return np.stack([x, x], 1)


def laco(x, junta=0.6):
    """fecha o fim no começo, sem emenda"""
    j = int(junta * SR)
    k = np.linspace(0, np.pi / 2, j)[:, None]
    y = x[:-j].copy()
    y[:j] = x[:j] * np.sin(k) + x[-j:] * np.cos(k)
    return y


def pontas(x, entra=0.003, sai=0.05):
    a, b = max(1, int(entra * SR)), max(1, int(sai * SR))
    x = x.copy()
    x[:a] *= np.linspace(0, 1, a)[:, None]
    x[-b:] *= np.linspace(1, 0, b)[:, None] ** 2
    return x


def aperta(x, k=1.6):
    return np.tanh(x * k) / np.tanh(k)


def grava(nome, x, pico):
    x = nivel(x - x.mean(0), pico)
    sf.write(os.path.join(SONS, nome + '.ogg'), x, SR, format='OGG', subtype='VORBIS')
    print(f'{nome}: {len(x) / SR:.2f} s')


def campo():
    """no chão: zumbido magnético grave, a terra tremendo e as pedrinhas estalando"""
    s = 6.6
    t = tempo(s)[:, None]
    m = np.zeros((len(t), 2))
    terra = filtra(cama('tremor_1', s, 0.55) + cama('tremor_2', s, 0.48), 'low', 260)
    poe(m, nivel(terra, 0.75))
    pulsa = 0.72 + 0.28 * np.sin(2 * np.pi * 0.5 * t + np.array([[0, 0.7]]))  # respira de 2 em 2 s
    zum = sum(g * np.sin(2 * np.pi * f * t + np.array([[0, q]])) for f, g, q in ((41, 0.5, 0.0), (43.5, 0.4, 0.5), (82, 0.28, 0.9), (87, 0.22, 1.6), (123.5, 0.12, 2.0), (165, 0.06, 0.4)))
    poe(m, nivel(aperta(zum * pulsa, 2.2), 0.42))
    ar = filtra(cama('voo_laco', s, 0.5), 'band', [180, 900])
    poe(m, nivel(ar, 0.16) * pulsa)
    # pedrinhas: estalos curtos tirados do gelo e do tremor, agudos e espalhados
    lascas = [filtra(abre(n, v), 'high', 1500) for n, v in (('gelo_1', 1.5), ('gelo_2', 1.8), ('gelo_3', 1.35), ('tremor_3', 1.6))]
    for _ in range(95):
        x = lascas[sorte.integers(len(lascas))]
        n = int(sorte.uniform(0.012, 0.05) * SR)
        i = sorte.integers(0, len(x) - n)
        g = x[i:i + n] * np.exp(-np.linspace(0, 5, n))[:, None]
        if np.abs(g).max() < 1e-3:
            continue
        lado = sorte.uniform(-0.8, 0.8)
        g = pontas(nivel(g, sorte.uniform(0.02, 0.1)), 0.0008, 0.004) * np.array([[1 - max(0, lado), 1 + min(0, lado)]])
        poe(m, g, sorte.uniform(0, s - 0.08))
    grava('campo_laco', laco(m), 0.55)


def ar():
    """no ar: o ar é puxado para dentro em ondas, cada uma cresce e é cortada; por baixo, a pressão no ouvido"""
    s = 6.0
    t = tempo(s + 0.6)[:, None]
    m = np.zeros((len(t), 2))
    sopro = cama('sopro_1', s + 0.6, 0.62) + 0.8 * cama('voo_laco', s + 0.6, 0.7)
    fase = (t / 1.2) % 1.0  # 5 ondas em 6 s: o laço fecha certo
    onda = fase ** 2.2 * np.clip((1 - fase) / 0.06, 0, 1)
    abafado, aberto = filtra(sopro, 'low', 420), filtra(sopro, 'band', [420, 2600])
    poe(m, nivel(abafado, 0.6) * (0.45 + 0.55 * onda))
    poe(m, nivel(aberto, 0.5) * onda)
    pressao = np.sin(2 * np.pi * 36 * t) * 0.6 + np.sin(2 * np.pi * 54.5 * t) * 0.35
    poe(m, nivel(aperta(pressao * (0.55 + 0.45 * onda), 1.8), 0.4) * np.ones((1, 2)))
    for k in range(6):  # no fim de cada onda o ar fecha com um baque surdo
        b = grave(0.32, 75, 34) * np.exp(-tempo(0.32) / 0.07)[:, None]
        poe(m, pontas(b, 0.004), (k + 1) * 1.2 - 0.03, 0.34)
    grava('ar_laco', laco(m), 0.55)


def suga():
    """começo da concentração no ar: o ar em volta some para dentro do corpo"""
    for i, (nome, vel) in enumerate((('sopro_1', 0.8), ('decola_1', 0.9))):
        s = 0.95
        m = np.zeros((int(s * SR), 2))
        x = abre(nome, vel)[::-1]  # de trás para a frente: cresce e corta
        x = x[-int(0.7 * SR):]
        env = np.linspace(0, 1, len(x))[:, None] ** 2.4
        poe(m, nivel(filtra(x, 'high', 160) * env, 0.75))
        b = grave(0.35, 90, 30) * np.exp(-tempo(0.35) / 0.1)[:, None]
        poe(m, pontas(b), 0.7, 0.55)
        grava(f'ar_suga_{i + 1}', pontas(m), 0.62)


def some():
    """os 0,3 s antes da barreira: o ar é espremido na frente do corpo e o som desaparece"""
    s = 0.3
    x = abre('barreira_forte_1', 1.25)[::-1]
    p = int(np.abs(x).max(1).argmax())
    x = x[max(0, p - int(0.26 * SR)):p]
    y = abre('sopro_1', 1.5)[::-1][-len(x):]
    m = np.zeros((int(s * SR), 2))
    env = np.linspace(0, 1, len(x))[:, None] ** 2
    poe(m, (nivel(x, 0.6) + nivel(y, 0.5)[:len(x)]) * env)
    grava('ar_some_1', pontas(m, 0.003, 0.004), 0.6)


def solta():
    """parou de concentrar no ar: a pressão presa escapa de uma vez"""
    s = 1.5
    m = np.zeros((int(s * SR), 2))
    poe(m, nivel(abre('barreira_1', 0.78), 0.7))
    poe(m, nivel(filtra(abre('sopro_1', 1.1), 'high', 250), 0.32) * 1.0, 0.03)
    b = grave(0.6, 110, 32) * np.exp(-tempo(0.6) / 0.15)[:, None]
    poe(m, pontas(b), 0.0, 0.5)
    grava('ar_solta_1', pontas(m, 0.002, 0.5), 0.72)


def palma():
    """a mão encosta no chão: baque seco e a terra responde"""
    s = 1.3
    m = np.zeros((int(s * SR), 2))
    poe(m, nivel(abre('pouso_1', 0.8), 0.5))
    poe(m, nivel(filtra(abre('tremor_3', 0.7), 'low', 500), 0.5), 0.02)
    b = grave(0.7, 85, 28) * np.exp(-tempo(0.7) / 0.18)[:, None]
    poe(m, pontas(b), 0.0, 0.6)
    grava('campo_mao_1', pontas(m, 0.002, 0.5), 0.7)


def estalo(largura):
    """onda em N: a pressão salta, cai em linha reta e volta. É a forma do estrondo sônico de verdade"""
    n = int(largura * SR)
    x = np.concatenate([np.linspace(1, -1, n), np.zeros(int(0.004 * SR))])
    return np.stack([x, x], 1)


def sonico():
    """quebra da barreira do som: dois estalos quase juntos (nariz e cauda), o baque e o ronco que rola para longe"""
    for i, (vao, boom, vel) in enumerate(((0.05, 'explosao_1', 0.8), (0.065, 'explosao_3', 0.72))):
        s = 3.4
        m = np.zeros((int(s * SR), 2))
        for onde, g in ((0.0, 0.9), (vao, 0.75)):
            poe(m, filtra(estalo(0.011), 'low', 7000), onde, g)
            poe(m, nivel(filtra(abre('barreira_2' if i else 'barreira_1', 1.1), 'high', 700), 0.45), onde, g)
        poe(m, nivel(filtra(abre(boom, vel), 'low', 2600), 0.75), 0.004)
        poe(m, nivel(abre('barreira_forte_1', 0.9), 0.75), 0.01)
        b = grave(1.2, 95, 27) * np.exp(-tempo(1.2) / 0.32)[:, None]
        poe(m, pontas(b), 0.0, 0.7)
        rola = filtra(np.concatenate([abre('decola_forte_1', 0.72), np.zeros((SR, 2))]), 'low', 420)[:int((s - 0.2) * SR)]
        eco = curva(len(rola) / SR, [(0, 0.2), (0.25, 1), (0.7, 0.5), (1.1, 0.75), (1.7, 0.35), (3.4, 0)])[:len(rola)]
        poe(m, nivel(rola * eco, 0.42), 0.16)
        grava(f'sonico_{i + 1}', pontas(aperta(nivel(m, 1.0), 1.7), 0.0005, 0.9), 0.93)


def supersonico():
    """voo depois da barreira: vento rasgado em cima e um ronco fundo que ficou para trás"""
    s = 4.6
    t = tempo(s)[:, None]
    m = np.zeros((len(t), 2))
    poe(m, nivel(cama('voo_laco', s, 1.0, 0.5), 0.5))
    poe(m, nivel(filtra(cama('voo_laco', s, 0.55, 0.5), 'low', 300), 0.55))
    rasga = filtra(cama('sopro_1', s, 1.25), 'band', [1200, 6000])
    poe(m, nivel(rasga, 0.2) * (0.7 + 0.3 * np.sin(2 * np.pi * 3 * t + np.array([[0, 1.1]]))))
    grava('voo_som_laco', laco(m), 0.5)


for f in (campo, ar, suga, some, solta, palma, sonico, supersonico):
    f()

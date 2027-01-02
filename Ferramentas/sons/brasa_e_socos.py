"""Monta os sons do Mario (`brasa_*.ogg`) e os socos de todos (`punho_*.ogg` e `punho_forte_*.ogg`).
Uso: uv run --with numpy --with scipy python Ferramentas/sons/brasa_e_socos.py [começo do nome]   (precisa do ffmpeg)
Depois apague de Content/Sons os que mudaram e rode importar.py com `sons`: ele só importa os que faltam.

As camadas foram geradas no ElevenLabs e estão em Fonte/Sons/brasa e Fonte/Sons/socos. Nada do anime entra aqui: a Respiração das Chamas do Rengoku só serviu de medida.
O que se mediu nela: a labareda tem médio de sobra (500 a 1600 Hz quase no nível do grave), cresce antes de estourar e acaba em brasa. O fogo antigo era só grave e curto.
Os socos são de desenho: graves, redondos e abafados. A primeira versão, com o estalo da pele à mostra, o André achou "muito karatê". O que se mediu em Invincible e Smash: o agudo fica de 18 a 30 dB abaixo,
o corpo mora em 70 a 180 Hz e a nota despenca de uns 155 para 95 Hz. Só grave também não serve: sem nada em 200 a 900 Hz vira bumbo, que era o defeito dos socos originais.
"""
import os
import subprocess
import sys
import numpy as np
from scipy import signal
from scipy.ndimage import minimum_filter1d, uniform_filter1d

SR = 44100
SONS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Fonte', 'Sons'))
CORTES = [28, 70, 180, 520, 1600, 5000, 16000]
MEIOS = [44, 112, 306, 912, 2828, 8944]
TIMBRES = {  # quanto cada faixa deve ter, em dB
    'fogo': (-3, 0, -1, -4, -9, -14), 'lamina': (-4, -1, -2, -4, -2, -6), 'aco': (-20, -14, -12, -7, 0, -4), 'urro': (-9, -3, 0, -2, -9, -16), 'enorme': (0, -1, -3, -7, -11, -16),
    'fofo': (-1, 0, -5, -8, -12, -18), 'oco': (-4, 0, -2, -7, -13, -19), 'pow': (-2, 0, -6, -6, -9, -15), 'fundo': (0, -1, -6, -8, -13, -19), 'gigante': (0, -1, -6, -8, -12, -18)}


def abre(nome, vel=1.0):
    """uma tomada em estéreo, com pico 1; vel menor que 1 = mais grave e mais lenta"""
    for pasta in ('brasa', 'socos', 'tengai', 'metal'):
        p = os.path.join(SONS, pasta, nome + '.mp3')
        if os.path.exists(p):
            break
    r = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True, check=True)
    x = np.frombuffer(r.stdout, np.float32).reshape(-1, 2).astype(np.float64); x = filtra(x - x.mean(0), 'highpass', 28, 4)
    if vel != 1:
        x = signal.resample_poly(x, 1000, int(round(vel * 1000)), axis=0)
    return x / np.abs(x).max()


def queda(de, ate, cai, some):
    """o "pow" de desenho: uma nota que despenca de `de` para `ate` Hz"""
    t = np.arange(int(1.2 * SR)) / SR; f = 2 * np.pi * np.cumsum(ate + (de - ate) * np.exp(-t / cai)) / SR
    x = (np.sin(f) + 0.35 * np.sin(2 * f) + 0.14 * np.sin(3 * f)) * np.exp(-t / some) * (1 - np.exp(-t / 0.003)); return np.stack([x, x], 1) / np.abs(x).max()


def filtra(x, tipo, f, ordem=2):
    return signal.sosfilt(signal.butter(ordem, f, tipo, fs=SR, output='sos'), x, axis=0)


def envelope(x, passo=0.005):
    n = int(passo * SR); k = len(x) // n
    return np.sqrt((x[:k * n].reshape(k, -1) ** 2).mean(1) + 1e-12)


def ataque(x, abaixo):
    """onde o som começa: o primeiro instante a menos de `abaixo` dB do mais forte"""
    e = envelope(x); return max(0, int(np.argmax(e > e.max() * 10 ** (-abaixo / 20)) * 0.005 * SR) - int(0.003 * SR))


def camada(c, abaixo):
    """c: (tomada, ganho em dB, em segundos, {vel, acima, abaixo, de, pico}); no lugar da tomada, quatro números são uma queda()"""
    nome, ganho, em, o = (tuple(c) + (0, 0, {})[len(c) - 1:]) if len(c) < 4 else c
    x = abre(nome, o.get('vel', 1)) if isinstance(nome, str) else queda(*nome)
    if 'pico' in o:  # o mais forte cai nesta hora
        e = np.convolve(envelope(x), np.ones(12) / 12, 'same'); i = int(e.argmax() * 0.005 * SR) - int(o['pico'] * SR); x = x[i:] if i >= 0 else np.vstack([np.zeros((-i, 2)), x])
    elif 'de' in o:
        x = x[int(o['de'] * SR):]
    else:
        x = x[ataque(x, abaixo):]
    if 'acima' in o: x = filtra(x, 'highpass', o['acima'])
    if 'abaixo' in o: x = filtra(x, 'lowpass', o['abaixo'])
    x = x / np.abs(x).max() * 10 ** (ganho / 20); return np.vstack([np.zeros((int(em * SR), 2)), x])


def timbre(x, nome, muito):
    """aproxima o som do timbre pedido, sem mexer mais que `muito` dB em cada faixa"""
    n = len(x) + SR // 2; F = np.fft.rfft(x, n, axis=0); f = np.fft.rfftfreq(n, 1 / SR); P = (np.abs(F) ** 2).sum(1)
    tem = np.array([10 * np.log10(P[(f >= p) & (f < q)].sum() + 1e-12) for p, q in zip(CORTES, CORTES[1:])]); g = np.array(TIMBRES[nome], float) - tem; g -= np.median(g); g = np.clip(g, -muito, muito)
    return np.fft.irfft(F * 10 ** (np.interp(np.log(np.maximum(f, 1)), np.log(MEIOS), g) / 20)[:, None], n, axis=0)[:len(x)]


def sala(x, segundos, quanto, semente):
    """um resto de ar em volta, para a pancada não acabar num clique"""
    s = np.random.default_rng(semente); n = int(segundos * SR); t = np.arange(n) / SR; ir = filtra(s.standard_normal((n, 2)), 'bandpass', (120, 5200)) * np.exp(-t * 6.9 / segundos)[:, None]
    y = np.vstack([x, np.zeros((n, 2))]); m = np.stack([signal.fftconvolve(x[:, c], ir[:, c]) for c in (0, 1)], 1)[:len(y)]; y[:len(m)] += m * np.abs(x).max() / np.abs(m).max() * quanto; return y


def volume(x, janela=0.4):
    """a parte mais forte, na curva K da BS.1770"""
    s1 = np.array([[1.5308412300503478, -2.6509799951547297, 1.169079079921587, 1, -1.6636551132560204, 0.7125954280732254]]); s2 = np.array([[1, -2, 1, 1, -1.9891696736297957, 0.9891990357870394]])
    y = signal.sosfilt(s2, signal.sosfilt(s1, x, axis=0), axis=0) ** 2; n = min(int(janela * SR), len(y)); c = np.cumsum(np.vstack([np.zeros(2), y]), 0); return -0.691 + 10 * np.log10(((c[n:] - c[:-n]) / n).sum(1).max() + 1e-12)


def segura(x, teto=-1.0):
    """limitador que olha 3 ms à frente: tira só a ponta dos picos"""
    lim = 10 ** (teto / 20); n = int(0.003 * SR); g = np.minimum(1, lim / np.maximum(np.abs(x).max(1), 1e-9)); g = uniform_filter1d(minimum_filter1d(g, 2 * n + 1), n); a = np.exp(-1 / (0.06 * SR)); v = 1.0; s = np.empty_like(g)
    for i, q in enumerate(g): v = q if q < v else q + (v - q) * a; s[i] = v
    return np.clip(x * s[:, None], -lim, lim)


def laco(x, dura, emenda=0.8):
    """o fim emendado no começo, com a mesma força do começo ao fim"""
    i, n, f = int(0.4 * SR), int(dura * SR), int(emenda * SR); x = x[i:i + n + f]; n = len(x) - f
    e = np.convolve(envelope(x, 0.05), np.ones(10) / 10, 'same'); x = x * np.interp(np.arange(len(x)) / SR, np.arange(len(e)) * 0.05 + 0.025, (np.median(e) / e) ** 0.8)[:, None]
    y = x[:n].copy(); w = np.linspace(0, np.pi / 2, f)[:, None]; y[:f] = y[:f] * np.sin(w) + x[n:n + f] * np.cos(w); return y


def monta(r, semente):
    L = [camada(c, r.get('abaixo', 18)) for c in r['c']]; n = max(map(len, L)); x = np.zeros((n, 2))
    for y in L: x[:len(y)] += y
    if r.get('timbre'): x = timbre(x, r['timbre'], r.get('muito', 8))
    if r.get('laco'):
        x = laco(x, r['laco']); return x * min(10 ** ((r['volume'] - volume(x)) / 20), 10 ** (-1 / 20) / np.abs(x).max())
    x = np.tanh(x / np.abs(x).max() * r.get('satura', 1.3))
    if r.get('sala'): x = sala(x, r['sala'][0], r['sala'][1], semente)
    n = int(r['dura'] * SR); x = x[:n] if len(x) >= n else np.vstack([x, np.zeros((n - len(x), 2))]); f = int(r.get('some', r['dura'] * 0.4) * SR); x[-f:] *= (np.cos(np.linspace(0, np.pi, f)) * 0.5 + 0.5)[:, None]; a = int(r.get('entra', 0.0015) * SR); x[:a] *= np.linspace(0, 1, a)[:, None]
    j = r.get('janela', 0.4); escurece = lambda y: filtra(y, 'lowpass', r['escuro'], 2) if r.get('escuro') else y; certo = lambda y: [y := escurece(y)] and [y := segura(y * 10 ** ((r['volume'] - volume(y, j)) / 20)) for _ in range(3)][-1]
    y = certo(x)
    for aperta in (1.5, 2, 3, 4.5, 7) if r.get('denso') else ():  # pancada pontuda demais não chega no volume: adensa até ficar junto das outras
        if volume(y, j) > r['volume'] - 0.8: break
        y = certo(np.tanh(x / np.abs(x).max() * aperta))
    return y


ALTO = {'acima': 1800}  # só o fio da lâmina
R = {}


def varios(nome, base, listas):
    for i, c in enumerate(listas): R[f'{nome}_{i + 1}'] = dict(base, c=c)


# ---- a espada em chamas
varios('brasa_vento', dict(timbre='fogo', muito=6, dura=0.62, volume=-14.5, abaixo=24), [
    [('brasa_vento_05',), ('brasa_sopro2_05', -5)], [('brasa_vento_09',), ('brasa_corte2_12', -15, 0.05, ALTO)], [('brasa_vento_04',), ('brasa_sopro2_03', -3)], [('brasa_vento_07',), ('brasa_corte2_07', -16, 0.0, ALTO)], [('brasa_vento_05', 0, 0, {'vel': 0.88}), ('brasa_sopro2_06', -4, 0.03)], [('brasa_vento_09', 0, 0, {'vel': 1.1}), ('brasa_sopro2_04', -5)]])
varios('brasa_corte', dict(timbre='lamina', muito=7, dura=0.95, volume=-10), [
    [('brasa_corte_09',), ('brasa_corte2_12', -9, 0, ALTO), ('brasa_sopro2_03', -3, 0.05)], [('brasa_corte_08',), ('brasa_sopro2_05', -3, 0.04)], [('brasa_corte_07',), ('brasa_corte2_08', -10, 0, ALTO), ('brasa_sopro2_06', -4, 0.03)],
    [('brasa_corte_03',), ('brasa_corte2_07', -9, 0, ALTO), ('brasa_sopro2_03', -2, 0.06, {'vel': 0.9})], [('brasa_corte_02',), ('brasa_corte2_11', -9, 0, ALTO), ('brasa_sopro_01', -3, 0.04)], [('brasa_corte2_06',), ('brasa_sopro2_05', -2, 0.05, {'vel': 0.88})], [('brasa_corte_08', 0, 0, {'vel': 0.9}), ('brasa_corte2_12', -10, 0.01, {'acima': 1800, 'vel': 0.92}), ('brasa_sopro_05', -3, 0.04)]])
varios('brasa_forte', dict(timbre='fogo', muito=7, dura=1.9, volume=-6.5, some=1.0), [
    [('brasa_forte_05',), ('brasa_corte_08', -3), ('brasa_corte2_12', -11, 0, ALTO)], [('brasa_forte_04',), ('brasa_corte_07', -4), ('brasa_corte2_08', -12, 0, ALTO)], [('brasa_forte_06',), ('brasa_corte_03', -3), ('brasa_corte2_07', -11, 0, ALTO)], [('brasa_forte_03',), ('brasa_corte_09', -3), ('brasa_tiro_forte2_06', -6, 0.05)]])
varios('brasa_saca', dict(dura=1.1, volume=-12), [[('brasa_saca_03',), ('brasa_sopro2_03', 0, 0.22)], [('brasa_saca_01',), ('brasa_sopro2_06', 0, 0.2, {'vel': 0.9})]])
varios('brasa_aparada', dict(dura=0.6, volume=-11.5, timbre='aco', muito=4), [[('brasa_aparada_01',), ('brasa_sopro2_06', -10, 0.02)], [('brasa_aparada_04',), ('brasa_sopro2_05', -10, 0.02)], [('brasa_aparada_03',), ('brasa_sopro2_03', -10, 0.02)], [('brasa_aparada_05',), ('brasa_sopro2_04', -10, 0.02)]])
varios('brasa_risca', dict(dura=0.9, volume=-13), [[('brasa_risca_03',), ('brasa_corte2_07', -8, 0, ALTO)]])
varios('brasa_guarda', dict(dura=0.3, volume=-20, some=0.2), [[('brasa_guarda_03', 0, 0, {'pico': 0.012})]])
# ---- o fogo solto
varios('brasa_sopro', dict(timbre='fogo', muito=6, dura=0.55, volume=-14, abaixo=22), [[('brasa_sopro2_03',)], [('brasa_sopro2_05',)], [('brasa_sopro2_06',)], [('brasa_sopro2_04',)], [('brasa_sopro_01',)], [('brasa_sopro_05',)]])
varios('brasa_tiro', dict(timbre='fogo', muito=7, dura=0.7, volume=-12), [[('brasa_tiro_02',), ('brasa_sopro2_03', -5)], [('brasa_tiro_01',), ('brasa_sopro2_06', -4)], [('brasa_tiro_03',), ('brasa_sopro2_05', -4)], [('brasa_tiro_02', 0, 0, {'vel': 0.9}), ('brasa_sopro_05', -4)]])
varios('brasa_tiro_forte', dict(timbre='fogo', muito=8, dura=1.4, volume=-7.5, some=0.6), [[('brasa_tiro_forte2_04',), ('brasa_corte_08', -5)], [('brasa_tiro_forte2_02',), ('brasa_corte_03', -5), ('brasa_tiro_forte2_06', -5)]])
varios('brasa_explosao', dict(timbre='fogo', muito=7, dura=1.8, volume=-7, some=1.0), [[('brasa_explosao_03',), ('brasa_tiro_forte2_07', -7)], [('brasa_explosao_04',), ('brasa_sol2_03', -6)], [('brasa_explosao_05',), ('brasa_tiro_forte2_06', -7)], [('brasa_explosao_01',), ('brasa_sol2_02', -6)]])
varios('brasa_onda', dict(timbre='fogo', muito=8, dura=2.3, volume=-7.5, some=1.1), [[('brasa_onda_03',), ('brasa_sol2_07', -4, 0.05)], [('brasa_onda_02',), ('brasa_sol2_03', -4, 0.05)]])
varios('brasa_coluna', dict(timbre='fogo', muito=8, dura=1.9, volume=-7, some=0.9), [[('brasa_coluna_04',), ('brasa_tiro_forte2_01', -4)], [('brasa_coluna_01',), ('brasa_tiro_forte2_05', -4)], [('brasa_coluna_02',), ('brasa_tiro_forte2_07', -5)]])
varios('brasa_avanca', dict(timbre='fogo', muito=7, dura=1.5, volume=-7, some=0.8), [[('brasa_avanca_01',), ('brasa_vento_09', -3)], [('brasa_avanca_02',), ('brasa_tiro_forte2_01', -3)]])
# ---- as feras
varios('brasa_tigre', dict(timbre='urro', muito=5, dura=2.2, volume=-5.5, some=0.7), [[('brasa_tigre_07',), ('brasa_tiro_forte2_06', -9)], [('brasa_tigre_10',), ('brasa_tiro_forte2_05', -9)], [('brasa_tigre_08', 0, 0, {'vel': 0.94}), ('brasa_tiro_forte2_07', -9)]])
varios('brasa_morde', dict(timbre='urro', muito=5, dura=1.7, volume=-6, some=0.8), [[('brasa_morde_03',), ('brasa_explosao_03', -3, 0.12)], [('brasa_tigre_02', 0, 0, {'vel': 1.08}), ('brasa_morde_04', -4), ('brasa_explosao_04', -3, 0.14)]])
varios('brasa_dragao', dict(timbre='urro', muito=6, dura=3.0, volume=-5, some=0.9), [[('brasa_dragao_02',), ('brasa_sol2_07', -9)], [('brasa_dragao_05',), ('brasa_sol2_03', -9), ('brasa_dragao_06', -5, 0, {'vel': 0.85})]])
# ---- o Sol Carmesim e os Ultimates
varios('brasa_pulso', dict(dura=0.8, volume=-9.5), [[('brasa_pulso_03',), ('brasa_sopro2_04', -7, 0.02), ('punho_forte_02', -12, 0, {'abaixo': 300})]])
varios('brasa_olhos', dict(dura=1.1, volume=-11), [[('brasa_olhos_01',), ('brasa_sopro2_03', -1), ('brasa_risca_03', -12, 0.02, ALTO)]])
varios('brasa_carga', dict(timbre='fogo', muito=8, dura=0.85, volume=-12, some=0.2), [[('brasa_sobe_03', 0, 0, {'pico': 0.6}), ('brasa_corre2_04', -8)]])
varios('brasa_sobe', dict(timbre='fogo', muito=8, dura=1.75, volume=-8.5, some=0.3), [[('brasa_sobe_01', 0, 0, {'pico': 1.3}), ('brasa_corre2_04', -7)]])
varios('brasa_sol', dict(timbre='enorme', muito=8, dura=4.2, volume=-4.5, some=2.0), [[('brasa_sol2_04',), ('brasa_sol_03', -3), ('brasa_sol2_01', -4, 0.1), ('brasa_corte_08', -5)]])
varios('brasa_final', dict(timbre='enorme', muito=8, dura=5.0, volume=-4, some=2.5), [[('brasa_final2_01',), ('brasa_final_02', -3), ('brasa_sol2_02', -3)], [('brasa_final2_08',), ('brasa_final_01', -4), ('brasa_sol2_04', -4)]])
# ---- o que segue enquanto dura
R['brasa_giro_laco'] = dict(c=[('brasa_giro_02', 0, 0, {'de': 0}), ('brasa_corre2_05', -6, 0, {'de': 0})], timbre='fogo', muito=8, laco=4.0, volume=-11)
R['brasa_corre_laco'] = dict(c=[('brasa_corre2_04', 0, 0, {'de': 0}), ('brasa_corre2_07', -2, 0, {'de': 0})], timbre='fogo', muito=8, laco=3.6, volume=-13)
R['brasa_aura_laco'] = dict(c=[('brasa_corre2_08', 0, 0, {'de': 0}), ('brasa_incendio_04', -5, 0, {'de': 0})], timbre='fogo', muito=6, laco=3.8, volume=-15.5)
R['brasa_incendio_laco'] = dict(c=[('brasa_incendio_01', 0, 0, {'de': 0}), ('brasa_incendio_03', -3, 0, {'de': 0, 'vel': 0.9})], timbre='fogo', muito=6, laco=6.6, volume=-14)
# ---- os socos: o corpo de um soco de verdade, abafado; o "pow", uma nota que cai; e o peso de uma terceira tomada. Nenhuma trinca se repete
CORPO = ['16', '09', '33', '20', '12', '19', '18', '15', '06', '04', '08', '23', '27', '11', '14', '24', '28', '35', '25', '02', '30', '2_22', '2_17', '2_20']
PESO = ['22', '06', '12', '25', '09', '16', '24', '05', '15', '02', '23', '11', '21', '13']
MASSA = ['_05', '_03', '_02', '2_09', '_08', '2_11', '_10', '2_07']  # a textura da pancada: sem ela a nota fica limpa e soa como bumbo
JEITOS = [  # quatro jeitos de bater, um atrás do outro. vel e abafa: do corpo; nota: de, até, em quanto tempo cai e some; poe: ganho da nota e do peso
    dict(r=dict(timbre='fofo', dura=0.42, some=0.24, sala=(0.26, 0.11), escuro=9000), vel=0.80, abafa=3800, nota=(165, 82, 0.030, 0.075), poe=(-15, -9)),
    dict(r=dict(timbre='pow', dura=0.46, some=0.26, sala=(0.30, 0.13), escuro=11000), vel=0.88, abafa=5200, nota=(235, 98, 0.036, 0.085), poe=(-12, -12)),
    dict(r=dict(timbre='fundo', dura=0.52, some=0.32, sala=(0.32, 0.10), escuro=8500), vel=0.72, abafa=3400, nota=(135, 58, 0.045, 0.110), poe=(-15, -8)),
    dict(r=dict(timbre='oco', dura=0.44, some=0.26, sala=(0.28, 0.13), escuro=8500), vel=0.76, abafa=3800, nota=(210, 118, 0.022, 0.070), poe=(-14, -10))]
for i, c in enumerate(CORPO):
    j = JEITOS[i % 4]; k = (1, 0.90, 1.10, 0.95, 1.05, 0.86)[i // 4]; de, ate, cai, some = j['nota']; f = MASSA[i * 3 % 8]
    R['punho_%d' % (i + 1)] = dict(j['r'], muito=14, volume=-6.5, janela=0.05, denso=True, satura=1.8, abaixo=16, entra=0.003, c=[
        (('punho' if '_' in c else 'punho_') + c, 0, 0, dict(vel=j['vel'] * k, abaixo=j['abafa'])), ((de * k, ate * k, cai / k, some / k), j['poe'][0], 0.002), ('grave_' + PESO[i * 5 % 14], j['poe'][1], 0.0, dict(vel=(1, 1.15, 0.9)[i % 3], abaixo=900)), ('punho_forte' + f, -3, (0.0, 0.012, 0.005, 0.020)[(i + i // 4) % 4], dict(vel=(0.92, 1.05, 0.84)[i // 4 % 3], abaixo=6500))])
FORTE = ['_05', '_03', '_02', '2_09', '_08', '2_11', '_10', '2_07', '_06', '_01', '_11', '2_05']; GRAVAO = ['02', '07', '03', '11', '08', '13', '06', '15', '09']
for i, c in enumerate(FORTE):
    k = (1, 0.88, 1.12, 0.94)[i % 4]
    R['punho_forte_%d' % (i + 1)] = dict(timbre=('gigante', 'pow', 'fundo')[i % 3], dura=0.95, some=0.6, sala=(0.40, 0.09), escuro=8000, muito=14, volume=-3.5, janela=0.05, denso=True, satura=2.4, abaixo=16, entra=0.003, c=[
        ('punho_forte' + c, 0, 0, dict(vel=0.8 * k, abaixo=5500)), ((250 * k, 62 * k, 0.050, 0.16), -8, 0.002), ('gravao_' + GRAVAO[i * 2 % 9], -6, 0.0, dict(vel=(1, 1.1)[i % 2], abaixo=700)), ('punho_' + CORPO[i], -4, 0.004, dict(vel=0.72, abaixo=3500))])


if __name__ == '__main__':
    if sys.argv[1:] == ['--usadas']:
        print(' '.join(sorted({c[0] for r in R.values() for c in r['c'] if isinstance(c[0], str)}))); sys.exit()
    for k, (nome, r) in enumerate(R.items()):
        if sys.argv[1:] and not nome.startswith(tuple(sys.argv[1:])): continue
        x = monta(r, k)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-i', '-', '-c:a', 'libvorbis', '-q:a', '6', os.path.join(SONS, nome + '.ogg')], input=x.astype(np.float32).tobytes(), check=True)
        print(f'{nome:22s} {len(x) / SR:5.2f} s {volume(x):6.1f} LUFS  {volume(x, 0.05):6.1f} em 50 ms  pico {20 * np.log10(np.abs(x).max()):5.1f}', flush=True)

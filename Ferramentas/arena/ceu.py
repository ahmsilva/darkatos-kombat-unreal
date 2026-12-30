"""Fonte/Arena/T_Ceu_HDR.exr: as nuvens do céu HDRI original, com a luz de verdade (números quebrados, sem corte no branco).
Uso: python Ferramentas/arena/ceu.py kloofendal_48d_partly_cloudy_puresky_4k.hdr   (Poly Haven, CC0; precisa de numpy e scipy)
Depois: python Ferramentas/importar.py ceu, pelo editor (LEIAME)

A foto tem o sol a 48 graus e o jogo tem o sol baixo. Por isso o azul do céu não vem daqui: ele é calculado em Ferramentas/materiais/ceu.hlsl, pela altura do sol. Daqui saem só as nuvens:
vermelho = quanta luz a nuvem devolve ali (1 = o meio-tom das nuvens em volta), verde = quanto a nuvem tampa o céu, azul = véu fino, que só clareia. O clarão do sol da foto sai."""
import struct
import sys
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter

LINHAS = 1060  # do alto até pouco abaixo do horizonte
SOL = (0.5950, 47.9)  # onde o sol está na foto: fração da largura e graus de altura


def ler_hdr(arquivo):
    """Radiance RGBE com linhas comprimidas"""
    b = Path(arquivo).read_bytes()
    i = b.index(b'\n\n') + 2
    k = b.index(b'\n', i)
    dim = b[i:k].split()
    alt, larg, p = int(dim[1]), int(dim[3]), k + 1
    a = np.frombuffer(b, np.uint8)
    out = np.zeros((alt, 4, larg), np.uint8)
    for y in range(alt):
        if a[p] != 2 or a[p + 1] != 2:
            raise SystemExit('não conheço este jeito de gravar o .hdr')
        p += 4
        for c in range(4):
            x = 0
            while x < larg:
                n = int(a[p])
                p += 1
                if n > 128:
                    n -= 128
                    out[y, c, x:x + n] = a[p]
                    p += 1
                else:
                    out[y, c, x:x + n] = a[p:p + n]
                    p += n
                x += n
    e = out[:, 3].astype(np.float32)
    return (out[:, :3] * np.where(e > 0, np.exp2(e - 136), 0)[:, None]).transpose(0, 2, 1).astype(np.float32)


def gravar_exr(arquivo, rgb):
    """OpenEXR de meia precisão, sem compressão"""
    alt, larg, _ = rgb.shape
    def atributo(nome, tipo, dados):
        return nome.encode() + b'\0' + tipo.encode() + b'\0' + struct.pack('<i', len(dados)) + dados
    canais = b''.join(c.encode() + b'\0' + struct.pack('<iiii', 1, 0, 1, 1) for c in 'BGR') + b'\0'
    caixa = struct.pack('<iiii', 0, 0, larg - 1, alt - 1)
    topo = struct.pack('<ii', 20000630, 2) + atributo('channels', 'chlist', canais) + atributo('compression', 'compression', b'\0') + atributo('dataWindow', 'box2i', caixa) + atributo('displayWindow', 'box2i', caixa) \
        + atributo('lineOrder', 'lineOrder', b'\0') + atributo('pixelAspectRatio', 'float', struct.pack('<f', 1)) + atributo('screenWindowCenter', 'v2f', struct.pack('<ff', 0, 0)) + atributo('screenWindowWidth', 'float', struct.pack('<f', 1)) + b'\0'
    linha = larg * 6
    comeco = len(topo) + alt * 8
    meia = rgb.astype(np.float16)[:, :, ::-1].transpose(0, 2, 1)
    with open(arquivo, 'wb') as f:
        f.write(topo + b''.join(struct.pack('<Q', comeco + y * (linha + 8)) for y in range(alt)))
        for y in range(alt):
            f.write(struct.pack('<ii', y, linha) + meia[y].tobytes())


def sv(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def nuvens(h):
    h = h[:LINHAS]
    alt, larg = h.shape[:2]
    el = np.radians(90 - 180 * (np.arange(alt) + 0.5) / 2048)[:, None]
    az = (((np.arange(larg) + 0.5) / larg - SOL[0]) * 2 * np.pi)[None]
    y, s = np.sin(el) * np.ones_like(az), np.radians(SOL[1])
    sol = np.clip(y * np.sin(s) + np.cos(el) * np.cos(az) * np.cos(s), 0, 1)
    luz, cinza = h @ np.array([0.2126, 0.7152, 0.0722]), h[..., 0] / np.maximum(h[..., 2], 1e-6)  # céu limpo é azul; nuvem é cinza
    limpo = gaussian_filter(np.percentile(cinza, 12, axis=1), 12)[:, None]
    tampa = sv(limpo + 0.07, np.maximum(limpo + 0.16, 0.74 + 0.04 * sv(0.35, 0.0, y)), cinza) * sv(0.015, 0.09, y)
    veu = sv(limpo + 0.015, limpo + 0.11, cinza) * sv(0.03, 0.12, y)
    # em volta do sol da foto a imagem é só clarão: ali a nuvem se desfaz em fiapos
    sorte = np.random.default_rng(7)
    fiapo = sum(p * (lambda r: (r - r.mean()) / r.std())(gaussian_filter(sorte.standard_normal((alt, larg)), (g * 0.7, g), mode=('nearest', 'wrap'))) for g, p in ((34, 0.5), (14, 0.3), (6, 0.2)))
    longe = sv(0.0, 1.0, (np.degrees(np.arccos(sol)) - 5.0) / 8.0 + fiapo * 0.28)
    tampa, veu = tampa * longe, veu * longe
    luz = luz / (1 + 0.9 * sol ** 8 + 5 * sol ** 60 + 30 * sol ** 700)
    peso = np.where((tampa > 0.6) & (longe > 0.95), 1.0, 1e-5)
    meio = gaussian_filter(luz * peso, (44, 140), mode=('nearest', 'wrap')) / gaussian_filter(peso, (44, 140), mode=('nearest', 'wrap'))
    return np.stack([np.clip(luz / meio, 0, 6), tampa, veu], -1).astype(np.float32)


def suaviza(n):
    """tira o grão da foto e a beira escura das nuvens, sem borrar o desenho delas. Vale uma vez só: rodar de novo por cima borra"""
    def g(x, s):
        return gaussian_filter(x, s, mode=('nearest', 'wrap'), truncate=3)
    r, tampa, veu = n[..., 0], n[..., 1], n[..., 2]
    alt, larg = tampa.shape
    el = np.radians(90 - 180 * (np.arange(alt) + 0.5) / 2048)[:, None]
    az = (((np.arange(larg) + 0.5) / larg - SOL[0]) * 2 * np.pi)[None]
    s = np.radians(SOL[1])
    perto = 1 - sv(14, 34, np.degrees(np.arccos(np.clip(np.sin(el) * np.sin(s) + np.cos(el) * np.cos(az) * np.cos(s), -1, 1))))  # em volta do sol da foto a luz estourou: ali só vale a média
    # na beira a foto mistura a nuvem com o azul do céu, e ela sai escura: a luz da beira passa a ser a do miolo ali perto
    peso = sv(0.80, 1.0, g(tampa, 2.0)) + 1e-5
    fino, medio, largo = (g(r * peso, q) / g(peso, q) for q in (1.0, 6, 22))
    luz = medio + (fino - medio) * sv(0.86, 1.0, g(tampa, 4))
    luz = luz + (largo - luz) * perto
    macia = g(tampa, 1.8)
    macia = macia + (g(tampa, 0.7) - macia) * 0.45 * sv(0.4, 0.9, g(tampa, 3))
    macia = sv(0.18, 0.98, macia) * sv(0.04, 0.2, g(tampa, 9))  # migalha solta some
    return np.stack([luz, macia, np.clip(g(veu, 42) * 0.75 + g(macia, 16) * 0.25, 0, 1)], -1).astype(np.float32)


if __name__ == '__main__':
    n = suaviza(nuvens(ler_hdr(sys.argv[1])))
    para = Path(__file__).resolve().parents[2] / 'Fonte' / 'Arena' / 'T_Ceu_HDR.exr'
    gravar_exr(para, n)
    print(para, n.shape, 'luz', n[..., 0].min(), n[..., 0].max(), 'tampa', n[..., 1].mean())

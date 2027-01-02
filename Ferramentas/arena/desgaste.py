"""Fonte/Arena/T_Dano_<Quem>.png: onde a roupa de cada lutador rasga, por onde o sangue corre e onde a sujeira pega.
Uso: python Ferramentas/arena/desgaste.py [Boris Dedos Soberano Raff Lendario Marcao Mario Roveda Lee]   (precisa de numpy, scipy e pillow). A do Lee serve também ao Lee6 e ao Lee8, que têm a mesma malha: as feridas ficam no lugar quando ele abre um portão

Nada aqui é mancha sorteada: cada rasgo e cada corte tem lugar, rumo e hora escolhidos em FERIDAS, no corpo daquele modelo, e a conta é feita em 3D sobre a malha. Por isso a emenda da imagem não aparece, o pano abre no sentido do puxão e o sangue desce.
Quem desenha é Ferramentas/materiais/desgaste.hlsl:
vermelho = rasgo e verde = sangue: a hora em que o ponto abre. Hora h (0 = vida cheia, 1 = sem vida) fica gravada como 1 - h / 1,25; o ponto abre quando o dano passa dela, e assim o mesmo rasgo nasce num talho e vai alargando
azul = o quanto ali pega terra (joelho, cotovelo, ombro, costas), sem sangue nem ferida
transparência = o que aparece por baixo do rasgo: 1 = pele, 0,5 = pele na sombra de um pano largo, 0,01 = a outra roupa (nunca zero: a Unreal apaga a cor de ponto transparente)"""
import io
import json
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

RAIZ = Path(__file__).resolve().parents[2]
TETO = 1.25


def R(x, z, lado, rumo, comp, larg, hora, sangra=False, fundo=0.0):
    """rasgo: x = esquerda do lutador, z = altura (cm); lado 'f' ou 't'; rumo em graus na vista dele de frente; comp e larg = meio tamanho com a vida no fim; fundo: 0 = pele, 0,5 = pele na sombra, 1 = a outra roupa"""
    return dict(x=x, z=z, lado=lado, rumo=rumo, comp=comp, larg=larg, hora=hora, sangra=sangra, fundo=fundo)


def C(x, z, lado, rumo, comp, hora, escorre=3.0, larg=0.16):
    """corte na pele; escorre = até onde o sangue desce (cm)"""
    return dict(x=x, z=z, lado=lado, rumo=rumo, comp=comp, larg=larg, hora=hora, escorre=escorre)


SOLA = 'roupa que não rasga'
FERIDAS = {
    'Boris': dict(rasgos=[
        R(8, 127, 'f', -38, 9, 2.0, .30, True), R(-12, 113, 'f', 24, 7, 1.7, .54), R(-21, 131, 'f', 62, 6, 1.8, .42, True), R(23, 126, 'f', -48, 5, 1.5, .68),
        R(6, 127, 't', 40, 12, 2.3, .46, True), R(-9, 113, 't', -28, 8, 1.8, .72),
        R(-12, 64, 'f', 84, 13, 2.3, .38, fundo=1), R(15, 72, 'f', 97, 11, 2.0, .62, fundo=1), R(7, 66, 't', 87, 15, 2.4, .50, fundo=1), R(-11, 78, 't', 74, 9, 1.8, .76, fundo=1), R(9, 41, 'f', 14, 5, 1.7, .45, True, .4), R(-10, 39, 'f', -18, 5, 1.6, .66, True, .4)],
        cortes=[C(5.0, 168.0, 'f', 62, 1.0, .34, 3.4, .10), C(-4.9, 162.3, 'f', -24, 1.3, .26, 1.2, .07), C(1.9, 159.0, 'f', 80, .30, .42, 3.6, .10), C(-.9, 161.0, 'f', 90, .22, .60, 1.7, .10), C(1.2, 143, 'f', -35, 3.2, .58, 5), C(30, 115, 'f', -58, 3.5, .50, 4), C(-31, 113, 'f', 48, 3.0, .70, 4)],
        olhos=[(-3.86, 165.35), (2.70, 165.30)], baixo='pano'),
    'Dedos': dict(rasgos=[
        R(-13, 121, 'f', 30, 8, 1.7, .34, True), R(12, 112, 'f', -32, 7, 1.6, .56), R(20, 137, 'f', -50, 6, 1.7, .44, True), R(-27, 122, 'f', 48, 6, 1.5, .62), R(10, 72, 'f', -22, 7, 1.8, .48, True), R(-11, 63, 'f', 18, 6, 1.7, .36, True), R(-12, 44, 'f', 70, 6, 1.4, .74),
        R(-8, 128, 't', -42, 13, 2.2, .42, True), R(10, 113, 't', 32, 8, 1.7, .68), R(11, 66, 't', 14, 7, 1.7, .58), R(28, 121, 't', -45, 5, 1.4, .78)],
        cortes=[C(5.2, 167.4, 'f', 66, .9, .32, 3.2, .10), C(-5.0, 161.9, 'f', -22, 1.4, .24, 1.2, .07), C(2.4, 157.4, 'f', 80, .30, .44, 3.4, .10), C(1.1, 160.6, 'f', 90, .22, .60, 1.4, .10), C(3.4, 170.3, 'f', -18, 1.2, .70, 4.5, .09)],
        olhos=[(-3.2, 164.8), (3.7, 164.8)], baixo='pele', fora=[('f', -13.5, 13.5, 117, 144), ('ft', -40, 40, 96, 104.5)]),
    'Soberano': dict(rasgos=[
        R(-13, 113, 'f', 22, 6, 1.7, .36, True), R(13, 114, 'f', -26, 5, 1.6, .58), R(25, 135, 'f', -58, 6, 1.7, .46, True), R(-27, 121, 'f', 48, 6, 1.5, .62), R(11, 68, 'f', -22, 7, 1.8, .50, True), R(-12, 60, 'f', 18, 6, 1.7, .40, True),
        R(8, 124, 't', 38, 10, 1.9, .52, True), R(-11, 66, 't', -14, 7, 1.7, .64), R(28, 120, 't', -45, 5, 1.4, .78)],
        cortes=[], olhos=[], baixo='pele', fora=[('f', -16, 16, 121, 147), ('ft', -40, 40, 96, 106.5)]),
    'Raff': dict(rasgos=[
        R(-13, 82, 'f', 80, 10, 2.0, .40, fundo=1), R(14, 74, 'f', 100, 9, 1.8, .64, fundo=1), R(8, 76, 't', 84, 12, 2.1, .52, fundo=1), R(-12, 82, 't', 98, 8, 1.7, .74, fundo=1), R(17, 53, 'f', 28, 7, 1.9, .36, True, .5), R(-17, 47, 'f', -24, 7, 1.9, .56, True, .5), R(15, 55, 't', -20, 7, 1.7, .68, fundo=.5)],
        cortes=[C(9, 133, 'f', -42, 7.5, .28, 7, .20), C(-8, 117, 'f', 28, 5.0, .46, 6, .18), C(-19, 137, 'f', 58, 4.0, .38, 5, .16), C(5, 108, 'f', -20, 3.5, .66, 4), C(27, 125, 'f', -50, 4.0, .54, 5), C(-28, 123, 'f', 46, 3.4, .72, 5), C(-7, 130, 't', -40, 9.0, .40, 8, .20), C(9, 116, 't', 34, 6.0, .60, 6, .18),
                C(5.4, 166.6, 'f', 60, 1.0, .32, 2.2, .10), C(-5.2, 159.2, 'f', -24, 1.2, .50, 1.4, .08), C(1.8, 156.2, 'f', 80, .3, .44, 2.6, .10), C(-.8, 158.4, 'f', 90, .22, .62, 1.4, .10)],
        olhos=[(-3.8, 162.7), (3.7, 162.7)], baixo='pano'),
    'Lendario': dict(rasgos=[
        R(-20, 80, 'f', 70, 8, 1.7, .46, fundo=1), R(18, 84, 'f', 110, 8, 1.6, .66, fundo=1), R(9, 80, 't', 84, 11, 1.9, .54, fundo=1), R(-13, 86, 't', 98, 8, 1.6, .76, fundo=1), R(22, 58, 'f', 28, 6, 1.7, .40, True, .5), R(-22, 54, 'f', -24, 6, 1.7, .60, True, .5), R(20, 58, 't', -20, 6, 1.5, .70, fundo=.5)],
        cortes=[C(11, 131, 'f', -42, 7.5, .30, 7, .20), C(-9, 117, 'f', 28, 5.0, .48, 6, .18), C(-24, 135, 'f', 58, 4.0, .40, 5, .16), C(6, 111, 'f', -20, 3.5, .68, 4), C(34, 123, 'f', -50, 4.0, .56, 5), C(-35, 121, 'f', 46, 3.4, .74, 5), C(-8, 130, 't', -40, 9.0, .42, 8, .20), C(10, 118, 't', 34, 6.0, .62, 6, .18),
                C(4.6, 161.8, 'f', 60, .8, .36, 2.0, .09), C(-4.4, 156.6, 'f', -24, 1.1, .54, 1.4, .08), C(1.4, 152.0, 'f', 80, .3, .48, 2.2, .09)],
        olhos=[(-3.55, 159.0), (3.35, 159.0)], baixo='pano'),
    'Marcao': dict(rasgos=[
        R(25, 124, 'f', -48, 6, 1.6, .36, True), R(-27, 121, 'f', 46, 6, 1.5, .54, True), R(10, 72, 'f', -20, 7, 1.8, .44, True), R(-11, 61, 'f', 20, 7, 1.8, .32, True), R(12, 50, 'f', 66, 5, 1.4, .72), R(11, 66, 't', 14, 7, 1.7, .56), R(-12, 52, 't', -30, 6, 1.5, .70), R(-26, 122, 't', -45, 5, 1.4, .64),
        R(-8, 131, 'f', 52, 7, .8, .40, fundo=1), R(9, 126, 'f', -28, 6, .7, .66, fundo=1), R(6, 130, 't', 38, 9, .9, .50, fundo=1), R(-10, 122, 't', -52, 6, .7, .74, fundo=1)],
        cortes=[C(5.6, 165.4, 'f', 62, .9, .32, 3.2, .10), C(-5.0, 159.6, 'f', -24, 1.3, .24, 1.2, .07), C(1.9, 155.8, 'f', 80, .3, .44, 3.2, .10), C(-.8, 158.2, 'f', 90, .22, .60, 1.7, .10)],
        olhos=[(-4.2, 162.5), (2.8, 162.6)], baixo='pano'),
    'Roveda': dict(rasgos=[
        R(25, 124, 'f', -50, 6, 1.6, .34, True), R(-27, 122, 'f', 48, 6, 1.5, .52, True), R(-11, 63, 'f', 22, 7, 1.8, .42, True), R(7, 58, 'f', -28, 6, 1.7, .60), R(-3, 97, 'f', 30, 6, 1.5, .70, fundo=.45),
        R(28, 121, 't', -46, 6, 1.5, .48, True), R(-25, 125, 't', 44, 6, 1.5, .66), R(-11, 60, 't', -18, 7, 1.7, .56), R(12, 56, 't', 20, 6, 1.6, .74), R(7, 124, 't', 40, 11, 2.0, .46, fundo=1), R(-8, 110, 't', -30, 7, 1.6, .72, fundo=1)],
        cortes=[C(5.1, 167.6, 'f', 58, .9, .34, 3.0, .10), C(-4.9, 162.0, 'f', -24, 1.4, .26, 1.2, .07), C(1.9, 158.0, 'f', 80, .3, .44, 3.0, .10), C(-.8, 160.5, 'f', 90, .22, .60, 1.6, .10), C(-2.8, 169.0, 'f', 16, 1.1, .72, 1.6, .09)],
        olhos=[(-2.95, 164.85), (3.42, 164.85)], baixo='pele'),
    'Mario': dict(rasgos=[
        R(-10, 125, 'f', 34, 8, 1.8, .32, True), R(12, 116, 'f', -36, 7, 1.6, .54), R(21, 134, 'f', -52, 6, 1.6, .44, True), R(-29, 120, 'f', 50, 6, 1.5, .64), R(14, 62, 'f', 66, 8, 2.0, .48, fundo=.45), R(-15, 52, 'f', -26, 7, 2.0, .38, True, .45),
        R(8, 126, 't', 40, 12, 2.2, .46, True), R(-9, 113, 't', -30, 7, 1.6, .70), R(13, 60, 't', 20, 8, 1.9, .60, fundo=.45)],
        cortes=[C(5.4, 166.6, 'f', 58, .9, .34, 3.0, .10), C(-5.3, 161.2, 'f', -24, 1.4, .26, 1.2, .07), C(1.8, 156.8, 'f', 80, .3, .44, 3.0, .10), C(-.9, 159.2, 'f', 90, .22, .60, 1.6, .10), C(2.6, 168.6, 'f', -16, 1.2, .72, 1.6, .09)],
        olhos=[(-3.99, 163.89), (2.73, 163.89)], baixo='pele'),
    'Lee': dict(rasgos=[
        R(24, 125, 'f', -46, 6, 1.6, .36, True), R(-25, 124, 'f', 46, 6, 1.5, .56), R(10, 72, 'f', -22, 7, 1.8, .46, True), R(-11, 56, 'f', 20, 7, 1.8, .34, True), R(12, 50, 'f', 60, 5, 1.4, .72), R(-11, 118, 'f', 60, 6, 1.4, .50, fundo=1),
        R(7, 124, 't', 40, 11, 2.0, .44, fundo=1), R(-9, 112, 't', -30, 7, 1.6, .68, fundo=1), R(-11, 64, 't', -16, 7, 1.7, .60)],
        cortes=[C(5.6, 166.2, 'f', 66, .9, .34, 2.4, .10), C(-5.6, 159.6, 'f', -24, 1.4, .24, 1.4, .07), C(2.2, 155.2, 'f', 80, .3, .44, 2.8, .10), C(-.9, 158.0, 'f', 90, .22, .60, 1.9, .10)],
        olhos=[(-4.3, 163.1), (4.4, 163.1)], baixo='pano'),
}
# onde o corpo encosta no chão quando cai, se apoia ou se defende: x (os dois lados), z, lado, raio x, raio z, força
APOIOS = [(11, 50, 'f', 9, 9, 1.0), (12, 33, 'f', 8, 12, .55), (29, 119, 't', 8, 9, .9), (19, 139, 'ft', 9, 8, .6), (9, 128, 't', 13, 13, .7), (9, 90, 't', 12, 10, .65), (36, 107, 'ft', 9, 10, .5), (12, 12, 'ft', 14, 16, .8), (10, 104, 'f', 12, 8, .25)]


def ler_glb(arquivo):
    b = Path(arquivo).read_bytes()
    n = struct.unpack('<I', b[12:16])[0]
    j, d = json.loads(b[20:20 + n]), b[28 + n:]
    tipo = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
    def le(i):
        a = j['accessors'][i]
        v = j['bufferViews'][a['bufferView']]
        k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        t = np.dtype(tipo[a['componentType']])
        o, passo = v.get('byteOffset', 0) + a.get('byteOffset', 0), v.get('byteStride') or k * t.itemsize
        cru = np.lib.stride_tricks.as_strided(np.frombuffer(d, np.uint8, offset=o), (a['count'], k * t.itemsize), (passo, 1))
        return np.frombuffer(cru.tobytes(), t).reshape(a['count'], k)
    pecas = [p for p in j['meshes'][0]['primitives'] if p['material'] == j['meshes'][0]['primitives'][0]['material']]  # a malha grande vem partida em mais de uma peça do mesmo material
    p = pecas[0]
    cor = j['textures'][j['materials'][p['material']]['pbrMetallicRoughness']['baseColorTexture']['index']]['source']  # a ordem das imagens muda de um modelo para outro
    v = j['bufferViews'][j['images'][cor]['bufferView']]
    foto = Image.open(io.BytesIO(d[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']])).convert('RGB')
    P, N, U = (np.concatenate([le(q['attributes'][a]) for q in pecas]) for a in ('POSITION', 'NORMAL', 'TEXCOORD_0'))
    antes = np.cumsum([0] + [len(le(q['attributes']['POSITION'])) for q in pecas])
    I = np.concatenate([le(q['indices']).reshape(-1, 3).astype(np.int64) + o for q, o in zip(pecas, antes)])
    return P[:, [0, 2, 1]] * 100, N[:, [0, 2, 1]], U, I, foto  # x esquerda, y frente, z cima, como Antes nos materiais


def metal_do_modelo(quem):
    """o canal azul do ORM: o que é metal"""
    b = (RAIZ / 'Fonte' / 'Modelos' / f'SK_{quem}.glb').read_bytes()
    n = struct.unpack('<I', b[12:16])[0]
    j, d = json.loads(b[20:20 + n]), b[28 + n:]
    v = j['bufferViews'][j['images'][j['textures'][j['materials'][j['meshes'][0]['primitives'][0]['material']]['pbrMetallicRoughness']['metallicRoughnessTexture']['index']]['source']]['bufferView']]
    return Image.open(io.BytesIO(d[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']])).convert('RGB').split()[2]


def espalhar(P, N, U, I, lado):
    """para cada ponto da imagem coberto pela malha: qual é, onde fica no corpo e para onde olha"""
    A = U[I] * lado - 0.5
    lo, hi = np.floor(A.min(1)).astype(int), np.ceil(A.max(1)).astype(int)
    tam = (hi - lo).max(1) + 1
    qual, pos, nor = [], [], []
    d1, d2 = A[:, 1] - A[:, 0], A[:, 2] - A[:, 0]
    area = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]
    antes = 0
    for s in (4, 8, 12, 16, 24, 32, 48, 64, 96, 128, 256, 512, 1024, 4096):
        T = np.nonzero((tam > antes) & (tam <= s) & (np.abs(area) > 1e-9))[0]
        antes = s
        gy, gx = np.mgrid[0:s, 0:s]
        for t in np.array_split(T, max(1, len(T) * s * s // 4_000_000)):
            if not len(t):
                continue
            x, y = lo[t, 0, None, None] + gx, lo[t, 1, None, None] + gy
            px, py = x - A[t, 0, 0, None, None], y - A[t, 0, 1, None, None]
            b = (px * d2[t, 1, None, None] - py * d2[t, 0, None, None]) / area[t, None, None]
            c = (py * d1[t, 0, None, None] - px * d1[t, 1, None, None]) / area[t, None, None]
            k = (b >= -0.02) & (c >= -0.02) & (b + c <= 1.02) & (x >= 0) & (y >= 0) & (x < lado) & (y < lado)
            i = np.nonzero(k)[0]
            w = np.stack([1 - b[k] - c[k], b[k], c[k]], 1)[..., None]
            qual.append((y[k] * lado + x[k]).astype(np.int32))
            pos.append((P[I[t[i]]] * w).sum(1).astype(np.float32))
            nor.append((N[I[t[i]]] * w).sum(1).astype(np.float32))
    qual, pos, nor = np.concatenate(qual), np.concatenate(pos), np.concatenate(nor)
    qual, primeiro = np.unique(qual, return_index=True)
    nor = nor[primeiro]
    return qual, pos[primeiro], nor / np.maximum(np.linalg.norm(nor, axis=1, keepdims=True), 1e-6)


def sv(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


class Ruido:
    """ruído liso em uma, duas ou três dimensões"""
    def __init__(self, semente):
        self.t = np.random.default_rng(semente).random(4096).astype(np.float32)
    def __call__(self, *x):
        soma = 0
        base, f = [np.floor(v).astype(np.int64) for v in x], [v - np.floor(v) for v in x]
        f = [v * v * (3 - 2 * v) for v in f]
        for m in range(1 << len(x)):
            h, w = 0, 1
            for d in range(len(x)):
                u = (m >> d) & 1
                h = h * 131 + (base[d] + u) * (57 + 74 * d)
                w = w * (f[d] if u else 1 - f[d])
            soma = soma + self.t[(h ^ (h >> 7)) & 4095] * w
        return soma


def tipos(cor, pos, quem):
    """pelo tom e pela altura: pele, cabelo, metal ou couro que não rasga"""
    r, g, b = cor.T
    maior, menor = cor.max(1), cor.min(1)
    viva = (maior - menor) / np.maximum(maior, 1e-3)
    z = pos[:, 2]
    pele = (r > g) & (g > b * 0.98) & (r / np.maximum(g, 1e-3) > 1.10) & (viva > 0.16) & (viva < 0.72) & (r > 0.28)
    ouro = (r > g) & (g > b * 1.5) & (viva > 0.5) & (r / np.maximum(g, 1e-3) < 1.7)
    return pele, ouro


def local(pos, nor, f, raio):
    """os pontos perto da ferida, no plano da pele: ao longo e através"""
    s = 1 if f['lado'] == 'f' else -1
    perto = (np.abs(pos[:, 0] - f['x']) < 1.6) & (np.abs(pos[:, 2] - f['z']) < 1.6) & (nor[:, 1] * s > 0.12)
    if not perto.any():
        return None
    q = np.nonzero(perto)[0]
    c = q[np.argmax(pos[q, 1] * s - 0.6 * np.hypot(pos[q, 0] - f['x'], pos[q, 2] - f['z']))]
    n = nor[c]
    a = np.radians(f['rumo'])
    t = np.array([np.cos(a), 0, np.sin(a)])
    t = t - n * (t @ n)
    t /= np.linalg.norm(t)
    b = np.cross(n, t)
    d = pos - pos[c]
    i = np.nonzero((np.abs(d) < raio).all(1))[0]
    i = i[(nor[i] @ n > 0.05) & (np.abs(d[i] @ n) < 0.55 * raio)]
    return i, d[i] @ t, d[i] @ b, pos[c], s


def fazer(quem):
    ficha = FERIDAS[quem]
    lado = 2048 if quem.startswith('Lee') else 4096
    P, N, U, I, foto = ler_glb(RAIZ / 'Fonte' / 'Modelos' / f'SK_{quem}.glb')
    qual, pos, nor = espalhar(P, N, U, I, lado)
    cor = np.asarray(foto.resize((lado, lado), Image.BILINEAR) if foto.size[0] != lado else foto).reshape(-1, 3)[qual].astype(np.float32) / 255
    pele, ouro = tipos(cor, pos, quem)
    x, y, z = pos.T
    ru = Ruido(sum(map(ord, quem)))
    rasga = ~pele & (z < 146) & (z > 27)
    if quem in ('Raff',):
        rasga &= ~ouro
    if quem == 'Roveda':  # a armadura não rasga: onde o mapa do modelo diz que é metal
        metal = metal_do_modelo(quem)
        metal = np.asarray(metal.filter(ImageFilter.GaussianBlur(5)).resize((lado, lado), Image.BILINEAR)).reshape(-1)[qual]
        rasga &= metal < 70
    for l, x0, x1, z0, z1 in ficha.get('fora', []):
        rasga &= ~((x > x0) & (x < x1) & (z > z0) & (z < z1) & ((nor[:, 1] > -0.1) if l == 'f' else True))
    rasgo, sangue, baixo = np.full(len(x), TETO, np.float32), np.full(len(x), TETO, np.float32), np.zeros(len(x), np.float32)
    dono = np.full(len(x), 9.0, np.float32)
    for k, f in enumerate(ficha['rasgos']):
        L = local(pos, nor, f, f['comp'] * 1.9 + 3)
        if L is None:
            print(quem, 'rasgo sem lugar', f)
            continue
        i, a, b, _, _ = L
        b = b - 0.012 * a * a * (1 if k % 2 else -1)  # nenhum rasgo é reto
        dente = (ru(a * 1.3 + k * 9, b * 0.35) - .5) * .30 + (ru(a * 4.1 + k * 5, b * 0.8 + 3) - .5) * .26 + (ru(a * 11 + k, b * 2.5 + 8) - .5) * .16
        ponta = np.abs(a) / f['comp']
        rho = np.sqrt(ponta ** 2 + (b / (f['larg'] * (1 - .35 * np.clip(ponta, 0, 1) ** 2))) ** 2) + dente * (0.35 + 0.65 * np.clip(ponta * 1.4, 0, 1)) + dente * .35
        # fios que ainda seguram um lado no outro: arrebentam depois do resto
        if f['larg'] > 1.2:
            passo = 1.15
            torto = a + (ru(b * 0.9 + k * 7, a * 0.0 + 2) - .5) * 0.5
            no = np.floor(torto / passo)
            sorte = ru.t[(no.astype(np.int64) * 71 + k * 911) & 4095]
            fio = np.exp(-((torto / passo - no - 0.5 - (ru.t[(no.astype(np.int64) * 37 + k * 311) & 4095] - .5) * .5) * passo / 0.075) ** 2)
            rho = rho + fio * np.where(sorte > .45, .30 + .75 * (sorte - .45) / .55, 0) * (1 - np.clip(ponta, 0, 1) ** 4)
        h = f['hora'] + (1 - f['hora']) * np.maximum(rho, 0)
        h = np.where(rasga[i], h, TETO)
        rasgo[i] = np.minimum(rasgo[i], np.minimum(h, TETO))
        perto = np.hypot(a / f['comp'], b / (f['larg'] + 1.5))
        m = perto < dono[i]
        baixo[i[m]], dono[i[m]] = f['fundo'], perto[m]
        if f['sangra']:  # um talho na pele do meio do rasgo, e o pano em volta que bebe o sangue pelos fios, mais para baixo
            corte = np.sqrt((a / (f['comp'] * .52)) ** 2 + ((b + .12) / .24) ** 2) + (ru(a * 2.2 + 4, b * 3 + k) - .5) * .5
            p = pos[i]
            desce = np.maximum(pos[i[np.argmin(a * a + b * b)], 2] - p[:, 2], 0)
            bebe = np.sqrt((a / (f['comp'] * .62)) ** 2 + (b / (f['larg'] * 1.05 + desce * .22)) ** 2) + (ru(p[:, 0] * 1.1, p[:, 2] * 0.55 + k) - .5) * .55 + (ru(p[:, 0] * 5.2, p[:, 2] * 2.1, p[:, 1] * 2) - .5) * .30
            quando = f['hora'] + .05
            hs = np.minimum(quando + (1 - quando) * np.maximum(corte, 0) * .85, np.where(rho > .9, quando + .10 + (1.02 - quando) * np.maximum(bebe, 0) * .62, TETO))  # dentro do rasgo só o corte; a mancha é do pano
            sangue[i] = np.minimum(sangue[i], np.minimum(hs, TETO))
    olhos = np.zeros(len(x), bool)
    for ox, oz in ficha['olhos']:
        olhos |= ((x - ox) / 2.2) ** 2 + ((z - oz) / 1.05) ** 2 < 1
    for k, f in enumerate(ficha['cortes']):
        L = local(pos, nor, f, f['comp'] * 1.4 + f['escorre'] + 2)
        if L is None:
            print(quem, 'corte sem lugar', f)
            continue
        i, a, b, c, s = L
        i_ok = (z[i] > 146) | pele[i]
        fino = np.sqrt((a / f['comp']) ** 2 + ((b - .04 * a * a / max(f['comp'], 1)) / f['larg']) ** 2) + (ru(a * 6 / max(f['comp'], .8) + k, b * 6) - .5) * .5
        h = f['hora'] + (1 - f['hora']) * np.maximum(fino, 0) * .7
        ang = np.radians(f['rumo'])
        for g, (u, forca) in enumerate(((.35, 1.0), (-.45, .62), (.85, .42)) if f['comp'] > 1.5 else ((.0, 1.0),)):  # os fios que escorrem
            x0, z0 = c[0] + np.cos(ang) * f['comp'] * u * .8, c[2] + np.sin(ang) * f['comp'] * u * .8
            d = z0 - z[i]
            cresce = min(1.0, f['larg'] / .16)
            lento = x[i] - x0 - (ru(d * .55 + g * 7 + k * 3, d * 0 + 1) - .5) * 1.1 * np.clip(d / 2, 0, 1) * cresce - (ru(d * 2.1 + g * 5, d * 0 + 6) - .5) * .28 * np.clip(d, 0, 1) * cresce
            L0 = f['escorre'] * forca
            grosso = (.13 + .05 * ru(d * 1.7 + k, d * 0 + g)) * (.75 + .25 * cresce) * (1 + .5 * np.exp(-((d - L0 * .93) / .28) ** 2))
            fio = np.where(d > -.12, np.maximum(np.abs(lento) / grosso * .55, 0), 9)
            hd = f['hora'] + .04 + (1 - f['hora'] - .04) * (np.clip(d / L0, 0, 9) * .92 + np.maximum(fio - .45, 0) * .8)
            hd = np.where(fio < 1.4, hd, TETO)
            h = np.minimum(h, hd)
        h = np.where(i_ok & ~olhos[i], h, TETO)
        sangue[i] = np.minimum(sangue[i], np.minimum(h, TETO))
    # terra: onde o corpo encosta, em placas que seguem o relevo miúdo
    terra = np.zeros(len(x), np.float32)
    for ax, az, l, rx, rz, forca in APOIOS:
        m = np.exp(-(((np.abs(x) - ax) / rx) ** 2 + ((z - az) / rz) ** 2) * 1.2) * forca
        if l != 'ft':
            m = m * sv(-.15, .45, nor[:, 1] * (1 if l == 'f' else -1))
        terra = np.maximum(terra, m)
    placa = ru(x * .16, y * .16, z * .16) * .5 + ru(x * .47 + 7, y * .47, z * .47) * .3 + ru(x * 1.9, y * 1.9 + 5, z * 1.9) * .2
    terra = np.clip(terra * sv(.30, .72, placa) * 1.15 + terra * .18, 0, 1) * (1 - sv(146, 150, z) * .75)
    out = np.zeros((lado * lado, 4), np.uint8)
    dados = np.stack([1 - rasgo / TETO, 1 - sangue / TETO, terra, 1 - baixo * 0.99], 1)
    out[qual] = np.clip(np.round(dados * 255), 0, 255).astype(np.uint8)
    # a margem em volta de cada pedaço, para a imagem reduzida não puxar vazio
    cheio = np.zeros(lado * lado, bool)
    cheio[qual] = True
    img, cheio = out.reshape(lado, lado, 4), cheio.reshape(lado, lado)
    for _ in range(6):
        for eixo, passo in ((0, 1), (0, -1), (1, 1), (1, -1)):
            m = np.roll(cheio, passo, eixo) & ~cheio
            img[m] = np.roll(img, passo, eixo)[m]
            cheio |= m
    Image.fromarray(img, 'RGBA').save(RAIZ / 'Fonte' / 'Arena' / f'T_Dano_{quem}.png', compress_level=3)
    tom = np.median(cor[pele & (z < 146)], 0) if (pele & (z < 146)).any() else np.array([.7, .5, .4])
    print(quem, len(qual), 'pontos; pele', (tom * 255).round(), 'rasga no fim %.1f%%' % (100 * (rasgo < 1).mean()), 'sangue %.1f%%' % (100 * (sangue < 1).mean()))


if __name__ == '__main__':
    for q in sys.argv[1:] or FERIDAS:
        fazer(q)

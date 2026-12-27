# Faz o gelo do Sopro Congelante: as texturas T_Geada (cristais de geada) e T_Gelo (trincas e bolhas de um bloco de gelo), com o relevo, e o bloco SM_Bloco_Gelo.
# uv run --no-project --with numpy --with scipy --with scikit-image --with pillow python Ferramentas/arena/gelo.py Fonte/Arena      Depois: importar.py gelo
# T_Geada: vermelho = a hora em que o cristal chega ali (0 cedo, 1 tarde), verde = altura do cristal, azul = grãos soltos | T_Gelo: vermelho = trincas, verde = bolhas e leite, azul = ondulação da face
import heapq, json, math, os, random, struct, sys
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, gaussian_filter, map_coordinates
from scipy.spatial import cKDTree
SAI = sys.argv[1]; N = 1024; rng = np.random.default_rng(23)


def borra(a, s): return gaussian_filter(a, s, mode='wrap')
def faixa(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def cheio(a, p=0.5): b, c = np.percentile(a, (p, 100 - p)); return np.clip((a - b) / (c - b), 0, 1).astype(np.float32)


def nuvem(expoente, corta=0.0):
    """ruído que dá a volta; expoente maior = manchas mais largas; corta = tira o que é menor que tantos pontos"""
    f = np.hypot(np.fft.fftfreq(N)[:, None], np.fft.rfftfreq(N)[None]); f[0, 0] = 1
    return cheio(np.fft.irfft2(np.fft.rfft2(rng.normal(size=(N, N))) * f ** -expoente * np.exp(-(f * corta) ** 2), s=(N, N)), 0.05)


def cristais(graos=40, M=2048):
    """geada em pena: de cada semente saem agulhas, delas saem outras a 60 graus, e assim por diante; todas crescem ao mesmo tempo e param ao encostar numa vizinha. Devolve a altura e a hora em que cada ponto congelou"""
    cheia, fila, pontos, vez = bytearray(M * M), [], [], 0; r = random.Random(23)
    def nasce(quando, x, y, ang, comp, nivel, livre): nonlocal vez; vez += 1; heapq.heappush(fila, (quando, vez, x, y, ang, comp, comp, nivel, livre, r.uniform(-0.0012, 0.0012), r.uniform(4, 9)))
    sementes, longe = [], lambda p, q: math.hypot(*((abs(a - b) + M / 2) % M - M / 2 for a, b in zip(p, q)))
    for k in range(graos): # de vários lugares sorteados, vale o mais longe das outras sementes: não sobra buraco
        x, y = max(((r.uniform(0, M), r.uniform(0, M)) for _ in range(6)), key=lambda p: min((longe(p, q) for q in sementes), default=0)); sementes.append((x, y)); a = r.uniform(0, 6.283); quando = r.uniform(0, 160)
        for b in range(6):
            if r.random() < 0.92: nasce(quando, x, y, a + b * math.pi / 3 + r.gauss(0, 0.05), r.uniform(200, 620), 0, 14)
    while fila:
        quando, _, x, y, ang, resta, comp, nivel, livre, curva, galho = heapq.heappop(fila); x, y = x + math.cos(ang) * 1.5, y + math.sin(ang) * 1.5
        if livre <= 0 and cheia[int(y + math.sin(ang) * 4) % M * M + int(x + math.cos(ang) * 4) % M]: continue
        cheia[int(y) % M * M + int(x) % M] = 1; cheia[int(y + 0.5) % M * M + int(x + 0.5) % M] = 1; k = resta / comp; pontos.append((x, y, (3.4, 2.1, 1.35, 0.9)[nivel] * (0.35 + 0.65 * k), (1, 0.8, 0.62, 0.5)[nivel] * (0.7 + 0.3 * k), quando)); galho -= 1.5
        if galho <= 0 and nivel < 3 and resta > 9:
            galho = r.uniform(8, 13) if nivel == 0 else r.uniform(9, 15)
            for lado in (-1, 1):
                if r.random() < (0.95, 0.8, 0.5)[nivel]: nasce(quando + r.uniform(1, 6), x, y, ang + lado * (math.pi / 3 + r.gauss(0, 0.04)), min(resta * r.uniform(0.35, 0.7), 210), nivel + 1, 7)
        if resta > 1.5: vez += 1; heapq.heappush(fila, (quando + 1.5 * (1, 1.25, 1.5, 1.7)[nivel], vez, x, y, ang + curva * 1.5, resta - 1.5, comp, nivel, livre - 1.5, curva, galho))
    x, y, raio, forca, quando = np.array(pontos, np.float32).T; alto = np.zeros(M * M, np.float32); hora = np.full(M * M, np.inf, np.float32)
    for a in range(-4, 5):
        for b in range(-4, 5): # cada agulha é uma crista: alta no meio, morrendo para os lados
            c, d = np.floor(x) + a, np.floor(y) + b; h = forca * np.clip(1 - np.hypot(c + 0.5 - x, d + 0.5 - y) / (raio + 0.6), 0, 1) ** 0.7; ok = h > 0; onde = (d[ok] % M * M + c[ok] % M).astype(np.int64); np.maximum.at(alto, onde, h[ok]); np.minimum.at(hora, onde, quando[ok])
    hora = hora.reshape(M, M); alto = alto.reshape(M, M); g = np.pad(hora, 128, mode='wrap'); perto = distance_transform_edt(np.isinf(g), return_distances=False, return_indices=True); hora = g[tuple(perto)][128:-128, 128:-128]
    menor = lambda a: a.reshape(N, M // N, N, M // N).mean((1, 3)); print('geada:', len(pontos), 'pontos,', round(float((alto > 0).mean()), 2), 'coberto'); return menor(alto), menor(hora)


def celulas(q, torto):
    """distância à emenda mais próxima entre q celas, e um sorteio por emenda"""
    Y, X = np.mgrid[0:N, 0:N].astype(np.float32); y, x = (Y + torto * (nuvem(2.2, 12) - 0.5)) % N, (X + torto * (nuvem(2.2, 12) - 0.5)) % N
    s = rng.uniform(0, N, (q, 2)); d, i = cKDTree(s, boxsize=N).query(np.c_[y.ravel(), x.ravel()], k=2); a, b = np.sort(i, 1).T
    v = s[i[:, 1]] - s[i[:, 0]]; v = (v + N / 2) % N - N / 2; emenda = (d[:, 1] ** 2 - d[:, 0] ** 2) / (2 * np.maximum(np.hypot(*v.T), 1e-3))
    return emenda.reshape(N, N), ((a * 7919 + b * 104729) % 1009 / 1009).reshape(N, N), (i[:, 0] < i[:, 1]).reshape(N, N), d[:, 0].reshape(N, N)


def relevo(h, forca):
    """mapa de relevo com o verde para cima, como os outros da arena"""
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * forca, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * forca; k = np.sqrt(gx * gx + gy * gy + 1); return np.stack([-gx / k, gy / k, 1 / k], -1) * 0.5 + 0.5


def foto(nome, a): Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)).save(os.path.join(SAI, nome + '.png'))


def texturas():
    pena, hora = cristais(); grao = cheio(borra(rng.normal(size=(N, N)), 1.1), 1); po = nuvem(1.3)
    alto = 0.8 * pena + 0.3 * borra(pena, 5) + 0.14 * grao * (0.35 + 0.65 * po) # entre as agulhas fica um filme fino, mais grosso perto delas
    foto('T_Geada', np.stack([cheio(borra(hora, 2), 0.1), cheio(alto, 0.2), grao * (0.35 + 0.65 * po)], -1))
    trinca = np.zeros((N, N)); leite = np.zeros((N, N))
    for q, torto, tem, forca in ((9, 260, 0.75, 1.0), (26, 170, 0.42, 0.75), (80, 90, 0.25, 0.45)): # cada trinca é uma folha: fio claro numa beira e um véu que se desfaz para um lado só
        e, sorte, lado, _ = celulas(q, torto); ha = faixa(1 - tem, 1 - tem + 0.08, sorte) * faixa(0.15, 0.5, nuvem(1.9, 6)); veu = np.exp(-e / (N * 0.035)) * np.where(lado, 1, 0.12) * (0.25 + 0.75 * nuvem(1.4))
        trinca = np.maximum(trinca, forca * ha * np.maximum(np.exp(-(e / 1.5) ** 2), 0.42 * veu))
    Y, X = np.mgrid[0:N, 0:N]
    for y, x, raio in zip(rng.uniform(0, N, 900), rng.uniform(0, N, 900), 1.2 + 5 * rng.random(900) ** 4): # bolhas presas: aro claro e miolo limpo
        a, b = np.arange(int(y - 9), int(y + 10)), np.arange(int(x - 9), int(x + 10)); d = np.hypot(a[:, None] - y, b[None] - x); onde = np.ix_(a % N, b % N); leite[onde] = np.maximum(leite[onde], 0.9 * np.exp(-((d - raio * 0.75) / (0.35 * raio + 0.4)) ** 2))
    bruma = faixa(0.52, 0.95, nuvem(1.8, 3)) * (0.45 + 0.55 * nuvem(1.0)); leite = np.maximum(leite * faixa(0.35, 0.7, nuvem(2.0, 8)), bruma * 0.8)
    _, _, _, d = celulas(60, 60); concha = cheio(borra(np.minimum(d, 90), 5)); onda = 0.6 * concha + 0.4 * nuvem(2.6, 20) # o gelo que derrete e volta a gelar fica em conchas rasas
    foto('T_Gelo', np.stack([trinca, leite, onda], -1)); foto('T_Gelo_N', relevo(borra(onda, 1.5) * 26 - trinca * 1.2 + nuvem(1.7, 3) * 3, 0.5))


def bloco():
    """o gelo em volta de um lutador de 1,80 m, com os pés em zero: um bloco facetado, lanças de cristal na base e lascas compridas coladas nele. Em metros, com z para cima"""
    passo = 0.021; eixo = [np.arange(a, b, passo, dtype=np.float32) for a, b in ((-1.15, 1.15), (-1.15, 1.15), (-0.32, 2.5))]; P = np.stack(np.meshgrid(*eixo, indexing='ij'), -1); x, y, z = P[..., 0], P[..., 1], P[..., 2]
    alt, larg = [-0.12, 0.0, 0.3, 0.8, 1.2, 1.5, 1.72, 1.92, 2.04], [0.30, 0.42, 0.44, 0.45, 0.52, 0.55, 0.46, 0.33, 0.2]; perfil = np.interp(z, alt, larg); ro = np.hypot(x, y * 1.12)
    d = np.maximum((ro - perfil) * 0.85, np.maximum(z - 2.04, -0.12 - z)); h = np.linspace(-0.12, 2.04, 60); r = np.interp(h, alt, larg)
    for _ in range(30): # cada face corta um pouco do bloco
        a, b = rng.uniform(0, 2 * np.pi), rng.normal(0.1, 0.42); n = np.array([np.cos(a) * np.cos(b), np.sin(a) * np.cos(b), np.sin(b)]); alcance = np.max(r * np.hypot(n[0], n[1] / 1.12) + h * n[2]); d = np.maximum(d, P @ n.astype(np.float32) - alcance + rng.uniform(0.0, 0.11))
    def lanca(pe, rumo, comp, raio):
        nonlocal d
        rumo = np.array(rumo, float); rumo /= np.linalg.norm(rumo); u = np.cross(rumo, [0.3, 0.2, 0.9]); u /= np.linalg.norm(u); v = np.cross(rumo, u); q = P - np.array(pe, np.float32); s = q @ rumo.astype(np.float32); a, b = q @ u.astype(np.float32), q @ v.astype(np.float32); g = rng.uniform(0, 1)
        lados = np.max([a * np.cos(g + k * np.pi / 3) * f + b * np.sin(g + k * np.pi / 3) * f for k, f in enumerate(rng.uniform(0.85, 1.2, 6))], 0); ponta = comp * rng.uniform(0.55, 0.75) # prisma de seis lados que afina e acaba em ponta
        e = np.maximum(np.maximum(lados - raio * (1 - 0.25 * s / comp), (lados - raio * 0.8 * (comp - s) / (comp - ponta)) * 0.9), -s - 0.1); k = 0.008; m = np.clip(0.5 + 0.5 * (d - e) / k, 0, 1); d = d * (1 - m) + e * m - k * m * (1 - m)
    for i in range(19): a = 2 * np.pi * (i + rng.uniform(-0.3, 0.3)) / 19; c = rng.uniform(0.3, 0.85); lanca([np.cos(a) * 0.33, np.sin(a) * 0.3, rng.uniform(-0.05, 0.12)], [np.cos(a), np.sin(a), rng.uniform(0.35, 1.7)], c, 0.045 + 0.085 * c)
    for i in range(15): a = 2 * np.pi * (i + rng.uniform(-0.4, 0.4)) / 15; b = rng.uniform(-0.05, 0.85); q = np.interp(b + 0.3, alt, larg) - rng.uniform(0.17, 0.23); lanca([np.cos(a) * q, np.sin(a) * q / 1.12, b], [np.cos(a) * 0.2, np.sin(a) * 0.2, 1], rng.uniform(0.6, 1.25), rng.uniform(0.09, 0.17))
    from skimage.measure import marching_cubes
    d = d + 0.004 * (np.sin(x * 23 + 2 * np.sin(z * 9)) * np.sin(y * 19 + z * 14)); d = gaussian_filter(d, 0.45); v, f, _, _ = marching_cubes(d.astype(np.float32), 0, spacing=(passo,) * 3); g = np.stack(np.gradient(d), -1); n = np.stack([map_coordinates(g[..., k], (v / passo).T, order=1) for k in range(3)], -1); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6); v = v + [e[0] for e in eixo]
    t = v[f]; fora = np.einsum('ij,ij->i', np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), n[f].mean(1)); f = np.where((fora < 0)[:, None], f[:, ::-1], f)
    deita = lambda a: np.stack([a[:, 0], a[:, 2], -a[:, 1]], -1).astype('<f4') # o arquivo conta a altura em y
    partes = [deita(v), deita(n), np.zeros((len(v), 2), '<f4'), f.astype('<u4').ravel()]; G = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name='SM_Bloco_Gelo', mesh=0)], meshes=[dict(name='SM_Bloco_Gelo', primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2), indices=3)])], accessors=[], bufferViews=[]); fim = 0
    for a, (tipo, qual) in zip(partes, (('VEC3', 5126), ('VEC3', 5126), ('VEC2', 5126), ('SCALAR', 5125))): G['bufferViews'].append(dict(buffer=0, byteOffset=fim, byteLength=a.nbytes)); G['accessors'].append(dict(bufferView=len(G['accessors']), componentType=qual, count=len(a), type=tipo)); fim += a.nbytes
    G['accessors'][0].update(min=partes[0].min(0).tolist(), max=partes[0].max(0).tolist()); G['buffers'] = [dict(byteLength=fim)]; j = json.dumps(G).encode(); j += b' ' * (-len(j) % 4)
    with open(os.path.join(SAI, 'SM_Bloco_Gelo.glb'), 'wb') as s: s.write(b'glTF' + struct.pack('<III', 2, 28 + len(j) + fim, len(j)) + b'JSON' + j + struct.pack('<I', fim) + b'BIN\0' + b''.join(a.tobytes() for a in partes))
    print('bloco', len(f), 'triângulos', 'de', v.min(0).round(2), 'a', v.max(0).round(2)); return v, f, n


if __name__ == '__main__':
    quais = sys.argv[2:] or ['texturas', 'bloco']
    if 'bloco' in quais: bloco()
    if 'texturas' in quais: texturas()

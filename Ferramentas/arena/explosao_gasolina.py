"""O filme da explosão de gasolina: lê a simulação em volume da JangaFX (Gasoline Explosion, CC0, em Fonte/Arena/CREDITOS.md) e grava Fonte/Arena/T_Fx_Gasolina.png, 8 x 8 quadros de 512, o primeiro no alto à esquerda.
blender -b --factory-startup --python-exit-code 1 -P Ferramentas/arena/explosao_gasolina.py -- <pasta dos .vdb> <pasta de rascunho> <parte> <partes>
Cada parte grava os seus quadros na pasta de rascunho e pode correr junto com as outras. Depois, com <parte> = junta e a saída no lugar de <partes>, monta a folha.
Canais, como nos outros filmes (Ferramentas/materiais/filme.hlsl): R e G = calor de 0 a 1, B = luz que bate na fumaça, A = quanto tampa. O chão é a beira de baixo do quadro.
A câmera abre junto com a explosão: JANELA diz quantos voxels cabem no quadro em cada instante, e DKEfeitos.cpp (Gasolina) aumenta a peça na mesma conta."""
import sys, os, struct, zlib
import numpy as np
PASTA, RASC, PARTE, FIM = sys.argv[sys.argv.index('--') + 1:]
N, LADO = 64, 512
quadro = lambda i: 4 + 96 * (i / (N - 1)) ** 1.25  # o começo é rápido: mais quadros nele; antes do 4 ainda é só o combustível solto no ar
JANELA = lambda i: 110 + 245 * (1 - np.exp(-quadro(i) / 32))


def png(nome, a):
    h, w, c = a.shape
    linhas = np.concatenate([np.zeros((h, 1), np.uint8), a.reshape(h, w * c)], 1).tobytes()
    p = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    with open(nome, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + p(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6 if c == 4 else 2, 0, 0, 0)) + p(b'IDAT', zlib.compress(linhas, 6)) + p(b'IEND', b''))


if PARTE == 'junta':
    folha = np.zeros((LADO * 8, LADO * 8, 4), np.uint8)
    for i in range(N):
        y, x = i // 8 * LADO, i % 8 * LADO
        folha[y:y + LADO, x:x + LADO] = np.load(os.path.join(RASC, f'q{i:02d}.npy'))
    folha[..., 3] = np.maximum(folha[..., 3], 1)  # onde o alfa é zero o Unreal pinta por cima
    png(FIM, folha)
    f = folha[::4, ::4].astype(np.float32) / 255  # uma amostra para olhar: o fogo e a fumaça como o jogo os pinta, mais ou menos
    h, b, a = f[..., 1:2], f[..., 2:3], f[..., 3:4]
    s = lambda p, q, x: np.clip((x - p) / (q - p), 0, 1) ** 2 * (3 - 2 * np.clip((x - p) / (q - p), 0, 1))
    k = np.minimum(h * 1.22, 0.92)
    c = np.float32([1, 0.16, 0.02]) * (1 - s(0.34, 0.72, k)) + np.float32([1, 0.55, 0.18]) * s(0.34, 0.72, k)
    c = c + (1 - c) * s(0.72, 1, k) * 0.8
    cor = (0.012 + b ** 1.35 * 0.16 + c * (np.exp2(k * 7.01) - 1) * 0.25) * a + np.float32([0.10, 0.12, 0.17]) * (1 - a)
    png(os.path.join(RASC, 'amostra.png'), (np.clip(1 - np.exp(-cor * 1.3), 0, 1) ** (1 / 2.2) * 255).astype(np.uint8))
    sys.exit(0)

import openvdb as vdb
DIM = (256, 256, 352)


def amostra(a, x, z):
    """valor entre os voxels; a: [x, z]"""
    x, z = np.clip(x, 0, a.shape[0] - 1.001), np.clip(z, 0, a.shape[1] - 1.001)
    i, j = x.astype(int), z.astype(int)
    u, v = x - i, z - j
    return (a[i, j] * (1 - u) + a[i + 1, j] * u) * (1 - v) + (a[i, j + 1] * (1 - u) + a[i + 1, j + 1] * u) * v


for i in range(int(PARTE), N, int(FIM)):
    g = {}
    for x in vdb.readAll(os.path.join(PASTA, f'embergen_gasoline_explosion_a_{round(quadro(i))}.vdb'))[0]:
        if x.name in ('density', 'temperature', 'flames'):
            m = np.zeros(DIM, np.float32)
            x.copyToArray(m)
            g[x.name] = m
    dens, temp, fogo = g['density'], g['temperature'], g['flames']
    sig = dens * 0.085 + fogo * 0.012  # quanto cada voxel tampa
    frente = np.cumsum(sig, 1) - sig * 0.5  # a câmera olha ao longo de y
    passa = np.exp(-frente)
    peso = passa * (1 - np.exp(-sig))
    # a luz que chega em cada ponto: de cima, da frente e a que se espalha por dentro
    cima = np.cumsum(sig[:, :, ::-1], 2)[:, :, ::-1]
    luz = 0.52 * np.exp(-cima * 0.45) + 0.26 * np.exp(-frente * 0.55) + 0.14 * np.exp(-cima * 0.10)
    tampa = 1 - np.exp(-sig.sum(1))
    claro = (peso * luz).sum(1) / np.maximum(peso.sum(1), 1e-5)
    # o calor: a média do que arde, vista através da fumaça, e quanto disso há no caminho
    teta = np.clip(temp / 1.55, 0, 1.15)
    arde = np.exp(-frente * 0.30) * teta ** 1.3 * (0.5 + fogo) * 0.30  # o brilho atravessa a fumaça melhor do que a forma dela
    soma = arde.sum(1)
    calor = (arde * teta).sum(1) / np.maximum(soma, 1e-6)
    calor = np.clip(calor, 0, 1) ** 0.75 * (1 - np.exp(-soma * 1.2))
    tampa = np.maximum(tampa, 1 - np.exp(-soma * 1.1))
    J = JANELA(i)
    px = (np.arange(LADO) + 0.5) / LADO
    X, Z = np.meshgrid(128 + (px - 0.5) * J, (1 - px) * J - 2)
    fora = (X < 0) | (X > 255) | (Z < 0) | (Z > 351)
    canais = []
    for a in (calor, calor, claro * (tampa > 1e-4), tampa):
        c = amostra(a, X, Z)
        c[fora] = 0
        canais.append(c)
    # a beira do quadro nunca aparece
    canais[3] *= np.clip((0.5 - np.abs(px - 0.5)) * 14, 0, 1)[None] * np.clip(px * 14, 0, 1)[:, None]
    np.save(os.path.join(RASC, f'q{i:02d}.npy'), (np.clip(np.stack(canais, -1), 0, 1) * 255 + 0.5).astype(np.uint8))
    print('QUADRO', i, round(quadro(i)), 'calor', round(float(calor.max()), 2), 'tampa', round(float(tampa.max()), 2), 'luz', round(float(claro.max()), 2), flush=True)

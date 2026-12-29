"""Os carros de verdade da Praça Sete: lê cada modelo baixado (autores em Fonte/Arena/CREDITOS.md) e grava Fonte/Carros/SM_Carro_N.glb e T_Carro_N.png no formato de Ferramentas/materiais/carro.hlsl.
blender -b --factory-startup --python-exit-code 1 -P Ferramentas/arena/carros_reais.py -- <pasta com nome/modelo.glb> <Fonte/Carros> Ferramentas/arena/placa.png <nome do carro>
Sai em metros, com a frente para +x, a altura em y e o meio do carro na origem. Coordenadas de textura:
U0 = lugar de lado (x e altura do chão; na roda, em volta do próprio meio, dividido pelo raio); U1 = (z, parte); U2 = (k, peça que cai junto, de 0 a 11, ou -1; dk::Carro::Peca); U3 = lugar no atlas.
parte: 0 por fora (o alfa do atlas diz onde é tinta), 1 roda, 2 fundo, 3 por dentro (k: -1 usa o atlas; 0 metal escuro, 1 estofado, 2 alumínio), 4 vidro (k = qual vidro), 5 farol, 6 lanterna, 7 letreiro."""
import bpy, sys, json, struct, colorsys
import numpy as np
ORIG, SAI, PLACA, NOME = sys.argv[sys.argv.index('--') + 1:]
# eixo: onde está a frente no modelo; comp: comprimento de verdade; alto: altura sem a antena; pinta: (imagem do material, como achar a tinta nela); caixas de peça: x0, x1, y0, y1 e o menor/maior |z|
CARROS = {
    'punto': dict(n=0, frente='-Y', comp=3.76, alto=1.45, atlas=2048, fora=['gt_shadow', 'gt_license'], vidro=['gt_windows'], luz=['Hemi.001'], pneu=['gt_tire'], aro=['gt_rim'], tinta={'gt_body': (0.11, 0.09)}, preto=['gt_black'], placa=(0.44, 0.76),
        pecas={0: (0.88, 1.80, 0.60, 1.2, 0, 0.62), 1: (-3, -1.50, 0.62, 1.40, 0, 0.60), 2: (-0.53, 0.74, 0.24, 1.36, 0.45, 9), 6: (1.55, 3, 0, 0.53, 0, 9), 7: (-3, -1.66, 0, 0.60, 0, 9)}, dentro=(0.92, 0.73, 1.10)),
    'logan': dict(n=1, frente='-Y', comp=4.25, alto=1.52, atlas=2048, fora_obj=['Nomer', 'Ramka', 'Antana'], vidro=['glass'], luz_obj=['Fara', 'Fonar', 'Protivotumanki'], pneu_obj=['Rezina'], aro_obj=['Disk', 'Bolt'], tinta={'Kuzov1': (0.0, 0.07)}, dentro_obj=['Salon', 'Sidenie', 'Dop'], placa=(0.46, 0.46),
        pecas_obj={'Kapot': 0, 'Bagajnik': 1, 'Bamper_pered': 6, 'Bamper_zad': 7}, pecas={2: (-0.17, 0.99, 0.25, 1.44, 0.45, 9), 4: (-1.29, -0.17, 0.25, 1.44, 0.45, 9)}, so_obj={2: ['Dver', 'Glass', 'Povorotnik', 'Salon_4', 'Plastic'], 4: ['Dver', 'Glass', 'Salon_4', 'Plastic']}, motor=True),
    'duster': dict(n=2, frente='+Y', comp=4.31, alto=1.68, atlas=2048, corta=-0.05, fora=['Platform', 'platforma_cray', 'Default_Material'], vidro=['Matte__99333333__env_4_spec_trans'], pneu=['tread__spec', 'wheel__spec'], aro=['rim__spec'], tinta={'Matte__FFCC0000__env_4_spec': 'claro'}, dentro_mat=['seats_wrist__spec', 'wood__spec'], placa=(0.60, 0.95), cor={'Matte__FFCCCCCC': (0.5, 0.5, 0.5), 'wood__spec': (0.03, 0.03, 0.03)},
        farol=(1.5, 3, 0.4, 1.12, 0.3, 9), lanterna=(-3, -1.6, 0.55, 1.25, 0.5, 9), pecas={0: (1.05, 2.02, 0.92, 1.3, 0, 0.72), 1: (-3, -1.72, 0.78, 1.62, 0, 0.64), 2: (-0.05, 0.92, 0.32, 1.52, 0.45, 9), 4: (-0.92, -0.05, 0.32, 1.52, 0.45, 9), 6: (1.70, 3, 0, 0.72, 0, 9), 7: (-3, -1.80, 0, 0.72, 0, 9)}),
    'bus1': dict(n=3, frente='+X', comp=11.9, alto=2.95, atlas=2048, vidro=['glass'], pneu=['material', 'material_4'], tinta={'standard21': 'toda', 'standard111': 'toda'}, dentro_mat=['seat', 'wood'], cor={'1616862037160': (0.01, 0.01, 0.01), 'standard2': (0.8, 0.8, 0.78), 'standard1111': (0.3, 0.01, 0.01)}, placa=(0.50, 0.62),
        farol=(5.6, 9, 0.70, 0.95, 0.55, 1.1), lanterna=(-9, -5.55, 0.65, 1.35, 0.70, 9), lant_mat=['standard111', 'standard1111', 'standard2'], letreiro=(5.2, 9, 2.5, 3.0, 0, 0.8), let_mat=['glass', 'standard11'], pecas={6: (5.60, 9, 0, 0.72, 0, 9), 7: (-9, -5.60, 0, 0.72, 0, 9)}, fundo=0.34),
    'uno': dict(n=4, frente='-Y', comp=3.64, alto=1.41, atlas=2048, vidro=['Material.006'], luz=['Material.002'], pneu=['Wheel'], tinta={'Material.004': 'claro'}, placa=(0.46, 0.62),
        pecas={0: (0.80, 1.76, 0.70, 1.1, 0, 0.62), 1: (-3, -1.42, 0.62, 1.36, 0, 0.62), 2: (-0.50, 0.72, 0.26, 1.31, 0.42, 9), 6: (1.44, 3, 0, 0.50, 0, 9), 7: (-3, -1.58, 0, 0.60, 0, 9)}, dentro=(0.86, 0.70, 1.20), fundo=0.22),
    'kombi': dict(n=5, frente='-Y', comp=4.28, alto=1.91, atlas=2048, tampa=True, vidro=['glass'], luz=['headlight_glass'], tinta={'Car_Paint_MAT': (0.58, 0.10)}, roda=(1.10, 0.32, 0.62), placa=(0.42, 0.72),
        pecas={2: (0.74, 1.46, 0.36, 1.58, 0.45, 9), 4: (-0.45, 0.70, 0.36, 1.58, 0.45, 9), 6: (1.86, 3, 0, 0.52, 0, 9), 7: (-3, -1.90, 0, 0.52, 0, 9)}),
}
C = CARROS[NOME]; lin = lambda c: np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4); srgb = lambda c: np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - 0.055)
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{ORIG}/{NOME}/modelo.glb')
G = json.loads((lambda b: b[20:20 + struct.unpack_from('<I', b, 12)[0]])(open(f'{ORIG}/{NOME}/modelo.glb', 'rb').read())); MATS = {m['name']: m for m in G['materials']}

# ---- os triângulos: posição, normal e textura de cada canto, já com a frente para +x
P, N, U, MAT, OBJ = [], [], [], [], []
for o in sorted(bpy.data.objects, key=lambda o: o.name):
    if o.type != 'MESH': continue
    me = o.data; me.calc_loop_triangles(); q = len(me.loop_triangles); li = np.empty(q * 3, int); me.loop_triangles.foreach_get('loops', li); mi = np.empty(q, int); me.loop_triangles.foreach_get('material_index', mi)
    vi = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', vi); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); no = np.empty(len(me.loops) * 3); me.corner_normals.foreach_get('vector', no)
    M = np.array(o.matrix_world); R = np.linalg.inv(M[:3, :3]).T; p = co.reshape(-1, 3)[vi[li]] @ M[:3, :3].T + M[:3, 3]; n = no.reshape(-1, 3)[li] @ R.T; n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    uv = np.zeros((q * 3, 2));
    if me.uv_layers: w = np.empty(len(me.loops) * 2); me.uv_layers[0].data.foreach_get('uv', w); uv = w.reshape(-1, 2)[li]; uv[:, 1] = 1 - uv[:, 1]
    nomes = [m.name if m else '' for m in me.materials]; P.append(p.reshape(-1, 3, 3)); N.append(n.reshape(-1, 3, 3)); U.append(uv.reshape(-1, 3, 2)); MAT += [nomes[i] for i in mi]; OBJ += [o.name] * q
P, N, U, MAT, OBJ = np.concatenate(P), np.concatenate(N), np.concatenate(U), np.array(MAT, object), np.array(OBJ, object)
MAT = np.array([m if m in MATS else m.rsplit('.', 1)[0] for m in MAT], object)
def gira(a): x, y, z = a[..., 0], a[..., 1], a[..., 2]; return np.stack({'-Y': (-y, z, -x), '+Y': (y, z, x), '+X': (x, z, -y)}[C['frente']], -1)
def tem(nomes, lista): return np.array([any(str(n).startswith(l) for l in lista) for n in nomes], bool) if lista else np.zeros(len(nomes), bool)
fica = ~np.isin(MAT, C.get('fora', [])) & ~tem(OBJ, C.get('fora_obj', []))
if 'corta' in C: cen = P.mean(1); print('VÃO entre os dois carros', np.sort(cen[:, 0])[np.argmax(np.diff(np.sort(cen[:, 0]))) - 0:][:2]); fica &= cen[:, 0] < C['corta']
P, N, U, MAT, OBJ = gira(P[fica]), gira(N[fica]), U[fica], MAT[fica], OBJ[fica]
if C.get('tampa'): # a tampa do motor veio aberta para trás: fecha
    xm = P[..., 0].min(); print('TAMPA', xm)
    ab = (P[..., 0].min(1) < -8.62) ; ids = np.where(P[..., 0].max(1) < -8.0)[0]; ab = ids[(np.abs(P[ids].mean(1)[:, 2]) < 2.2) & (P[ids].mean(1)[:, 0] < -8.3) & (P[ids].mean(1)[:, 1] > 2.6) & (P[ids].mean(1)[:, 1] < 3.9)]; h = P[ab].reshape(-1, 3); print('TAMPA tris', len(ab), h.min(0), h.max(0))
    hx, hy = h[:, 0].max(), h[np.argmax(h[:, 0]), 1]
    for A, desl in ((P, 1), (N, 0)): x, y = A[ab][..., 0] - hx * desl, A[ab][..., 1] - hy * desl; A[ab] = np.stack([-y * 1 + hx * desl, x + hy * desl, A[ab][..., 2]], -1)
corpo = P.reshape(-1, 3); x0, x1 = np.percentile(corpo[:, 0], [0.02, 99.98]) if NOME != 'duster' else (corpo[:, 0].min(), corpo[:, 0].max()); e = C['comp'] / (x1 - x0); zm = np.median([corpo[:, 2].min(), corpo[:, 2].max()])
P = (P - [(x0 + x1) / 2, corpo[:, 1].min(), zm]) * e; print('ESCALA', round(e, 4), 'caixa', P.reshape(-1, 3).min(0).round(3), P.reshape(-1, 3).max(0).round(3))
parte = np.zeros(len(P)); K = np.zeros(len(P)); peca = np.full(len(P), -1.0); c = P.mean(1); na = lambda b, c: (c[:, 0] >= b[0]) & (c[:, 0] <= b[1]) & (c[:, 1] >= b[2]) & (c[:, 1] <= b[3]) & (np.abs(c[:, 2]) >= b[4]) & (np.abs(c[:, 2]) <= b[5])

# ---- o que é cada parte
vid = np.isin(MAT, C['vidro']); parte[vid] = 4
luz = np.isin(MAT, C.get('luz', [])) | tem(OBJ, C.get('luz_obj', [])); parte[luz] = np.where(c[luz, 0] > 0, 5, 6)
if 'farol' in C: q = na(C['farol'], c) & (vid if NOME == 'duster' else ~vid); parte[q] = 5
if 'lanterna' in C: q = na(C['lanterna'], c) & (vid if NOME == 'duster' else np.isin(MAT, C['lant_mat'])); parte[q] = 6
if 'letreiro' in C: q = na(C['letreiro'], c) & np.isin(MAT, C['let_mat']); parte[q] = 7
den = np.isin(MAT, C.get('dentro_mat', [])) | tem(OBJ, C.get('dentro_obj', [])); parte[den] = 3; K[den] = -1
pn = np.isin(MAT, C.get('pneu', [])) | tem(OBJ, C.get('pneu_obj', [])); ar = np.isin(MAT, C.get('aro', [])) | tem(OBJ, C.get('aro_obj', [])); RODAS = []
for i, (sx, sz) in enumerate(((1, 1), (1, -1), (-1, 1), (-1, -1))): # peças 8 a 11
    if 'roda' in C: cx = C['roda'][0] * sx; r = C['roda'][1]; q0 = (np.linalg.norm(P[..., :2] - [cx, r], axis=2).max(1) < r * 1.03) & (c[:, 2] * sz > C['roda'][2]); w = P[q0].reshape(-1, 3); cx = (w[:, 0].min() + w[:, 0].max()) / 2; r = (w[:, 1].max() - w[:, 1].min()) / 2; m = [cx, w[:, 1].min() + r]; z0, z1 = w[:, 2].min(), w[:, 2].max()
    else: w = P[pn & (c[:, 0] * sx > 0) & (c[:, 2] * sz > 0)].reshape(-1, 3); m = [(w[:, 0].min() + w[:, 0].max()) / 2, (w[:, 1].min() + w[:, 1].max()) / 2]; r = (w[:, 1].max() - w[:, 1].min()) / 2; z0, z1 = w[:, 2].min(), w[:, 2].max()
    q = (np.linalg.norm(P[..., :2] - m, axis=2).max(1) < r * 1.03) & (P[..., 2].min(1) > z0 - 0.03) & (P[..., 2].max(1) < z1 + 0.05); parte[q] = 1; peca[q] = 8 + i; K[q] = np.where(pn[q], 0, 1); RODAS.append((m, r)); print('RODA', i, np.round(m, 3), round(r, 3), 'z', z0.round(2), z1.round(2), q.sum())

# ---- corta a pele nas beiras das peças
A = np.concatenate([P, N, U, np.repeat(np.stack([parte, K, peca], 1)[:, None], 3, 1)], 2); ids = np.arange(len(P)) # 0:3 lugar, 3:6 normal, 6:8 textura, 8 parte, 9 k, 10 peça
def corta(A, ids, val, alvo):
    """parte em três os triângulos de alvo que passam pelo zero de val (n, 3)"""
    s = np.where(np.abs(val) < 1e-5, 0, np.sign(val)); cruza = alvo & (s.max(1) > 0) & (s.min(1) < 0)
    if not cruza.any(): return A, ids
    novos, nid = [], []
    for t, v, i in zip(A[cruza], val[cruza], ids[cruza]):
        for lado in (1, -1):
            pol = []
            for a in range(3):
                b = (a + 1) % 3
                if v[a] * lado >= 0: pol.append(t[a])
                if v[a] * v[b] < 0: pol.append(t[a] + (t[b] - t[a]) * v[a] / (v[a] - v[b]))
            for a in range(1, len(pol) - 1): novos.append([pol[0], pol[a], pol[a + 1]]); nid.append(i)
    return np.concatenate([A[~cruza], np.array(novos)]), np.concatenate([ids[~cruza], nid])
def livres(A, ids, k): s = C.get('so_obj', {}).get(k); return (np.isin(A[:, 0, 8], (0, 3, 4, 5, 6))) & (A[:, 0, 10] < 0) & (tem(OBJ[ids], s) if s else True)
for nome, k in C.get('pecas_obj', {}).items(): A[np.isin(ids, np.where(tem(OBJ, [nome]))[0]), :, 10] = k
for k, b in C['pecas'].items():
    for eixo, v in ((0, b[0]), (0, b[1]), (1, b[2]), (1, b[3]), (2, b[4]), (2, b[5])):
        if abs(v) > 2.99 and not (NOME == 'bus1' and abs(v) < 8) or (eixo == 2 and v == 0): continue
        for s in ((1, -1) if eixo == 2 else (1,)):
            lo, hi = A[..., :3].min(1), A[..., :3].max(1); za = np.maximum(np.abs(lo[:, 2]), np.abs(hi[:, 2])); perto = (hi[:, 0] > b[0]) & (lo[:, 0] < b[1]) & (hi[:, 1] > b[2]) & (lo[:, 1] < b[3]) & (za > b[4]); A, ids = corta(A, ids, A[..., eixo] - v * s, perto & livres(A, ids, k))
    c = A[..., :3].mean(1); q = na(b, c) & livres(A, ids, k); A[q, :, 10] = (np.where(c[q, 2] > 0, k, k + 1) if k in (2, 4) else np.full(q.sum(), k))[:, None]; print('PEÇA', k, q.sum())

# ---- o atlas: cada imagem num ladrilho, com a beira repetida; cor lisa num quadradinho
LADO = C['atlas']; atlas = np.zeros((LADO, LADO, 4), np.float32); usa = sorted(set(MAT[ids])); img, liso = {}, {}
def imagem(m): d = MATS[m].get('pbrMetallicRoughness', {}); s = MATS[m].get('extensions', {}).get('KHR_materials_pbrSpecularGlossiness', {}); t = d.get('baseColorTexture') or s.get('diffuseTexture'); return (G['textures'][t['index']]['source'] if t else None), (d.get('baseColorFactor') or s.get('diffuseFactor') or [1, 1, 1, 1])[:3]
def carrega(caminho): I = bpy.data.images.load(caminho); I.colorspace_settings.name = 'Non-Color'; w, h = I.size; a = np.empty(w * h * 4, np.float32); I.pixels.foreach_get(a); return a.reshape(h, w, 4)[::-1]
def tira(i):
    b = open(f'{ORIG}/{NOME}/modelo.glb', 'rb').read(); t = struct.unpack_from('<I', b, 12)[0]; v = G['bufferViews'][G['images'][i]['bufferView']]; o = 28 + t + v.get('byteOffset', 0); f = f'{ORIG}/{NOME}/img_{i}.' + ('png' if 'png' in G['images'][i]['mimeType'] else 'jpg'); open(f, 'wb').write(b[o:o + v['byteLength']]); return carrega(f)
vidros = set(C['vidro']) - ({'glass'} if NOME == 'x' else set()); x = y = alt = 0
for m in usa:
    i, fator = imagem(m)
    if i is None or m in C.get('cor', {}) or m in C.get('preto', []) or m in vidros: liso[m] = C.get('cor', {}).get(m, (0.006,) * 3 if m in C.get('preto', []) or m in vidros else fator); continue
    if (i, m in C['tinta']) in img: continue
    a = tira(i).copy(); a[..., 3] = 0; a[..., :3] = srgb(np.clip(lin(a[..., :3]) * np.array(fator), 0, 1)) if NOME != 'punto' or m == 'gt_rim' else a[..., :3]
    if m in C['tinta']: # onde é tinta: vira cinza (0,7 = tinta limpa) com alfa 1, e o jogo pinta da cor que quiser
        jeito = C['tinta'][m]; mx, mn = a[..., :3].max(2), a[..., :3].min(2); sat = (mx - mn) / np.maximum(mx, 1e-3); L = lin(a[..., :3]) @ [0.3, 0.59, 0.11]
        if jeito == 'claro': k = np.clip((mx - 0.35) / 0.25, 0, 1) * np.clip((0.30 - sat) / 0.1, 0, 1)
        else:
            d = np.maximum(mx - mn, 1e-3); r, g, b = a[..., 0], a[..., 1], a[..., 2]; hue = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) / 6; dh = np.abs((hue - jeito[0] + 0.5) % 1 - 0.5); k = np.clip((jeito[1] - dh) / 0.03, 0, 1) * np.clip((sat - 0.30) / 0.15, 0, 1) * np.clip((mx - 0.12) / 0.1, 0, 1)
        med = np.median(L[k > 0.9]); s = srgb(np.clip(L / med * lin(np.float32(0.7)), 0, 1)); a[..., :3] = a[..., :3] * (1 - k[..., None]) + s[..., None] * k[..., None]; a[..., 3] = k; print('TINTA', m, 'cobre', round(float((k > 0.5).mean()), 3), 'claridade', round(float(med), 3))
    h, w = a.shape[:2]; w2 = min(w, 1024); h2 = min(h, 1024); a = a[::h // h2, ::w // w2] if (h // h2) > 1 or (w // w2) > 1 else a; h, w = a.shape[:2]
    if (w > 512 or h > 512) and m in C.get('menor', []): a = a[::2, ::2]; h, w = a.shape[:2]
    img[(i, m in C['tinta'])] = [a, w, h]
for ch, v in sorted(img.items(), key=lambda q: -q[1][2]):
    a, w, h = v
    if x + w > LADO: x, y, alt = 0, y + alt, 0
    if y + h > LADO - (256 if h < 1024 else 0) and y + h > LADO: raise SystemExit(f'atlas cheio em {ch}')
    b = 6; yy = (np.arange(h) * (h / (h - 2 * b)) - b * h / (h - 2 * b)).round().astype(int) % h; xx = (np.arange(w) * (w / (w - 2 * b)) - b * w / (w - 2 * b)).round().astype(int) % w; atlas[y:y + h, x:x + w] = a[yy][:, xx]; v[0] = (x + b, y + b, w - 2 * b, h - 2 * b); x += w; alt = max(alt, h)
if x + 256 > LADO or alt < 192: x, y, alt = (0, y + alt, 0) if x + 256 > LADO else (x, y, alt)
if y + 192 > LADO: raise SystemExit('sem lugar para as cores lisas')
pl = carrega(PLACA); atlas[y:y + 128, x:x + 256] = pl; atlas[y:y + 128, x:x + 256, 3] = 0; LP = (x + 2, y + 2, 252, 124); LC = {}
for i, (m, cor) in enumerate({**liso, '_escuro': (0.01, 0.01, 0.01)}.items()): cx, cy = x + (i % 16) * 16, y + 128 + (i // 16) * 16; t = m in C['tinta']; atlas[cy:cy + 16, cx:cx + 16] = [*([0.7] * 3 if t else srgb(np.clip(np.array(cor, float), 0, 1))), 1.0 if t else 0]; LC[m] = ((cx + 8) / LADO, (cy + 8) / LADO)
B = bpy.data.images.new('atlas', LADO, LADO, alpha=True); B.colorspace_settings.name = 'Non-Color'; B.alpha_mode = 'CHANNEL_PACKED'; B.pixels.foreach_set(atlas[::-1].ravel()); B.filepath_raw = f'{SAI}/T_Carro_{C["n"]}.png'; B.file_format = 'PNG'; B.save()
A[..., 6:8] -= np.floor(A[..., 6:8].min(1, keepdims=True) + 1e-4)
com = np.array([m not in LC for m in MAT[ids]])
for eixo in (6, 7):
    for v in range(1, 8): A, ids = corta(A, ids, A[..., eixo] - v, np.array([m not in LC for m in MAT[ids]]))
A[..., 6:8] -= np.floor(A[..., 6:8].mean(1, keepdims=True)); A[..., 6:8] = np.clip(A[..., 6:8], 0, 1)
for m in usa:
    q = MAT[ids] == m
    if m in LC: A[q, :, 6:8] = LC[m]
    else: a, b, w, h = img[(imagem(m)[0], m in C['tinta'])][0]; A[q, :, 6:8] = (A[q, :, 6:8] * [w, h] + [a, b]) / LADO

# ---- vidros um a um, placas, motor, bancos e fundo
g = np.cross(A[:, 1, :3] - A[:, 0, :3], A[:, 2, :3] - A[:, 0, :3]); c = A[..., :3].mean(1); q = A[:, 0, 8] == 4; deita = np.abs(g[:, 0]) > np.abs(g[:, 2]) * 1.2; onib = NOME == 'bus1'; hl = C['comp'] / 2
A[q, :, 9] = np.where(deita & (c[:, 0] > hl * 0.1), 1, np.where(deita & (c[:, 0] < -hl * 0.3), 2, 3 + (c[:, 2] > 0) + 2 * np.floor(c[:, 0] / (1.25 if onib else hl * 0.55) + 8)))[q, None]
mais = []
def quad(p, n, uv, parte, k, pc):
    v = [np.array([*p[i], *n, *uv[i], parte, k, pc], float) for i in range(4)]
    for t in ((0, 1, 2), (0, 2, 3)): d = np.cross(v[t[1]][:3] - v[t[0]][:3], v[t[2]][:3] - v[t[0]][:3]); mais.append([v[i] for i in (t if d @ np.array(n) > 0 else t[::-1])])
esc = [LC['_escuro']] * 4
for s, yp in ((1, C['placa'][0]), (-1, C['placa'][1])):
    v = A[A[:, 0, 8] != 1].reshape(-1, 11); T = A[(np.abs(A[..., 2]).min(1) < 0.2) | (A[..., 2].min(1) * A[..., 2].max(1) < 0)]; v = T[(T[..., 1].min(1) < yp + 0.05) & (T[..., 1].max(1) > yp - 0.05)]; v = v[np.isin(v[:, 0, 8], (0, 5, 6))]; # o mais para fora naquela altura, medindo no meio das faces
    ex = 0
    for t in v:
        for zz in (-0.18, 0, 0.18):
            for hh in (-0.05, 0.05): # raio de fora para dentro
                a, b, d = t[:, :3]; M = np.array([[b[1] - a[1], d[1] - a[1]], [b[2] - a[2], d[2] - a[2]]]); D = np.linalg.det(M)
                if abs(D) < 1e-9: continue
                u, w = np.linalg.solve(M, [yp + hh - a[1], zz - a[2]])
                if u >= 0 and w >= 0 and u + w <= 1: ex = max(ex, s * (a[0] + (b[0] - a[0]) * u + (d[0] - a[0]) * w))
    X = s * (ex + 0.012); print('PLACA', s, round(X, 3)); a, b, w, h = LP; e = lambda u, v: ((a + u * w) / LADO, (b + v * h) / LADO); quad([(X, yp + 0.065, 0.2 * s), (X, yp + 0.065, -0.2 * s), (X, yp - 0.065, -0.2 * s), (X, yp - 0.065, 0.2 * s)], (s, 0, 0), [e(0, 0), e(1, 0), e(1, 1), e(0, 1)], 0, 0, 6 if s > 0 else 7 if yp < C['pecas'].get(7, (0, 0, 0, 0.6))[3] else 1)
def bloco(x0, x1, y0, y1, z0, z1, k):
    P = lambda a, b, c: (x1 if a else x0, y1 if b else y0, z1 if c else z0)
    for n, q in (((1, 0, 0), ((1, 0, 0), (1, 1, 0), (1, 1, 1), (1, 0, 1))), ((-1, 0, 0), ((0, 0, 0), (0, 1, 0), (0, 1, 1), (0, 0, 1))), ((0, 1, 0), ((0, 1, 0), (1, 1, 0), (1, 1, 1), (0, 1, 1))), ((0, 0, 1), ((0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1))), ((0, 0, -1), ((0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)))): quad([P(*v) for v in q], n, esc, 3, k, -1)
ex, r = RODAS[0][0][0], RODAS[0][1]; w = np.percentile(np.abs(A[A[:, 0, 8] == 0][..., 2]), 90) - 0.16
def motor(t): bloco(ex - 0.30, ex + 0.30, 0.32, t - 0.10, -0.36, 0.36, 0); bloco(ex - 0.2, ex + 0.12, t - 0.10, t - 0.05, -0.24, 0.24, 2); bloco(ex + 0.36, ex + 0.41, 0.34, t - 0.12, -0.50, 0.50, 2); bloco(ex - 0.3, ex - 0.04, 0.5, t - 0.07, 0.40, 0.56, 2)
if 'dentro' in C:
    par, t, _ = C['dentro']; motor(t); bloco(par - 0.10, par - 0.04, 0.24, t + 0.06, -w, w, 0); bloco(par - 0.42, par - 0.10, 0.52, t + 0.10, -w, w, 0)
    for l in (1, -1): a, b = sorted((l * 0.10, l * 0.56)); bloco(-0.40, 0.10, 0.30, 0.54, a, b, 1); bloco(-0.54, -0.40, 0.30, 1.08, a, b, 1)
    bloco(-1.10, -0.70, 0.30, 0.56, -w, w, 1); bloco(-1.24, -1.10, 0.30, 0.98, -w, w, 1)
if C.get('motor'): motor(0.82)
if 'fundo' in C or 'dentro' in C: y = C.get('fundo', 0.2); quad([(-hl * 0.93, y, w), (hl * 0.93, y, w), (hl * 0.93, y, -w), (-hl * 0.93, y, -w)], (0, -1, 0), esc, 2, 0, -1)
A = np.concatenate([A, np.array(mais)])

# ---- grava
F = A.reshape(-1, 11); n = F[:, 3:6] / np.maximum(np.linalg.norm(F[:, 3:6], axis=1, keepdims=True), 1e-9); u0 = F[:, :2].copy(); q = F[:, 8] == 1
for i, (m, r) in enumerate(RODAS): k = q & (F[:, 10] == 8 + i); u0[k] = (F[k, :2] - m) / r
pos = F[:, :3] - [0, C['alto'] / 2, 0]; V = np.concatenate([pos, n, u0, F[:, 2:3], F[:, 8:9], F[:, 9:11], F[:, 6:8]], 1).astype(np.float32); area = np.linalg.norm(np.cross(pos[1::3] - pos[::3], pos[2::3] - pos[::3]), axis=1) > 1e-9; V = V.reshape(-1, 3, 14)[area].reshape(-1, 14)
_, pri, inv = np.unique(V.round(4), axis=0, return_index=True, return_inverse=True); V = V[pri]; idx = inv.astype(np.uint32).ravel(); T3 = idx.reshape(-1, 3); idx = T3[(T3[:, 0] != T3[:, 1]) & (T3[:, 1] != T3[:, 2]) & (T3[:, 0] != T3[:, 2])].ravel(); partes = [(V[:, :3], 'VEC3'), (V[:, 3:6], 'VEC3'), (V[:, 6:8], 'VEC2'), (V[:, 8:10], 'VEC2'), (V[:, 10:12], 'VEC2'), (V[:, 12:14], 'VEC2'), (idx, 'SCALAR')]
nome = f'SM_Carro_{C["n"]}'; J = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=nome, mesh=0)], meshes=[dict(name=nome, primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2, TEXCOORD_1=3, TEXCOORD_2=4, TEXCOORD_3=5), indices=6)])], accessors=[], bufferViews=[]); bin = b''
for i, (a, t) in enumerate(partes):
    b = np.ascontiguousarray(a).tobytes(); J['bufferViews'].append(dict(buffer=0, byteOffset=len(bin), byteLength=len(b))); bin += b; d = dict(bufferView=i, componentType=5125 if i == 6 else 5126, count=len(a), type=t)
    if i == 0: d['min'], d['max'] = a.min(0).tolist(), a.max(0).tolist()
    J['accessors'].append(d)
J['buffers'] = [dict(byteLength=len(bin))]; t = json.dumps(J).encode(); t += b' ' * (-len(t) % 4); open(f'{SAI}/{nome}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(t) + len(bin)) + struct.pack('<I4s', len(t), b'JSON') + t + struct.pack('<I4s', len(bin), b'BIN\0') + bin)
print('PRONTO', nome, len(idx) // 3, 'triângulos', len(V), 'pontos; rodas em', [[round(float(v), 3) for v in (*m, r)] for m, r in RODAS], 'largura', round(float(w + 0.16) * 2, 2), 'finito', bool(np.isfinite(V).all()))

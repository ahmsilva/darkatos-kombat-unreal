# Tira de Fonte/Arena/SM_PedraNN.glb a forma de cada pedra (raio por ângulo e altura) e grava Content/Dados/formas_pedras.json, que Regras/Rocha.cpp usa para quebrar. Uso: python formas.py
import glob, json, math, os, struct
RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
LADOS, NIVEIS = 44, 40

def pontos(arq):
    b = open(arq, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + n]); a = g['accessors'][g['meshes'][0]['primitives'][0]['attributes']['POSITION']]; o = 28 + n + g['bufferViews'][a['bufferView']].get('byteOffset', 0)
    return [struct.unpack_from('<3f', b, o + 12 * i) for i in range(a['count'])]

pedras = json.load(open(os.path.join(RAIZ, 'Content', 'Dados', 'regras.json'), encoding='utf-8'))['pedras']; sai = []
for i, arq in enumerate(sorted(glob.glob(os.path.join(RAIZ, 'Fonte', 'Arena', 'SM_Pedra[0-9][0-9].glb')))):
    sobe = pedras[i]['h'] * 0.5 - 0.3; col = [[] for _ in range(LADOS)]; meio = []  # a altura de cada ponto contada do chão
    for x, y, z in pontos(arq):
        r = math.hypot(x, z)
        if r < 0.02: meio.append(y + sobe); continue
        a = math.atan2(z, x) / math.tau * LADOS; k = round(a); assert abs(a - k) < 0.02, (i, a); col[k % LADOS].append((y + sobe, r))
    y0 = min(min(c)[0] for c in col); borda = [max(c)[0] for c in col]; y1 = max(borda); raio = []
    for c in col:
        c.sort()
        for n in range(NIVEIS):
            y = y0 + (y1 - y0) * n / (NIVEIS - 1); k = next((k for k in range(len(c)) if c[k][0] >= y), len(c))
            if k in (0, len(c)): r = c[0 if k == 0 else -1][1]
            else: (ya, ra), (yb, rb) = c[k - 1], c[k]; r = ra + (rb - ra) * (y - ya) / max(1e-6, yb - ya)
            raio.append(round(r, 3))
    sai.append(dict(y0=round(y0, 3), y1=round(y1, 3), centro=round(max(meio), 3), borda=[round(b, 3) for b in borda], raio=raio))
assert len(sai) == len(pedras) == 24
with open(os.path.join(RAIZ, 'Content', 'Dados', 'formas_pedras.json'), 'w', encoding='utf-8', newline='\n') as f:
    json.dump(dict(_leia='Forma das 24 pedras, em metros, feita por Ferramentas/arena/formas.py. Não mexa à mão.', lados=LADOS, niveis=NIVEIS, pedras=sai), f, ensure_ascii=False, separators=(',', ':'))
print('24 formas')

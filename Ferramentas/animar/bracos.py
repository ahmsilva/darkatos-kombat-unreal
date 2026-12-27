"""Põe num clipe do modelo os braços de uma pose de Content/Dados/movimentos.json. O tronco, a cabeça e as pernas do clipe ficam como estavam.
As ombreiras, no modelo que tem osso para elas, acompanham os braços novos.
Feito para o clipe Repouso do Marcão (menu, escolha e retratos) ter os mesmos braços cruzados da luta, a pose repouso_marcao.
Uso, na raiz do projeto, e depois importar.py clipe=Marcao/Repouso:
  uv run --no-project --with numpy python Ferramentas/animar/bracos.py Marcao Repouso repouso_marcao
Um quarto argumento diz a partir de que segundo os braços valem; antes dele o clipe fica como estava. O fim da cena final do Marcão é assim:
  uv run --no-project --with numpy python Ferramentas/animar/bracos.py Marcao Cena_flash_Final repouso_marcao 5.6
Os números da pose são os da linha _leia do movimentos.json e a conta é a de FDKEsqueleto::Aplicar (DKPose.cpp).
"""
import json
import struct
import sys

import numpy as np

import armadura

quem, clipe, nome = sys.argv[1:4]
desde = float(sys.argv[4]) if len(sys.argv) > 4 else 0
arq = f'Fonte/Modelos/SK_{quem}.glb'
dados = bytearray(open(arq, 'rb').read())
n = struct.unpack('<I', dados[12:16])[0]
glb = json.loads(dados[20:20 + n])
bin0 = 28 + n
nos = glb['nodes']
qual = {x.get('name'): i for i, x in enumerate(nos)}
pai = {f: i for i, x in enumerate(nos) for f in x.get('children', [])}
TROCA = np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0]], float)  # glTF (Y para cima) <-> modelo no Unreal (Y para a frente, Z para cima)


def matriz(q):
    x, y, z, w = np.asarray(q, float) / np.linalg.norm(q)
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def quat(m):
    k = np.array([[m[0, 0] - m[1, 1] - m[2, 2], 0, 0, 0], [m[0, 1] + m[1, 0], m[1, 1] - m[0, 0] - m[2, 2], 0, 0],
                  [m[0, 2] + m[2, 0], m[1, 2] + m[2, 1], m[2, 2] - m[0, 0] - m[1, 1], 0],
                  [m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1], m[0, 0] + m[1, 1] + m[2, 2]]]) / 3
    v = np.linalg.eigh(k)[1][:, -1]
    return v if v[3] >= 0 else -v


def gira(eixo, graus):
    v = np.zeros(4)
    v[eixo], v[3] = np.sin(np.radians(graus) / 2), np.cos(np.radians(graus) / 2)
    return matriz(v)


def entre(a, b):
    a, b = a / np.linalg.norm(a), b / np.linalg.norm(b)
    return matriz(np.append(np.cross(a, b), 1 + a @ b))


def repouso(i):
    """giro e lugar do osso no espaço do modelo, em glTF"""
    r, t = matriz(nos[i].get('rotation', [0, 0, 0, 1])), np.array(nos[i].get('translation', [0, 0, 0]), float)
    if i not in pai:
        return r, t
    rp, tp = repouso(pai[i])
    return rp @ r, tp + rp @ t


poses = json.load(open('Content/Dados/movimentos.json', encoding='utf8'))['poses']
pose = {}
fila = [nome]
while 'de' in poses[fila[-1]]:
    fila.append(poses[fila[-1]]['de'])
for p in reversed(fila):
    pose.update(poses[p])
X, Y, Z = 0, 1, 2
novos = {}
for lado, l, s in (('Right', 'd', -1), ('Left', 'e', 1)):
    sobe, frente = pose.get('o' + l, [0, 0])
    bf, ba, bt, cot = pose['b' + l]
    mt, md = pose.get('m' + l, [0, 0])
    ref = {o: repouso(qual[lado + o]) for o in ('Shoulder', 'Arm', 'ForeArm', 'Hand')}
    lugar = {o: TROCA @ ref[o][1] for o in ref}
    baixo = np.array([0, 0, -1.])
    alinha = [entre(lugar[b] - lugar[a], baixo) for a, b in (('Arm', 'ForeArm'), ('ForeArm', 'Hand'))]
    alto = max(0, max(abs(bf), ba) - 70)
    braco = gira(X, bf) @ gira(Y, -s * ba) @ gira(Z, s * bt)
    ante = braco @ gira(X, cot)
    giro = {'Shoulder': gira(Z, s * frente) @ gira(Y, -s * (sobe + alto * 0.22)), 'Arm': braco @ alinha[0],
            'ForeArm': ante @ gira(Z, s * mt * 0.45) @ alinha[1], 'Hand': ante @ gira(Z, s * mt) @ gira(X, md) @ alinha[1]}
    antes = repouso(qual['Spine2'])[0]
    assert pai[qual[lado + 'Shoulder']] == qual['Spine2']
    for o in ('Shoulder', 'Arm', 'ForeArm', 'Hand'):
        meu = TROCA @ giro[o] @ TROCA @ ref[o][0]
        novos[qual[lado + o]] = quat(antes.T @ meu)
        antes = meu
    if lado + 'Ombreira' in qual:  # os ossos deste modelo não têm giro de repouso, como armadura.py espera
        novos[qual[lado + 'Ombreira']] = armadura.ombreira(novos[qual[lado + 'Arm']][None], ref['ForeArm'][1] - ref['Arm'][1])[0]

anim = next(a for a in glb['animations'] if a['name'] == clipe)
usos = [s['output'] for a in glb['animations'] for s in a['samplers']]
postos = 0
for c in anim['channels']:
    if c['target']['path'] != 'rotation' or c['target']['node'] not in novos:
        continue
    fora = anim['samplers'][c['sampler']]['output']
    ta = glb['accessors'][anim['samplers'][c['sampler']]['input']]
    tv = glb['bufferViews'][ta['bufferView']]
    assert ta['componentType'] == 5126 and tv.get('byteStride', 4) == 4
    horas = np.frombuffer(dados, '<f4', ta['count'], bin0 + tv.get('byteOffset', 0) + ta.get('byteOffset', 0))
    antes = int(np.searchsorted(horas, desde - 1e-3))  # chaves que ficam como estavam
    del horas
    a = glb['accessors'][fora]
    v = glb['bufferViews'][a['bufferView']]
    assert usos.count(fora) == 1 and a['componentType'] == 5126 and v.get('byteStride', 16) == 16, 'chaves divididas com outro clipe'
    de = bin0 + v.get('byteOffset', 0) + a.get('byteOffset', 0) + 16 * antes
    q = novos[c['target']['node']].astype('<f4')
    dados[de:de + 16 * (a['count'] - antes)] = np.tile(q, a['count'] - antes).tobytes()
    if 'min' in a and not antes:
        a['min'] = a['max'] = [float(x) for x in q]
    postos += 1
assert postos == len(novos), f'só {postos} dos {len(novos)} ossos dos braços têm chaves'
open(arq, 'wb').write(dados)
print(f'{arq}: {clipe} com os braços de {nome}')

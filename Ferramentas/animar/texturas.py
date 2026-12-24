# Converte os mapas do jogo do navegador para o padrão do glTF e do Unreal.
#   relevo: R,G = direção, B = sombra das dobras        tipo: R = aspereza, G = pele, B = metal
# Uso: blender -b --factory-startup -P texturas.py -- <Nome> <clarear> <modelo original.glb> <saida.glb> <pasta das texturas>   (clarear: campo de personagens.js)
import bpy, sys, json, struct, os
import numpy as np
nome, CLAREAR, entra, sai, pasta = sys.argv[sys.argv.index('--') + 1:]; CLAREAR = float(CLAREAR); T = f'T_{nome}_'
b = open(entra, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; G = json.loads(b[20:20 + n]); bin_ = b[28 + n:28 + n + struct.unpack('<I', b[20 + n:24 + n])[0]]
def ler(i, qual):
    v = G['bufferViews'][G['images'][i]['bufferView']]; o = v.get('byteOffset', 0); f = os.path.join(pasta, T + qual + '_original.jpg'); open(f, 'wb').write(bin_[o:o + v['byteLength']])
    im = bpy.data.images.load(f); im.colorspace_settings.name = 'Non-Color'; L, A = im.size; p = np.empty(L * A * 4, np.float32); im.pixels.foreach_get(p); bpy.data.images.remove(im); os.remove(f); return p.reshape(A, L, 4)
def gravar(p, nome):
    A, L = p.shape[:2]; im = bpy.data.images.new(nome, L, A, alpha=False); im.colorspace_settings.name = 'Non-Color'; q = np.ones((A, L, 4), np.float32); q[..., :3] = np.clip(p, 0, 1); im.pixels.foreach_set(q.ravel()); f = os.path.join(pasta, nome + '.png'); im.filepath_raw = f; im.file_format = 'PNG'; im.save(); return f
m = G['materials'][0]; src = lambda t: G['textures'][t['index']]['source']
cor, rel, tip = ler(src(m['pbrMetallicRoughness']['baseColorTexture']), 'c'), ler(src(m['normalTexture']), 'n'), ler(src(m['pbrMetallicRoughness']['metallicRoughnessTexture']), 't')
lin = np.where(cor[..., :3] <= .04045, cor[..., :3] / 12.92, ((cor[..., :3] + .055) / 1.055) ** 2.4) * CLAREAR; lin = np.where(lin > .8, .8 + .2 * (1 - np.exp(-(lin - .8) / .2)), lin)
xy = rel[..., :2] * 2 - 1; z = np.sqrt(np.clip(1 - (xy ** 2).sum(-1), .01, 1)); nr = np.dstack([xy, z]); nr /= np.linalg.norm(nr, axis=-1, keepdims=True)
fs = {T + 'Cor': np.where(lin <= .0031308, lin * 12.92, 1.055 * np.maximum(lin, 1e-6) ** (1 / 2.4) - .055), T + 'Normal': nr * .5 + .5, T + 'ORM': np.dstack([rel[..., 2], tip[..., 0], tip[..., 2] * .85]), T + 'Pele': np.repeat(tip[..., 1:2], 3, 2)}
print('MEDIAS', {k: [round(float(x), 3) for x in v.reshape(-1, 3).mean(0)] for k, v in fs.items()})
for k, v in fs.items(): gravar(v, k)
# o .glb guarda só a malha e o esqueleto antigos mais as três texturas certas
usa = {a['bufferView'] for a in G['accessors'] if 'bufferView' in a}; novo = b''; vs = []; mapa = {}
for i, v in enumerate(G['bufferViews']):
    if i in usa: o = v.get('byteOffset', 0); mapa[i] = len(vs); vs.append({**v, 'byteOffset': len(novo)}); novo += bin_[o:o + v['byteLength']]; novo += b'\0' * (-len(novo) % 4)
for a in G['accessors']:
    if 'bufferView' in a: a['bufferView'] = mapa[a['bufferView']]
G['images'] = []; G['textures'] = []
for k in (T + 'Cor', T + 'Normal', T + 'ORM'):
    d = open(os.path.join(pasta, k + '.png'), 'rb').read(); G['images'].append({'name': k, 'mimeType': 'image/png', 'bufferView': len(vs)}); G['textures'].append({'source': len(G['images']) - 1, 'name': k, 'sampler': 0}); vs.append({'buffer': 0, 'byteOffset': len(novo), 'byteLength': len(d)}); novo += d + b'\0' * (-len(d) % 4)
G['bufferViews'] = vs; G['buffers'] = [{'byteLength': len(novo)}]
G['materials'] = [{'name': 'M_' + nome, 'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}, 'metallicRoughnessTexture': {'index': 2}}, 'normalTexture': {'index': 1}, 'occlusionTexture': {'index': 2}}]
t = json.dumps(G).encode(); t += b' ' * (-len(t) % 4); open(sai, 'wb').write(b'glTF' + struct.pack('<II', 2, 28 + len(t) + len(novo)) + struct.pack('<I', len(t)) + b'JSON' + t + struct.pack('<I', len(novo)) + b'BIN\0' + novo)

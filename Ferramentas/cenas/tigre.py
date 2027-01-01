"""O Tigre de Brasa do Mario: Fonte/Modelos/SK_Tigre.glb (corpo, olhos, língua, labaredas e os clipes Galope e Salto), Fonte/Arena/T_Tigre.png (máscaras) e Fonte/Arena/T_Tigre_N.png (relevo).
O corpo é o "Siberian Tiger - Rigged, Animated, Fur (Amur)", de Animal Animator (animalanimator.com), licença CC BY 4.0:
  https://sketchfab.com/3d-models/siberian-tiger-rigged-animated-fur-amur-860f119b7a9f485096136789eedee908
Baixe o GLB de lá, abra o zip numa pasta e rode:
  blender -b --factory-startup -P Ferramentas/cenas/tigre.py -- <pasta do zip aberto> <pasta do projeto>
Daqui saem só a malha, os ossos e o movimento: a pelagem de 50 mil fios e as cores dele ficam de fora, porque no jogo o pelo é fogo (materiais/tigre.hlsl e tigre_chama.hlsl).
UV0: no corpo, o mapa dele; na labareda, (lado de 0 a 1, do pé à ponta de 0 a 1). UV1 = (tipo: 0 corpo, 1 olho, 2 língua, 3 labareda; sorte). UV2 = (comprimento, largura) da labareda, em metros"""
import glob
import math
import os
import random
import sys
import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector

DE, RAIZ = (os.path.abspath(x) for x in sys.argv[sys.argv.index('--') + 1:][:2])
random.seed(7)
bpy.ops.wm.read_factory_settings(use_empty=True)
cena = bpy.context.scene
cena.render.fps = 60  # os clipes dele são a 30: assim cada chave cai num quadro inteiro
bpy.ops.import_scene.gltf(filepath=glob.glob(os.path.join(DE, 'source', '*.glb'))[0])
O = bpy.data.objects
arm, corpo = O['Tiger_Rig'], O['tiger']
for n in ('tiger_fur_cards', 'tiger_whiskers', 'Icosphere'):
    if n in O:
        O.remove(O[n], do_unlink=True)
pecas = [corpo, O['tiger_eye_L'], O['tiger_eye_R'], O['tiger_tongue']]
for o in pecas:
    for m in o.modifiers:
        m.show_viewport = m.show_render = False  # por ora só os ossos andam

# ---------- os clipes ----------
B = arm.pose.bones
for b in B:
    b.rotation_mode = 'QUATERNION'


def le(nome, quadros):
    """a pose de cada osso em cada quadro do clipe"""
    a = next(a for a in bpy.data.actions if nome in a.name)
    arm.animation_data.action, saida = a, []
    arm.animation_data.action_slot = a.slots[0]
    for t in arm.animation_data.nla_tracks:
        t.mute = True
    for q in quadros:
        cena.frame_set(int(q), subframe=q - int(q))
        saida.append({b.name: b.matrix_basis.copy() for b in B})
    return saida


ROSTO = ('jaw', 'lip', 'chin', 'nose', 'nostril', 'cheek', 'brow', 'muzzle', 'mus_', 'lid', 'tongue', 'ear')
galope = le('Gallop', range(29))
estica = [le('Gallop', [9 + 1.1 * math.sin(2 * math.pi * i / 30)])[0] for i in range(31)]
ruge = le('Roar', [140])[0]
arm.animation_data.action = None
limpo = lambda nome: nome.replace('DEF-', '').replace('.', '_')  # sem os sinais que o importador do Unreal troca; antes de gravar, porque os clipes guardam o nome do osso
for b in arm.data.bones:
    b.name = limpo(b.name)
galope, estica = ([{limpo(n): m for n, m in p.items()} for p in l] for l in (galope, estica))
ruge = {limpo(n): m for n, m in ruge.items()}


def mistura(a, b, u):
    la, qa, sa = a.decompose()
    lb, qb, sb = b.decompose()
    return Matrix.LocRotScale(la.lerp(lb, u), qa.slerp(qb, u), sa.lerp(sb, u))


def gira(osso, R):
    """gira o osso, e quem pende dele, em torno da própria junta; R nos eixos do tigre: a frente é -Y e o alto, +Z"""
    b = B[osso]
    P = Matrix.Translation(b.matrix.translation)
    b.matrix = P @ R.to_matrix().to_4x4() @ P.inverted() @ b.matrix
    bpy.context.view_layer.update()


def cauda(fase, sobe, onda):
    """a cauda corre atrás dele, como uma bandeira de fogo, em vez de pender entre as pernas"""
    for i in range(1, 10):
        b = B['tail_%02d' % i]
        u = (i - 1) / 8
        e = math.radians(sobe[0] * (1 - u) + sobe[1] * u + onda * u * math.sin(fase - i * 0.6))
        l = math.radians(0.8 * onda * u * math.cos(fase - i * 0.5))
        quer = Vector((math.sin(l), math.cos(e) * math.cos(l), math.sin(e)))
        gira(b.name, (b.matrix.to_3x3() @ Vector((0, 1, 0))).normalized().rotation_difference(quer))


def grava(nome, poses, mexe):
    a = bpy.data.actions.new(nome)
    prontas, antes = [], {}
    for i, p in enumerate(poses):
        for b in B:
            b.matrix_basis = mistura(p[b.name], ruge[b.name], mexe[0]) if any(r in b.name for r in ROSTO) else p[b.name]
        bpy.context.view_layer.update()
        mexe[1](i / (len(poses) - 1))
        prontas.append({b.name: b.matrix_basis.copy() for b in B})
    arm.animation_data.action = a
    for i, p in enumerate(prontas):
        for b in B:
            l, q, s = p[b.name].decompose()
            if b.name in antes and q.dot(antes[b.name]) < 0:
                q.negate()
            antes[b.name] = q.copy()
            b.location, b.rotation_quaternion, b.scale = l, q, s
            for c in ('location', 'rotation_quaternion', 'scale'):
                b.keyframe_insert(c, frame=i)
    arm.animation_data.action = None
    return a


X = lambda g: Quaternion((1, 0, 0), math.radians(g))  # negativo levanta o que aponta para a frente


def correndo(u):
    f = 2 * math.pi * u
    gira('neck_01', X(7 + 4 * math.sin(f)))  # a cabeça baixa, de quem caça
    gira('head', X(-5 - 4 * math.sin(f)))
    cauda(f, (-18, 16), 20)


def no_bote(u):
    f = 2 * math.pi * u
    for l, g in (('L', 0), ('R', 7)):  # as patas da frente sobem para agarrar, com os dedos abertos
        gira('upper_arm_' + l, X(-31 + g + 2.5 * math.sin(f + g)))
        gira('forearm_' + l, X(-5 - g))
        gira('hand_' + l, X(-15))
        for k, abre in ((2, -11), (3, -4), (4, 4), (5, 11)):
            gira(f'digit_{k}_01_{l}', Quaternion((0, 0, 1), math.radians(abre)))
    gira('neck_01', X(-5))
    gira('head', X(-9 + 2 * math.sin(f)))
    cauda(f, (-6, 24), 16)


for a in [grava('Galope', galope, (0.62, correndo)), grava('Salto', estica, (1.0, no_bote))]:
    a.use_fake_user = True
for a in list(bpy.data.actions):
    if a.name not in ('Galope', 'Salto'):
        bpy.data.actions.remove(a)
for b in B:
    b.matrix_basis = Matrix()
bpy.context.view_layer.update()

# ---------- as fotos: R = listra, G = pelo claro, B = vãos onde a luz não entra, A = carne da boca e das patas (0,5) e dentes (1) ----------
LADO = 2048


def reduz(v, n):
    k = v.shape[0] // n
    return v.reshape(n, k, n, k, -1).mean((1, 3))


def sobe(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def salva(nome, v):
    i = bpy.data.images.new(nome, v.shape[1], v.shape[0], alpha=True)
    i.colorspace_settings.name = 'Non-Color'
    i.alpha_mode = 'CHANNEL_PACKED'
    i.pixels.foreach_set(np.clip(v, 0, 1).astype(np.float32).ravel())
    i.filepath_raw, i.file_format = os.path.join(RAIZ, 'Fonte', 'Arena', nome + '.png'), 'PNG'
    i.save()


def abre(no_nome):
    """as de dentro do GLB: as soltas na pasta textures estão de cabeça para baixo"""
    i = next(i for i in bpy.data.images if no_nome in i.name.lower())
    i.colorspace_settings.name = 'Non-Color'
    v = np.empty(i.size[0] * i.size[1] * 4, np.float32)
    i.pixels.foreach_get(v)
    return v.reshape(i.size[1], i.size[0], 4)  # a primeira linha é a de baixo


cena.render.engine = 'CYCLES'
cena.cycles.samples = 48
cena.render.bake.margin = 12
ao = bpy.data.images.new('ao', 1024, 1024, float_buffer=True)
m = bpy.data.materials.new('assa')
m.use_nodes = True
no = m.node_tree.nodes.new('ShaderNodeTexImage')
no.image = ao
m.node_tree.nodes.active = no
corpo.data.materials.clear()
corpo.data.materials.append(m)
bpy.ops.object.select_all(action='DESELECT')
corpo.select_set(True)
bpy.context.view_layer.objects.active = corpo
cena.world = bpy.data.worlds.new('w')
cena.world.light_settings.distance = 0.35
bpy.ops.object.bake(type='AO')
v = np.empty(1024 * 1024 * 4, np.float32)
ao.pixels.foreach_get(v)
ao = np.repeat(np.repeat(v.reshape(1024, 1024, 4)[..., 0], 2, 0), 2, 1)
c = reduz(abre('body_basecolor'), LADO)[..., :3]
r, g, b = c[..., 0], c[..., 1], c[..., 2]
claro = c.max(2)
carne = sobe(-0.012, 0.012, b - g) * sobe(0.20, 0.30, claro)
y, x = np.mgrid[0:LADO, 0:LADO] * (4096 / LADO)
dente = (((x > 390) & (x < 840) & (y > 2730) & (y < 3130)) | ((x > 1290) & (x < 1710) & (y > 3050) & (y < 3290))) * sobe(0.55, 0.68, g)  # y de baixo para cima
listra = (1 - sobe(0.24, 0.46, claro)) * (1 - carne)
alvo = sobe(0.55, 0.8, b / np.maximum(r, 0.02)) * sobe(0.55, 0.75, claro) * (1 - carne)
salva('T_Tigre', np.dstack([listra, alvo, ao, np.maximum(carne * 0.5, dente)]))
n = reduz(abre('body_normal'), LADO)
n[..., 3] = 1
salva('T_Tigre_N', n)

# ---------- as labaredas: uma tirinha no pé de cada uma; quem a estica, curva e vira para a câmera é o material ----------
me = corpo.data
me.calc_loop_triangles()
chance, tris = [], []
MEIO = lambda p: -0.95 < p.y < 1


def quanto(p, n):
    """(quantas labaredas nascem ali, comprimento em metros). O rosto fica limpo, para se ver o bicho"""
    if p.y > 0.60 and p.z < 0.80:  # a cauda
        u = min(1, max(0, (0.78 - p.z) / 0.5))
        return 5.0, 0.16 + 0.15 * u
    if p.z < 0.42:  # as pernas: só atrás
        return 1.5 * max(0, n.y + 0.15), 0.13 + 0.05 * (p.z < 0.15)
    if p.y < -0.66:  # a cabeça: só a coroa e as suíças
        if p.y > -0.76 and (p.z > 0.90 and abs(p.x) < 0.075 or p.z < 0.84 and abs(p.x) > 0.09):  # longe das orelhas
            return 2.0 * max(0, n.y + 0.5), 0.15
        return 0, 0
    if p.y < -0.42:  # a juba do pescoço e o peito
        return 1.5 * max(0.1, n.z * 0.7 + 0.5), 0.23 if n.z > -0.1 else 0.15
    if n.z < -0.25:
        return 0.15, 0.12
    return 0.25 + 1.5 * max(0, n.z) ** 1.5 + 0.7 * max(0, n.y), 0.15 + 0.09 * max(0, n.z)


for t in me.loop_triangles:
    p, n = t.center, t.normal
    q, comp = quanto(p, n)
    if q > 0:
        tris.append((t, comp))
        chance.append(q * t.area)
LABAREDAS, GOMOS = 760, 6
V, N, F, U0, U1, U2, W = [], [], [], [], [], [], []
for t, comp in random.choices(tris, chance, k=LABAREDAS):
    a, b_ = sorted((random.random(), random.random()))
    bar = (a, b_ - a, 1 - b_)
    vs = [me.vertices[i] for i in t.vertices]
    p = sum((v.co * k for v, k in zip(vs, bar)), Vector())
    n = sum((v.normal * k for v, k in zip(vs, bar)), Vector()).normalized()
    peso = {}
    for v, k in zip(vs, bar):
        for gr in v.groups:
            nome = corpo.vertex_groups[gr.group].name
            peso[nome] = peso.get(nome, 0) + gr.weight * k
    peso = sorted(peso.items(), key=lambda i: -i[1])[:4]
    soma = sum(k for _, k in peso)
    comp *= random.uniform(0.65, 1.45)
    larg, sorte = comp * random.uniform(0.24, 0.36), random.random()
    lado = n.cross(Vector((0, 1, 0.3))).normalized()
    sobe_ = n.cross(lado)
    i0 = len(V)
    for i in range(GOMOS):
        for l in (-1, 1):
            V.append(p - n * 0.006 + (lado * l * 0.5 + sobe_ * (i / (GOMOS - 1) - 0.5)) * 0.012)
            N.append(n)
            U0.append(((l + 1) / 2, i / (GOMOS - 1)))
            U1.append((3, sorte))
            U2.append((comp, larg))
            W.append([(nome, k / soma) for nome, k in peso])
        if i:
            j = i0 + 2 * i
            F.append((j - 2, j - 1, j + 1, j))
mc = bpy.data.meshes.new('chamas')
mc.from_pydata(V, [], F)
chamas = bpy.data.objects.new('chamas', mc)
cena.collection.objects.link(chamas)
for nome in {k for w in W for k, _ in w}:
    chamas.vertex_groups.new(name=nome)
for i, w in enumerate(W):
    for nome, k in w:
        chamas.vertex_groups[nome].add([i], k, 'REPLACE')
mc.normals_split_custom_set_from_vertices(N)

# ---------- uma malha só, com dois materiais ----------
for o in pecas[1:3]:
    bpy.context.view_layer.objects.active = o
    d = o.modifiers.new('menos', 'DECIMATE')
    d.ratio = 0.3
    o.modifiers.move(len(o.modifiers) - 1, 0)
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.ops.object.modifier_apply(modifier='menos')
mats = [bpy.data.materials.new('M_Tigre'), bpy.data.materials.new('M_Tigre_Chama')]
for o, tipo in zip(pecas + [chamas], (0, 1, 1, 2, 3)):
    d = o.data
    d.materials.clear()
    d.materials.append(mats[tipo == 3])
    d.polygons.foreach_set('material_index', [0] * len(d.polygons))
    d.polygons.foreach_set('use_smooth', [True] * len(d.polygons))
    if tipo < 3:
        d.uv_layers[0].name = 'UV0'
    for nome, lista in (('UV0', U0), ('UV1', U1), ('UV2', U2)):
        if nome == 'UV0' and tipo < 3:
            continue
        uv = d.uv_layers.new(name=nome)
        for l in d.loops:  # o glTF conta a altura ao contrário
            u = lista[l.vertex_index] if tipo == 3 else (tipo, 0) if nome == 'UV1' else (0, 0)
            uv.data[l.index].uv = (u[0], 1 - u[1])
bpy.ops.object.select_all(action='DESELECT')
for o in pecas + [chamas]:
    o.select_set(True)
bpy.context.view_layer.objects.active = corpo
bpy.ops.object.join()
corpo.name = corpo.data.name = 'SK_Tigre'
for m in list(corpo.modifiers)[1:]:
    corpo.modifiers.remove(m)
corpo.modifiers[0].show_viewport = corpo.modifiers[0].show_render = True
cena.render.fps = 30  # cada quadro lido vira uma chave; quem dita o ritmo da corrida é o jogo
arm.name = 'Tigre'
bpy.ops.object.select_all(action='SELECT')
bpy.ops.export_scene.gltf(filepath=os.path.join(RAIZ, 'Fonte', 'Modelos', 'SK_Tigre.glb'), export_format='GLB', use_selection=True, export_animation_mode='ACTIONS', export_force_sampling=True, export_optimize_animation_size=False, export_materials='EXPORT', export_morph=False, export_yup=True)
print('TIGRE', len(corpo.data.vertices), 'pontos', sum(len(p.vertices) - 2 for p in corpo.data.polygons), 'triângulos', [s.name for s in corpo.material_slots])

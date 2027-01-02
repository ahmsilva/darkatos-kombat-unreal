"""Leva a arena, os lutadores, os sons e os materiais para dentro do Unreal. Pode rodar de novo: substitui o que já existe.
Uso, com o editor fechado:
  UnrealEditor-Cmd.exe Darkatos.uproject -run=pythonscript -script="<projeto>/Ferramentas/importar.py" -AllowCommandletRendering
Para refazer só uma parte, ponha novos (só o que ainda falta em Content/Arena), arena, formas (só os modelos dela), materiais, efeitos (só os da arena e dos poderes), gelo (só o do Sopro Congelante), feixe (só o dos raios de energia), solar (só o da aura do Soberano), fim (só os do planeta destruído, com a fumaça e as gotas de lava), cenas (o que só aparece nos especiais e nos finais), telas (menus e placar), dedos, soberano (a forma transformada do Dedos), pele (só a pele dos dois e o calor nos olhos), capa (só o pano do Dedos e do Soberano), olho (só a pele do Boris com o Olho da Tempestade), raios (só o que a tempestade do Boris usa), galaxia (só o que o Raff usa no espaço), terra (só a Terra vista do espaço e a explosão dela), meteoro (só a pedra do Tengai Shinsei e o fogo da queda dela; antes, Ferramentas/cenas/meteoro.py), colossal (só o que o Ultimate do Dedos usa), acabamento (a pele e a roupa de todos os lutadores, as capas e o aço), imagem (só a lente e a correção de cor), cenario (os materiais da ilha e a fumaça, sem os outros poderes), asfalto (só o chão da Praça Sete), horizonte (o chão e as luzes da cidade ao longe), cidade (os prédios dela), horizonte_materiais (só os materiais dos dois), transito (os carros dela; transito_materiais, só os materiais), tigre (o Tigre de Brasa do Mario; tigre_materiais, só os materiais), marcao, boris, raff, mario ou sons depois do nome do script, dentro das aspas.
Para trazer as músicas novas de Fonte/Musicas: musicas. Para os lutadores da tela de carregamento (fotos de -DKCartaz, em Fonte/Telas): cartazes.
Para trazer do modelo só as chaves de um clipe que já existe, sem mexer nos outros: clipe=Marcao/Repouso.
Para pôr só a musculatura dos ombros e dos braços (antes, Ferramentas/animar/musculos/gerar.py <quem>): musculos, ou musculos=Raff para um lutador.
"""
import glob
import json
import os
import struct
import sys
import unreal

RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
FONTE = os.path.join(RAIZ, 'Fonte')
E = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
FERR = unreal.AssetToolsHelpers.get_asset_tools()
erros = []


def importar(arquivos, destino):
    tarefas = []
    for a in arquivos:
        t = unreal.AssetImportTask()
        t.set_editor_property('filename', a)
        t.set_editor_property('destination_path', destino)
        t.set_editor_property('automated', True)
        t.set_editor_property('replace_existing', True)
        t.set_editor_property('save', True)
        tarefas.append(t)
    FERR.import_asset_tasks(tarefas)


def em_repouso(m):
    """onde o ponto fica no modelo em repouso; só existe por vértice, então precisa de um nó que o leve até o pixel"""
    x = MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -1400, 900)
    v = MEL.create_material_expression(m, unreal.MaterialExpressionVertexInterpolator, -1200, 900)
    if not MEL.connect_material_expressions(x, '', v, ''):
        erros.append('não liguei a posição em repouso')
    return v


def ligar_rosto_wpo(m, nome_mat):
    """WPO facial (Boca/Raiva) para lutadores sem WPO de roupa"""
    wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    wpo.set_editor_property('description', f'{nome_mat} Rosto WPO')
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', 'rosto_wpo.hlsl'), encoding='utf-8') as f:
        wpo.set_editor_property('code', f.read())
    boca = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1320)
    boca.set_editor_property('parameter_name', 'Boca')
    boca.set_editor_property('default_value', 0.0)
    raiva = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1440)
    raiva.set_editor_property('parameter_name', 'Raiva')
    raiva.set_editor_property('default_value', 0.0)
    ligas = [
        ('Antes', MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -900, 1200), ''),
        ('Boca', boca, ''),
        ('Raiva', raiva, ''),
    ]
    ini = []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    wpo.set_editor_property('inputs', ini)
    for n, x, s in ligas:
        if not MEL.connect_material_expressions(x, s, wpo, n):
            erros.append(f'{nome_mat} Rosto WPO: não liguei {n}')
    if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
        erros.append(f'{nome_mat}: WPO facial não ligou')


def perfil_da_pele(nome='SSP_Pele', **muda):
    """SSP_Pele: como a luz anda por dentro da pele. O vermelho vai mais longe, e é ele que aparece na divisa entre a luz e a sombra. SSP_Marcao, com o que muda: a do rosto e das mãos do Marcão do Mal"""
    c = '/Game/Materiais/' + nome
    p = E.load_asset(c) if E.does_asset_exist(c) else FERR.create_asset(nome, '/Game/Materiais', unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    if not p:
        erros.append(nome + ' não foi criado')
        return None
    s = p.get_editor_property('settings')
    for k, v in {**dict(surface_albedo=unreal.LinearColor(0.88, 0.47, 0.36, 1), mean_free_path_color=unreal.LinearColor(1.0, 0.30, 0.16, 1), mean_free_path_distance=1.35, world_unit_scale=0.1, enable_burley=True, enable_mean_free_path=True, roughness0=0.80, roughness1=1.25, lobe_mix=0.80), **muda}.items():
        s.set_editor_property(k, v)
    p.set_editor_property('settings', s)
    E.save_asset(c, only_if_is_dirty=False)
    return p


MEDE = {'M_Boris': 279, 'M_Dedos': 263, 'M_Soberano': 263, 'M_Rosto_Soberano': 270, 'M_Raff': 330, 'M_Lendario': 347, 'M_Marcao': 293, 'M_Mario': 278, 'M_Roveda': 290, 'M_Lee': 202, 'M_Lee6': 202, 'M_Lee8': 202}  # quantos cm de corpo a imagem inteira cobre, medido em cada SK_*.glb
FORTE = {'M_Lee': 1.1, 'M_Lee6': 1.1, 'M_Lee8': 1.1}  # quanto o relevo do modelo é aumentado; o comum é 1,35


OLHOS = {  # em cm, no modelo em repouso: centro da íris (x, z) e cantos (x) do olho direito e do esquerdo; pálpebra de cima e de baixo de cada um; raio da íris; 1 = desenhado por olhos.hlsl, 0 = o da imagem, só com o brilho e o fundo; cor da íris
    'Boris': ((-3.60, 165.36, -4.75, -2.20), (2.63, 165.36, 1.20, 4.05), (165.76, 164.93, 165.68, 164.91), 0.55, 1, (0.017, 0.0095, 0.0062)),
    'Dedos': ((-3.28, 164.78, -5.00, -1.70), (3.69, 164.78, 1.95, 5.25), (165.17, 164.30, 165.15, 164.24), 0.56, 1, (0.021, 0.011, 0.0065)),
    'Raff': ((-3.10, 162.73, -4.60, -1.70), (3.40, 162.80, 1.90, 4.80), (162.96, 162.43, 163.02, 162.48), 0.52, 0, (0, 0, 0)),
    'Marcao': ((-4.07, 162.55, -5.20, -2.65), (2.75, 162.55, 1.20, 4.30), (162.90, 162.02, 162.92, 162.05), 0.56, 1, (0.015, 0.008, 0.005)),
    'Lee': ((-3.95, 163.08, -5.70, -2.95), (3.85, 163.08, 2.75, 5.60), (163.46, 162.50, 163.46, 162.52), 0.60, 1, (0.019, 0.0095, 0.0055)),
}
OLHOS['Rosto_Soberano'] = OLHOS['Dedos']  # a cabeça é a mesma
OLHOS['Lee6'] = OLHOS['Lee8'] = OLHOS['Lee']  # os portões têm a mesma malha, só mudam as cores
BAIXO = {  # o que aparece quando a roupa rasga: o tom da pele, medido na imagem de cada um, e a outra roupa que há por baixo
    'Boris': ('bb8973', '181a2c'), 'Dedos': ('a86f63', '141416'), 'Soberano': ('a16c63', '141e5a'), 'Rosto_Soberano': ('a16c63', '141e5a'), 'Raff': ('996946', '747276'), 'Lendario': ('aa7158', '747276'), 'Marcao': ('926242', '161a3e'),
    'Mario': ('be826b', '121012'), 'Roveda': ('c48b7b', '17121a'), 'Lee': ('b27048', '164a32'), 'Lee6': ('cd633c', '134631'), 'Lee8': ('e62e16', '0f2417')}


def acabamento(m, no, fotos, nome, rosto=False):
    """a última camada do corpo de todo lutador (materiais/acabamento.hlsl): relevo com poros e fios, rugosidade, frestas e a pele que espalha a luz. Junta os olhos dos closes (olhos.hlsl) e o desgaste da luta (desgaste.hlsl). rosto: a cabeça já tem a pele nova e olhos de verdade (animar/corpo/dedos/13_rosto.py e 14_pele.py)"""
    quem = nome[2:]
    dano = 'T_Dano_' + {'Rosto_Soberano': 'Dedos', 'Lee6': 'Lee', 'Lee8': 'Lee'}.get(quem, quem)  # a cabeça do Soberano é a do Dedos, e os portões têm a malha do Lee
    for a in ('T_Detalhe_Pele_N', 'T_Detalhe_Pano_N', dano):
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    vivo = rosto in ('Raff', 'Mario', 'Roveda')  # a pele com rugas, sangue e luz que atravessa (materiais/vivo_*.hlsl)
    perfil = E.load_asset('/Game/Materiais/SSP_Raff') if rosto in ('Mario', 'Roveda') and E.does_asset_exist('/Game/Materiais/SSP_Raff') else perfil_da_pele('SSP_Raff', surface_albedo=unreal.LinearColor(0.90, 0.48, 0.35, 1), mean_free_path_color=unreal.LinearColor(1.0, 0.28, 0.14, 1), mean_free_path_distance=1.55, roughness0=0.75, roughness1=1.22, lobe_mix=0.78) if vivo else perfil_da_pele()
    F = unreal.CustomMaterialOutputType
    x = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, 200, 0)
    x.set_editor_property('description', nome + ' Acabamento')
    x.set_editor_property('output_type', F.CMOT_FLOAT3)
    le = {}
    for a in ('comum', 'olhos', 'desgaste', 'acabamento'):
        with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', a + '.hlsl'), encoding='utf-8') as f:
            le[a] = f.read() + '\n'
    def vetor(tipo, n, v):
        return f'const {tipo} {n} = {tipo}({", ".join(f"{float(q):.5f}" for q in v)});\n'
    direito, esquerdo, palpebras, raio, desenha, iris = OLHOS.get('' if rosto else quem, ((0,) * 4, (0,) * 4, (0,) * 4, 0, 0, (0,) * 3))
    fixos = vetor('float4', 'OlhoD', direito) + vetor('float4', 'OlhoE', esquerdo) + vetor('float4', 'OlhoV', palpebras) + vetor('float2', 'OlhoI', (raio, desenha)) + vetor('float3', 'IrisCor', iris)
    for n, h in zip(('PeleBase', 'Forro'), BAIXO[quem]):
        fixos += vetor('float3', n, [((int(h[i:i + 2], 16) / 255 + 0.055) / 1.055) ** 2.4 for i in (0, 2, 4)])
    texto = le['comum'] + fixos + le['olhos'] + le['acabamento'].replace('//DESGASTE', le['desgaste'])
    if vivo:
        texto = '#define ROSTO_VIVO\n' + {'Mario': '#define VIVO_MARIO\n', 'Roveda': '#define VIVO_ROVEDA\n'}.get(rosto, '') + texto.replace(le['comum'], le['comum'] + le_material('rugas') + '\n', 1)
    if rosto:
        for marca in ('rosto_cor', 'rosto_relevo', 'rosto_fim'):
            assert '//' + marca.upper() + '\n' in texto, marca
            texto = texto.replace('//' + marca.upper() + '\n', le_material(marca) + '\n' + (le_material(marca.replace('rosto', 'vivo')) + '\n' if vivo else ''))
    crua = foto(m, fotos['Cor'], 2400)
    da_cor = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObject, -200, 1700)
    da_cor.set_editor_property('texture', fotos['Cor'])
    da_cor.set_editor_property('sampler_type', crua.get_editor_property('sampler_type'))
    def imagem(a):
        t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObject, -200, 1500)
        t.set_editor_property('texture', E.load_asset('/Game/Arena/' + a))
        t.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        return t
    ligas = [('Cor', no, 'return'), ('Asp', no, 'Aspereza'), ('Nb', foto(m, fotos['Normal'], 1800), 'RGB'), ('Orm', foto(m, fotos['ORM'], 2100), 'RGB'), ('Antes', em_repouso(m), ''),
             ('UV', MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -200, 1200), ''), ('Fundo', MEL.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -200, 1300), ''),
             ('tP', imagem('T_Detalhe_Pele_N'), ''), ('tF', imagem('T_Detalhe_Pano_N'), ''), ('tD', imagem(dano), ''), ('tC', da_cor, ''), ('Crua', crua, 'RGB'),
             ('Dano', parametro(m, 'Dano', 0.0, 2700), ''), ('Queimado', parametro(m, 'Queimado', 0.0, 2800), ''), ('Corte', parametro(m, 'Corte', 0.0, 2900), '')]
    for n, v in (('Mede', MEDE[nome]), ('Forte', FORTE.get(nome, 1.35)), ('Rubra', nome == 'M_Lee8'), ('Metalico', 0.85 if nome in ('M_Raff', 'M_Lendario') else 1 if nome == 'M_Roveda' else 0)):  # só os modelos do Raff e do Roveda trazem o mapa do que é metal
        ligas.append((n, constante(m, float(v)), ''))
    if rosto:
        def canal(k, y, so=''):
            c = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -400, y)
            c.set_editor_property('coordinate_index', k)
            if not so:
                return c
            q = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -200, y)
            q.set_editor_property('r', so == 'r')
            q.set_editor_property('g', so == 'g')
            MEL.connect_material_expressions(c, '', q, '')
            return q
        quem_rosto = rosto if isinstance(rosto, str) else 'Dedos'
        cor_nova = imagem('T_Rosto_' + quem_rosto)
        cor_nova.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if not E.does_asset_exist('/Game/Arena/T_Olhos'):
            textura(os.path.join(FONTE, 'Arena', 'T_Olhos.png'))
        ligas += [('URosto', canal(3, 3000), ''), ('PesoRosto', canal(2, 3100, 'g'), ''), ('tRc', cor_nova, ''), ('tRd', imagem(f'T_Rosto_{quem_rosto}_D'), ''), ('tRr', imagem(f'T_Rosto_{quem_rosto}_R'), ''),
                  ('Raiva', parametro(m, 'Raiva', 0.0, 3200), ''), ('Dor', parametro(m, 'Dor', 0.0, 3300), ''), ('Pena', parametro(m, 'Pena', 0.0, 3400), ''),
                  ('Calor', parametro(m, 'Calor', 0.0, 3500) if quem_rosto == 'Dedos' else constante(m, 0.0), ''),
                  ('tO', imagem('T_Olhos'), ''), ('U1', canal(1, 3600), ''),
                  ('PesoCalor', canal(2, 3700, 'r') if quem_rosto == 'Dedos' else constante(m, 0.0), ''),
                  ('Grisalho', constante(m, 1.0 if quem == 'Rosto_Soberano' else 0.0), '')]
        if vivo:
            ligas += [(n, parametro(m, n, 0.0, 3800 + 100 * i), '') for i, n in enumerate(('Franze', 'Ergue', 'Fecha', 'Nariz', 'Riso'))]
        if rosto == 'Mario':
            ligas.append(('Fogo', no, 'Brilho'))  # a luz das chamas na beira do corpo (pele_mario.hlsl) soma com a que atravessa a pele
    ini, fora = [], []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    saidas = [('Relevo', F.CMOT_FLOAT3, PROP.MP_NORMAL), ('Aspereza', F.CMOT_FLOAT1, PROP.MP_ROUGHNESS), ('Oclusao', F.CMOT_FLOAT1, PROP.MP_AMBIENT_OCCLUSION), ('Metal', F.CMOT_FLOAT1, PROP.MP_METALLIC), ('Passa', F.CMOT_FLOAT1, PROP.MP_OPACITY)] + ([('Espelho', F.CMOT_FLOAT1, PROP.MP_SPECULAR), ('Brilho', F.CMOT_FLOAT3, PROP.MP_EMISSIVE_COLOR)] if vivo else [])
    for n, q, _ in saidas:
        o = unreal.CustomOutput()
        o.set_editor_property('output_name', n)
        o.set_editor_property('output_type', q)
        fora.append(o)
    x.set_editor_property('inputs', ini)
    x.set_editor_property('additional_outputs', fora)
    x.set_editor_property('code', texto)
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    m.set_editor_property('subsurface_profile', perfil)
    m.set_editor_property('normal_curvature_to_roughness', True)  # de longe o relevo miúdo vira aspereza, em vez de cintilar
    for n, y, s in ligas:
        if not MEL.connect_material_expressions(y, s, x, n):
            erros.append(f'{nome}: o acabamento não recebeu {n}')
    for n, p in [('return', PROP.MP_BASE_COLOR)] + [(n, p) for n, _, p in saidas]:
        if not MEL.connect_material_property(x, n, p):
            erros.append(f'{nome}: o acabamento não ligou {n}')
    return x


def pele_do_lee():
    """M_Lee, M_Lee6 e M_Lee8: o Marcão do Mal e os portões dele. Quem veste é DKLutador e DKPalco, pelo nome"""
    pecas_do_lee()
    for quem in ('Lee', 'Lee6', 'Lee8'):
        fotos, rosto = fotos_de(quem, f'T_{quem}_'), fotos_de(quem, 'T_RostoMarco_')  # o rosto e o corpo têm cada um o seu relevo
        if not {'Cor', 'Normal', 'ORM'} <= set(fotos) or not {'Diffuse', 'Normal', 'ORM'} <= set(rosto):
            erros.append(f'M_{quem}: faltam as texturas')
            continue
        m, no = hlsl('M_' + quem, [], [], [('Aspereza', 1, PROP.MP_ROUGHNESS)], extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500)}, depois=f'Aspereza = Orm.g * {0.88 if quem == "Lee8" else 0.92}; return Pele;', liga=PROP.MP_BASE_COLOR, used_with_skeletal_mesh=True, used_with_morph_targets=True)
        acabamento(m, no, fotos, 'M_' + quem)
        MEL.recompile_material(m)
        E.save_asset('/Game/Materiais/M_' + quem)
        if rosto['Diffuse'].get_editor_property('compression_settings') != unreal.TextureCompressionSettings.TC_BC7:  # a compressão comum quebra o vermelho dos portões em quadradinhos
            rosto['Diffuse'].set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
            E.save_loaded_asset(rosto['Diffuse'])
        rosto_do_lee(quem, rosto)


TOM_DA_MAO = {'Lee': (1.44, 1.35, 1.26), 'Lee6': (1.85, 1.20, 1.33), 'Lee8': (1.94, 0.65, 0.78)}  # leva a foto das mãos (T_Marcao_Maos_Cor) à cor do rosto de cada portão, medidas uma contra a outra


def pecas_do_lee():
    """o que os três portões dividem: a íris calculada (materiais/iris.hlsl), a boca e os fios"""
    if not all(E.does_asset_exist('/Game/Materiais/' + a) for a in ('M_Boca', 'M_Pelo_Boris')):
        pecas_do_rosto()
    hlsl('M_Olho_Lee', ['iris'], [], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Pupila=1.0, Sangue=0.0, FechaD=0.0, FechaE=0.0, Arregala=0.0, Luz=0.0, Brasa=0.0), dict(Mira=(0, 0, 0, 0), IrisA=(0.064, 0.028, 0.0115, 0), IrisB=(0.027, 0.0115, 0.0058, 0)), liga=PROP.MP_BASE_COLOR, uvs=3, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)


def rosto_do_lee(quem, fotos):
    """M_Rosto_*, M_Cabelo_* e M_Mao_* de um portão, e cada um no seu lugar do modelo. Os números quem manda é DKLutador (Expressao) e DKPalco"""
    asp, ocl, esp, rel, bri, passa = ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Passa', 1, PROP.MP_OPACITY)
    corpo = dict(liga=PROP.MP_BASE_COLOR, uvs=2, used_with_skeletal_mesh=True, used_with_morph_targets=True)
    viva = dict(shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE, subsurface_profile=perfil_da_pele('SSP_Marcao', surface_albedo=unreal.LinearColor(0.90, 0.46, 0.32, 1), mean_free_path_color=unreal.LinearColor(1.0, 0.27, 0.13, 1), mean_free_path_distance=1.6, roughness0=0.74, roughness1=1.22, lobe_mix=0.78), normal_curvature_to_roughness=True)
    def pele(cor, normal, orm):
        return {'Foto': lambda m: foto(m, cor, 1500), 'Nb': lambda m: foto(m, normal, 1800), 'Orm': lambda m: foto(m, orm, 2100), 'Antes': em_repouso}
    luta, poros, rubra = dict(Dano=0.0, Queimado=0.0, Corte=0.0), [('tP', 'T_Detalhe_Pele_N')], 1 if quem == 'Lee8' else 0
    hlsl('M_Rosto_' + quem, ['rugas', 'pele_viva'], ['Fundo'], [asp, ocl, esp, rel, bri, passa], poros, dict(Raiva=0.0, Dor=0.0, Ergue=0.0, Fecha=0.0, Nariz=0.0, Riso=0.0, **luta), antes=f'const float Mede = 101.5, Rubra = {rubra}, Tinge = {0 if quem == "Lee" else 1};', extra=pele(fotos['Diffuse'], fotos['Normal'], fotos['ORM']), **corpo, **viva)
    hlsl('M_Cabelo_' + quem, ['cabelo_cacho'], [], [asp, ocl, esp, rel, bri], [], dict(Dano=0.0), extra=pele(fotos['Diffuse'], fotos['Normal'], fotos['ORM']), two_sided=True, **corpo)
    maos = [E.load_asset('/Game/Marcao_V2/Textures/T_Marcao_Maos_' + a) for a in ('Cor', 'Normal', 'ORM')]
    if not all(maos):
        erros.append(f'M_Mao_{quem}: faltam as texturas das mãos em Content/Marcao_V2/Textures')
        return
    hlsl('M_Mao_' + quem, ['pele_mao'], ['Fundo'], [asp, ocl, rel, bri, passa], poros, luta, antes='const float Mede = 216; const float3 Tom = float3(%g, %g, %g);' % TOM_DA_MAO[quem], extra=pele(*maos), **corpo, **viva)
    modelo = E.load_asset(f'/Game/{quem}/SK_{quem}')
    if not modelo:
        erros.append(f'{quem}: falta o modelo')
        return
    veste = {f'M_{quem}_Corpo': 'M_' + quem, 'M_Rosto_Marco': 'M_Rosto_' + quem, 'M_Cabelo_Lee': 'M_Cabelo_' + quem, 'M_Olho_Lee': 'M_Olho_Lee', 'M_Boca': 'M_Boca', 'M_Pelo_Boris': 'M_Pelo_Boris', 'M_Mao_Lee': 'M_Mao_' + quem}
    pecas, vistas = [], []
    for p in modelo.get_editor_property('materials'):  # cada peça vem como cópia: muda e devolve a lista inteira
        slot = str(p.get_editor_property('material_slot_name'))
        if slot in veste:
            p.set_editor_property('material_interface', E.load_asset('/Game/Materiais/' + veste[slot]))
            vistas.append(slot)
        pecas.append(p)
    modelo.set_editor_property('materials', pecas)
    if set(veste) - set(vistas):
        erros.append(f'{quem}: peças que não vieram no modelo: ' + ', '.join(sorted(set(veste) - set(vistas))))
    sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    for s in sub.list_sections(modelo, 0):  # fio e boca não fazem sombra; o olho faz, senão o sol entra por ele e atravessa a cabeça
        if str(s.material_slot_name) in ('M_Boca', 'M_Pelo_Boris'):
            sub.set_section_cast_shadow(modelo, 0, s.index, False)
            sub.set_section_visible_in_ray_tracing(modelo, 0, s.index, False)
    formas = expressoes_de(modelo)
    if len(formas) != 38 or 'jawOpen' not in formas:
        erros.append(f'{quem}: vieram {len(formas)} expressões, e são 38')
    guarda = E.load_asset(f'/Game/{quem}/Anim/Guarda')
    for osso in ('LeftEye', 'RightEye', 'LeftForeArmTwist', 'RightArmTwist', 'LeftHandThumb3', 'RightHandPinky3', 'FaixaA3', 'FaixaB3'):
        if guarda and not unreal.AnimationLibrary.does_bone_name_exist(guarda, osso):
            erros.append(f'{quem}: falta o osso {osso}')
    unreal.log(f'IMPORTAR: {quem} com {len(formas)} expressões e as peças ' + ', '.join(f'{s.material_slot_name}:{s.num_triangles}' for s in sub.list_sections(modelo, 0)))
    otimizar_rosto_lods(modelo, quem)
    E.save_asset(f'/Game/{quem}/SK_{quem}', only_if_is_dirty=False)


def longe_do_lee():
    """só as versões leves dos três corpos, para longe da câmera; não toca em pele nem em animação"""
    for quem in ('Lee', 'Lee6', 'Lee8'):
        modelo = E.load_asset(f'/Game/{quem}/SK_{quem}')
        if not modelo:
            erros.append(f'{quem}: falta o modelo')
            continue
        otimizar_rosto_lods(modelo, quem)
        E.save_asset(f'/Game/{quem}/SK_{quem}', only_if_is_dirty=False)


FINO = unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE  # pano, folha e capim: a luz atravessa


def pele_do_boris():
    """M_Boris: rosto 4K realista com poros e rugas, olhos 3D (Sharingan/Rinnegan), cabelo cacheado de fitas, expressões e movimento da roupa ao vento (WPO). Quem veste e mexe nos números é DKLutador"""
    fotos = fotos_de('Boris')
    corpo = E.load_asset('/Game/Boris/SK_Boris')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append('M_Boris: faltam o modelo ou as texturas do Boris')
        return
    pecas_do_rosto()
    m, no = hlsl('M_Boris', ['dano_corpo', 'pele_realista', 'olho_tempestade'], ['T', 'Fundo'], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], (), dict(Poder=0.0, FechaD=0.0, FechaE=0.0, Sangue=0.0, Boca=0.0, Raiva=0.0, Dor=0.0, Dano=0.0, Queimado=0.0, Corte=0.0), extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500), 'Antes': em_repouso}, liga=PROP.MP_BASE_COLOR, antes='#define ROSTO_NOVO 1', used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    acabamento(m, no, fotos, 'M_Boris', 'Boris')
    # WPO da roupa + facial no Vertex Shader (usa só nós válidos em VS)
    wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    wpo.set_editor_property('description', 'M_Boris Roupa Vento')
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', 'roupa_boris.hlsl'), encoding='utf-8') as f:
        wpo.set_editor_property('code', f.read())
    lugar = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1320)
    lugar.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    vento = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1560)
    vento.set_editor_property('parameter_name', 'Vento')
    vento.set_editor_property('default_value', unreal.LinearColor(1.8, 0.7, 0.0, 1.0))
    ventof = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1740)
    ventof.set_editor_property('parameter_name', 'VentoF')
    ventof.set_editor_property('default_value', 0.0)
    boca_w = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1860)
    boca_w.set_editor_property('parameter_name', 'Boca')
    boca_w.set_editor_property('default_value', 0.0)
    raiva_w = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1980)
    raiva_w.set_editor_property('parameter_name', 'Raiva')
    raiva_w.set_editor_property('default_value', 0.0)
    ligas_wpo = [
        ('T', MEL.create_material_expression(m, unreal.MaterialExpressionTime, -900, 1080), ''),
        ('Antes', MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -900, 1200), ''),
        ('Lugar', lugar, ''),
        ('Face', MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 1440), ''),
        ('Vento', vento, 'RGBA'),
        ('VentoF', ventof, ''),
        ('Boca', boca_w, ''),
        ('Raiva', raiva_w, ''),
    ]
    ini_wpo = []
    for n, _, _ in ligas_wpo:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini_wpo.append(i)
    wpo.set_editor_property('inputs', ini_wpo)
    for n, x, s in ligas_wpo:
        if not MEL.connect_material_expressions(x, s, wpo, n):
            erros.append(f'M_Boris WPO: não liguei {n}')
    if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
        erros.append('M_Boris: o vento da roupa não ligou')
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Boris')
    formas = expressoes_de(corpo)
    unreal.log(f'IMPORTAR: Boris com as expressões {formas} e as peças {[str(p.get_editor_property("material_slot_name")) for p in corpo.get_editor_property("materials")]}')
    if len(formas) < 8:
        erros.append('Boris: faltam expressões no modelo')
    pecas = []
    for p in corpo.get_editor_property('materials'):
        slot = str(p.get_editor_property('material_slot_name'))
        p.set_editor_property('material_interface', E.load_asset('/Game/Materiais/' + slot) if slot in ('M_Olho_Boris', 'M_Boca', 'M_Pelo_Boris', 'M_Cabelo_Boris') else m)
        pecas.append(p)
    corpo.set_editor_property('materials', pecas)
    vestiu = [p.get_editor_property('material_interface') for p in corpo.get_editor_property('materials')]
    if m not in vestiu:
        erros.append('M_Boris: o modelo não vestiu a pele')
    otimizar_rosto_lods(corpo, 'Boris')
    E.save_asset('/Game/Boris/SK_Boris', only_if_is_dirty=False)


IRIS = {'Raff': ((0.098, 0.043, 0.0165), (0.036, 0.0155, 0.0075)), 'Mario': ((0.235, 0.080, 0.018), (0.080, 0.018, 0.006)), 'Roveda': ((0.150, 0.270, 0.085), (0.026, 0.120, 0.048))}  # a cor da íris junto da pupila e na beira: castanho; âmbar escuro, que acende na luta; verde


def olho_real(quem):
    """M_Olho_Raff (materiais/iris.hlsl, a íris calculada, como a do Marcão do Mal) e M_Olho_Mario e M_Olho_Roveda (materiais/olho_real.hlsl): íris funda, reflexo do céu e linha d'água"""
    perto, beira = IRIS[quem]
    if quem == 'Raff':
        hlsl('M_Olho_Raff', ['iris'], [], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Pupila=1.0, Sangue=0.0, FechaD=0.0, FechaE=0.0, Arregala=0.0, Luz=0.0, Brasa=0.0), dict(Mira=(0, 0, 0, 0), IrisA=(*perto, 0), IrisB=(*beira, 0)), liga=PROP.MP_BASE_COLOR, uvs=3, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
        return E.load_asset('/Game/Materiais/M_Olho_Raff')
    hlsl('M_Olho_' + quem, ['olho_real'], ['T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Pupila=1.0, Sangue=0.0, Olhos=0.0, Luz=0.0), dict(Mira=(0, 0, 0, 0), IrisA=(*perto, 0), IrisB=(*beira, 0)), antes='#define OLHO_FRIO' if quem == 'Roveda' else '', has_pixel_animation=True, liga=PROP.MP_BASE_COLOR, uvs=3, used_with_skeletal_mesh=True, used_with_morph_targets=True)
    return E.load_asset('/Game/Materiais/M_Olho_' + quem)


def formas_de(corpo):
    return [str(x) for x in corpo.get_all_morph_target_names()] if hasattr(corpo, 'get_all_morph_target_names') else [x.get_name() for x in corpo.get_editor_property('morph_targets')]


def expressoes_de(corpo):
    """as formas do rosto; as da musculatura (Musculo_*) ficam de fora da conta"""
    return [x for x in formas_de(corpo) if not x.startswith('Musculo_')]


def vestir_rosto(corpo, quem, m, quantas=4, expressoes=8, veste={}):
    """Raff e Mario: cada peça do rosto com o material dela (o olho é o de cada um; veste: a peça que usa um material só dele), confere as expressões e faz os LODs"""
    olho = olho_real(quem)
    pecas = []
    for p in corpo.get_editor_property('materials'):
        slot = str(p.get_editor_property('material_slot_name'))
        p.set_editor_property('material_interface', olho if slot == 'M_Olho' else E.load_asset('/Game/Materiais/' + veste.get(slot, slot)) if slot in ('M_Boca', 'M_Pelo', 'M_Cabelo_Boris') else m)
        pecas.append(p)
    corpo.set_editor_property('materials', pecas)
    formas = expressoes_de(corpo)
    unreal.log(f'IMPORTAR: {quem} com as expressões {formas} e as peças {[str(p.get_editor_property("material_slot_name")) for p in pecas]}')
    if len(formas) < expressoes or len(pecas) < quantas:
        erros.append(f'{quem}: faltam expressões ou peças no modelo ({len(formas)} de {expressoes}, {len(pecas)} de {quantas})')
    otimizar_rosto_lods(corpo, quem)


def pele_do_raff():
    """M_Raff: o rosto novo (animar/corpo/raff/13_rosto.py), com olhos castanhos, boca e expressões, e a roupa ao vento/Ki (WPO). Quem mexe nos números é DKLutador"""
    fotos = fotos_de('Raff')
    corpo = E.load_asset('/Game/Raff/SK_Raff')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append('M_Raff: faltam o modelo ou as texturas do Raff')
        return
    for a in ('T_Rosto_Raff', 'T_Rosto_Raff_D', 'T_Rosto_Raff_R'):
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    if E.does_asset_exist('/Game/Materiais/M_Boca') and E.does_asset_exist('/Game/Materiais/M_Pelo'):
        pass  # a boca e as mechas são as mesmas do Dedos e do Boris
    else:
        pecas_do_rosto()
    c = '/Game/Materiais/M_Raff'
    m, no = hlsl('M_Raff', ['dano_corpo'], [], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], (), dict(Dano=0.0, Queimado=0.0, Corte=0.0), extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500), 'Antes': em_repouso}, depois='float tom = dot(Pele, float3(0.3, 0.59, 0.11)); float3 Base = lerp(Pele, float3(0.62, 0.38, 0.18) * (0.16 + 2.6 * tom), K.sv(0.12, 0.05, tom) * max(K.sv(168.0, 169.5, Antes.z), K.sv(-1.0, -2.5, Antes.y) * K.sv(156.5, 158.5, Antes.z))); /* a nuca raspada e o fundo do cabelo, louros como as mechas */ Base = lerp(Base, float3(0.60, 0.36, 0.165) * (0.17 + 2.4 * tom), K.sv(0.17, 0.06, tom) * K.sv(148.0, 149.5, Antes.z) * K.sv(162.4, 161.2, Antes.z) * K.sv(lerp(0.8, 2.4, K.sv(157.0, 160.0, Antes.z)), lerp(1.8, 3.4, K.sv(157.0, 160.0, Antes.z)), Antes.y) * K.sv(8.4, 7.9, abs(Antes.x))); /* a barba dos lados, loira como os fios que nascem nela */ float asp = Orm.g; float3 cor = DanoCorpo.Aplicar(Base, Antes, Dano, Queimado, Corte, 0.0, asp); Brilho = 0; Aspereza = asp; return cor;', liga=PROP.MP_BASE_COLOR, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    acabamento(m, no, fotos, 'M_Raff', 'Raff')
    wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    wpo.set_editor_property('description', 'M_Raff Roupa Vento')
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', 'roupa_raff.hlsl'), encoding='utf-8') as f:
        wpo.set_editor_property('code', f.read())
    lugar = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1320)
    lugar.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    vento = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1560)
    vento.set_editor_property('parameter_name', 'Vento')
    vento.set_editor_property('default_value', unreal.LinearColor(1.8, 0.7, 0.0, 1.0))
    ventof = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1740)
    ventof.set_editor_property('parameter_name', 'VentoF')
    ventof.set_editor_property('default_value', 0.0)
    boca_w = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1860)
    boca_w.set_editor_property('parameter_name', 'Boca')
    boca_w.set_editor_property('default_value', 0.0)
    raiva_w = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1980)
    raiva_w.set_editor_property('parameter_name', 'Raiva')
    raiva_w.set_editor_property('default_value', 0.0)
    ligas_wpo = [
        ('T', MEL.create_material_expression(m, unreal.MaterialExpressionTime, -900, 1080), ''),
        ('Antes', MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -900, 1200), ''),
        ('Lugar', lugar, ''),
        ('Face', MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 1440), ''),
        ('Vento', vento, 'RGBA'),
        ('VentoF', ventof, ''),
        ('Boca', boca_w, ''),
        ('Raiva', raiva_w, ''),
    ]
    ini_wpo = []
    for n, _, _ in ligas_wpo:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini_wpo.append(i)
    wpo.set_editor_property('inputs', ini_wpo)
    for n, x, s in ligas_wpo:
        if not MEL.connect_material_expressions(x, s, wpo, n):
            erros.append(f'M_Raff WPO: não liguei {n}')
    if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
        erros.append('M_Raff: o vento da roupa não ligou')
    MEL.recompile_material(m)
    E.save_asset(c)
    asp, ocl, esp = ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR)
    hlsl('M_Pelo_Raff', ['pelo'], [], [asp, ocl, esp], [], dict(Grisalho=0.0, Escuro=0.0, Louro=1.0), two_sided=True, liga=PROP.MP_BASE_COLOR, uvs=2, used_with_skeletal_mesh=True, used_with_morph_targets=True)  # barba, bigode e sobrancelha loiros
    vestir_rosto(corpo, 'Raff', m, 5, 38, {'M_Pelo': 'M_Pelo_Raff'})
    E.save_asset('/Game/Raff/SK_Raff', only_if_is_dirty=False)


def olho_do_lendario():
    for a in ('T_Rosto_Lendario', 'T_Rosto_Lendario_D', 'T_Rosto_Lendario_R'):
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    hlsl('M_Olho_Lendario', ['olho_lendario'], ['T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Poder=0.0, Luz=0.0), liga=PROP.MP_BASE_COLOR, uvs=2, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)


def pele_do_lendario():
    """M_Lendario: o Raff transformado, com o rosto novo, os olhos brancos que pulsam em verde (M_Olho_Lendario), o cabelo aceso e a roupa ao vento. Quem veste é DKLutador, no clarão da transformação"""
    fotos = fotos_de('Lendario')
    corpo = E.load_asset('/Game/Lendario/SK_Lendario')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append('M_Lendario: faltam o modelo ou as texturas')
        return
    if E.does_asset_exist('/Game/Materiais/M_Boca') and E.does_asset_exist('/Game/Materiais/M_Pelo'):
        olho_do_lendario()  # a boca e os pelos são os mesmos do Dedos: não precisa mexer neles
    else:
        pecas_do_rosto()
    m, no = hlsl('M_Lendario', ['dano_corpo'], ['T'], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], (), dict(Poder=0.0, Dano=0.0, Queimado=0.0, Corte=0.0), extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500), 'Antes': em_repouso},
                 depois=le_material('cabelo_lendario').join(('float asp = Orm.g; Brilho = 0; float3 cor = DanoCorpo.Aplicar(Pele, Antes, Dano, Queimado, Corte, 0.0, asp);\n', '\nAspereza = asp; return cor;')), liga=PROP.MP_BASE_COLOR, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    acabamento(m, no, fotos, 'M_Lendario', 'Lendario')
    wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    wpo.set_editor_property('description', 'M_Lendario Roupa Vento')
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    wpo.set_editor_property('code', '#define MAOS 34.0, 41.0\n#define BOTAS 38.0, 45.0\n' + le_material('roupa_raff'))  # a saia dele é mais larga, e a caneleira, mais alta
    lugar = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1320)
    lugar.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    vento = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1560)
    vento.set_editor_property('parameter_name', 'Vento')
    vento.set_editor_property('default_value', unreal.LinearColor(1.8, 0.7, 0.0, 1.0))
    ligas = [('T', MEL.create_material_expression(m, unreal.MaterialExpressionTime, -900, 1080), ''), ('Antes', MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -900, 1200), ''), ('Lugar', lugar, ''),
             ('Face', MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 1440), ''), ('Vento', vento, 'RGBA'), ('VentoF', parametro(m, 'VentoF', 0.0, 1740), ''), ('Boca', constante(m, 0.0), ''), ('Raiva', constante(m, 0.0), '')]
    entra = []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        entra.append(i)
    wpo.set_editor_property('inputs', entra)
    for n, x, s in ligas:
        if not MEL.connect_material_expressions(x, s, wpo, n):
            erros.append(f'M_Lendario WPO: não liguei {n}')
    if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
        erros.append('M_Lendario: o vento da roupa não ligou')
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Lendario')
    formas = expressoes_de(corpo)
    pecas = []
    for p in corpo.get_editor_property('materials'):
        slot = str(p.get_editor_property('material_slot_name'))
        p.set_editor_property('material_interface', E.load_asset('/Game/Materiais/' + slot) if slot in ('M_Olho_Lendario', 'M_Boca', 'M_Pelo') else m)
        pecas.append(p)
    corpo.set_editor_property('materials', pecas)
    unreal.log(f'IMPORTAR: Lendario com as expressões {formas} e as peças {[str(p.get_editor_property("material_slot_name")) for p in pecas]}')
    if len(formas) < 8 or len(pecas) < 4:
        erros.append('Lendario: faltam expressões ou peças no modelo')
    otimizar_rosto_lods(corpo, 'Lendario')
    E.save_asset('/Game/Lendario/SK_Lendario', only_if_is_dirty=False)


def le_material(nome):
    with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', nome + '.hlsl'), encoding='utf-8') as f:
        return f.read()


def pele_do_mario():
    """M_Mario: o rosto novo (animar/corpo/mario/13_rosto.py), com a pele viva do Raff, a luz do fogo na beira e a roupa ao vento (WPO). Quem mexe nos números é DKLutador"""
    fotos = fotos_de('Mario')
    corpo = E.load_asset('/Game/Mario/SK_Mario')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append('M_Mario: faltam o modelo ou as texturas do Mario')
        return
    for a in ('T_Rosto_Mario', 'T_Rosto_Mario_D', 'T_Rosto_Mario_R'):
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    m, no = hlsl('M_Mario', ['pele_mario'], ['T', 'Face', 'Olhar'], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], (), dict(Chama=0.0), extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500), 'Antes': em_repouso}, liga=PROP.MP_BASE_COLOR, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    acabamento(m, no, fotos, 'M_Mario', 'Mario')
    wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    wpo.set_editor_property('description', 'M_Mario Roupa Vento')
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', 'roupa_mario.hlsl'), encoding='utf-8') as f:
        wpo.set_editor_property('code', f.read())
    lugar = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1320)
    lugar.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    vento = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1560)
    vento.set_editor_property('parameter_name', 'Vento')
    vento.set_editor_property('default_value', unreal.LinearColor(1.8, 0.7, 0.0, 1.0))
    ligas = [('T', MEL.create_material_expression(m, unreal.MaterialExpressionTime, -900, 1080), ''), ('Antes', MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -900, 1200), ''),
             ('Lugar', lugar, ''), ('Face', MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 1440), ''), ('Vento', vento, 'RGBA')]
    for i, n in enumerate(('VentoF', 'Boca', 'Raiva')):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1740 + i * 120)
        x.set_editor_property('parameter_name', n)
        x.set_editor_property('default_value', 0.0)
        ligas.append((n, x, ''))
    ini = []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    wpo.set_editor_property('inputs', ini)
    for n, x, s in ligas:
        if not MEL.connect_material_expressions(x, s, wpo, n):
            erros.append(f'M_Mario WPO: não liguei {n}')
    if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
        erros.append('M_Mario: o vento da roupa não ligou')
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Mario')
    if not all(E.does_asset_exist('/Game/Materiais/' + n) for n in ('M_Boca', 'M_Pelo')):
        pecas_do_rosto()
    vestir_rosto(corpo, 'Mario', m, 5, 38)
    E.save_asset('/Game/Mario/SK_Mario', only_if_is_dirty=False)


def panos_do_mario():
    """a capa e a espada dele: M_Capa_Mario (quem a sacode é DKManto) e M_Espada_Mario, que veste também a bainha"""
    for a in ('T_Capa_Mario', 'T_Capa_Mario_N', 'T_Capa_Mario_ARM', 'T_Espada_Mario', 'T_Espada_Mario_N', 'T_Espada_Mario_ARM', 'T_Espada_Mario_E'):
        if 'mario' in partes or not E.does_asset_exist('/Game/Arena/' + a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    hlsl('M_Capa_Mario', ['capa_mario'], ['Face', 'Olhar', 'T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Relevo', 3, PROP.MP_NORMAL), ('Passa', 3, PROP.MP_SUBSURFACE_COLOR)],
         [('tCor', 'T_Capa_Mario'), ('tNor', 'T_Capa_Mario_N'), ('tArm', 'T_Capa_Mario_ARM')], dict(Chama=0.0, Cobre=0.0), uvs=1, liga=PROP.MP_BASE_COLOR, two_sided=True, shading_model=FINO)
    m, _ = hlsl('M_Espada_Mario', ['espada_mario'], ['T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Metal', 1, PROP.MP_METALLIC), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Relevo', 3, PROP.MP_NORMAL)],
                [('tCor', 'T_Espada_Mario'), ('tNor', 'T_Espada_Mario_N'), ('tArm', 'T_Espada_Mario_ARM'), ('tBrasa', 'T_Espada_Mario_E')], dict(Forca=0.0), dict(Cor=(1.0, 0.16, 0.02, 1.0)), uvs=1, liga=PROP.MP_BASE_COLOR)
    for peca in ('SM_Espada', 'SM_Bainha'):
        o = E.load_asset('/Game/Mario/' + peca)
        if not o:
            erros.append(f'Mario: {peca} não entrou')
            continue
        for i in range(len(o.get_editor_property('static_materials'))):
            o.set_material(i, m)
        E.save_asset('/Game/Mario/' + peca, only_if_is_dirty=False)


def pele_do_roveda():
    """M_Roveda: o rosto novo (animar/corpo/roveda/13_rosto.py), com a pele viva do Raff, a armadura de metal e as abas do casaco ao vento (WPO). Quem mexe nos números é DKLutador"""
    fotos = fotos_de('Roveda')
    corpo = E.load_asset('/Game/Roveda/SK_Roveda')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append('M_Roveda: faltam o modelo ou as texturas do Roveda')
        return
    for a in ('T_Rosto_Roveda', 'T_Rosto_Roveda_D', 'T_Rosto_Roveda_R'):
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    m, no = hlsl('M_Roveda', [], [], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500)}, depois='Brilho = 0; Aspereza = clamp(Orm.g, 0.26, 0.95); return Pele;', liga=PROP.MP_BASE_COLOR, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    acabamento(m, no, fotos, 'M_Roveda', 'Roveda')
    wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    wpo.set_editor_property('description', 'M_Roveda Roupa Vento')
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    wpo.set_editor_property('code', le_material('roupa_roveda'))
    lugar = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1320)
    lugar.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    vento = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1560)
    vento.set_editor_property('parameter_name', 'Vento')
    vento.set_editor_property('default_value', unreal.LinearColor(1.8, 0.7, 0.0, 1.0))
    ligas = [('T', MEL.create_material_expression(m, unreal.MaterialExpressionTime, -900, 1080), ''), ('Antes', MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -900, 1200), ''),
             ('Lugar', lugar, ''), ('Face', MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 1440), ''), ('Vento', vento, 'RGBA')]
    ligas += [(n, parametro(m, n, 0.0, 1740 + i * 120), '') for i, n in enumerate(('VentoF', 'Boca', 'Raiva'))]
    ini = []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    wpo.set_editor_property('inputs', ini)
    for n, x, s in ligas:
        if not MEL.connect_material_expressions(x, s, wpo, n):
            erros.append(f'M_Roveda WPO: não liguei {n}')
    if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
        erros.append('M_Roveda: o vento da roupa não ligou')
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Roveda')
    if not all(E.does_asset_exist('/Game/Materiais/' + n) for n in ('M_Boca', 'M_Pelo')):
        pecas_do_rosto()
    vestir_rosto(corpo, 'Roveda', m, 5, 38)
    E.save_asset('/Game/Roveda/SK_Roveda', only_if_is_dirty=False)


def panos_do_roveda():
    """a capa, as vinte placas do capacete e o ferro dele: M_Capa_Roveda (quem a sacode é DKCapa), M_Capacete_Roveda (DKLutador, Capacete) e M_Ferro (DKMetal)"""
    for a in [f'T_{x}{y}' for x in ('Capa_Roveda', 'Capacete_Roveda', 'Ferro') for y in ('', '_N', '_ARM')] + ['T_Detalhe_Pano_N']:
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    for f in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'SM_Capacete_Roveda_*.glb')) + glob.glob(os.path.join(FONTE, 'Arena', 'SM_Ferro_*.glb'))):
        if 'roveda_formas' in partes or not E.does_asset_exist('/Game/Arena/' + os.path.basename(f)[:-4]):
            forma(f, 'Capacete' in f)  # o capacete sem Nanite: a geada e a sombra o cobrem com outro material
    def jogo(a):
        return [('tCor', a), ('tNor', a + '_N'), ('tArm', a + '_ARM')]
    asp, ocl, bri, rel, met = ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Relevo', 3, PROP.MP_NORMAL), ('Metal', 1, PROP.MP_METALLIC)
    hlsl('M_Capa_Roveda', ['capa_roveda'], ['Face', 'Olhar', 'Fundo'], [asp, ocl, bri, rel, ('Passa', 3, PROP.MP_SUBSURFACE_COLOR)], jogo('T_Capa_Roveda') + [('tF', 'T_Detalhe_Pano_N')], dict(Cobre=0.0), uvs=1, liga=PROP.MP_BASE_COLOR, two_sided=True, shading_model=FINO)
    capacete, _ = hlsl('M_Capacete_Roveda', ['capacete_roveda'], [], [asp, ocl, bri, rel, met], jogo('T_Capacete_Roveda'), dict(Dano=0.0, Carvao=0.0), uvs=1, liga=PROP.MP_BASE_COLOR)
    ferro, _ = hlsl('M_Ferro', ['ferro'], [], [asp, ocl, bri, rel, met], jogo('T_Ferro'), uvs=1, extra={'Quem': por_peca(3)}, liga=PROP.MP_BASE_COLOR, used_with_instanced_static_meshes=True)
    for nome, m in [(f'SM_Capacete_Roveda_{i:02d}', capacete) for i in range(20)] + [('SM_Ferro_' + x, ferro) for x in ('Lamina', 'Placa', 'Viga', 'Ponta', 'Torrao', 'Elo', 'Verga')]:
        o = E.load_asset('/Game/Arena/' + nome)
        if not o:
            erros.append(f'Roveda: {nome} não entrou')
            continue
        for i in range(len(o.get_editor_property('static_materials'))):
            o.set_material(i, m)
        E.save_asset('/Game/Arena/' + nome, only_if_is_dirty=False)
    compilou('M_Capa_Roveda', 'M_Capacete_Roveda', 'M_Ferro')


def pele_do_marcao():
    """M_Marcao: pele/cabelo realista, lip-sync e expressões faciais para o Marcão"""
    fotos = fotos_de('Marcao')
    corpo = E.load_asset('/Game/Marcao/SK_Marcao')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append('M_Marcao: faltam o modelo ou as texturas do Marcão')
        return
    c = '/Game/Materiais/M_Marcao'
    m, no = hlsl('M_Marcao', ['dano_corpo', 'pele_realista'], [], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], (), dict(Boca=0.0, Raiva=0.0, Dor=0.0, Dano=0.0, Queimado=0.0, Corte=0.0), extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500), 'Antes': em_repouso}, depois='float asp = Orm.g; float3 luz = 0; float3 cor = DanoCorpo.Aplicar(Pele, Antes, Dano, Queimado, Corte, 0.0, asp); cor = RostoReal.Aplicar(cor, Antes, Boca, Raiva, Dor, asp, luz); Brilho = luz; Aspereza = asp; return cor;', liga=PROP.MP_BASE_COLOR, used_with_skeletal_mesh=True, has_pixel_animation=True)
    acabamento(m, no, fotos, 'M_Marcao')
    ligar_rosto_wpo(m, 'M_Marcao')
    MEL.recompile_material(m)
    E.save_asset(c)
    pecas = []
    for p in corpo.get_editor_property('materials'):
        p.set_editor_property('material_interface', m)
        pecas.append(p)
    corpo.set_editor_property('materials', pecas)
    E.save_asset('/Game/Marcao/SK_Marcao', only_if_is_dirty=False)


def mover(de, para):
    if de == para:
        return
    if E.does_asset_exist(para):
        E.delete_asset(para)
    if not E.rename_asset(de, para):
        erros.append(f'não consegui mover {de} para {para}')


def espada(quem):
    """a espada e a bainha dele, de Fonte/Modelos/SM_<peça>_<quem>.glb; quem não tem espada própria usa a antiga, sem nome"""
    pasta = '/Game/' + quem
    for peca in ('SM_Espada', 'SM_Bainha'):
        dela = os.path.join(FONTE, 'Modelos', f'{peca}_{quem}.glb')
        if E.does_directory_exist(f'{pasta}/{peca}_Bruto'):  # senão ficam os materiais do modelo antigo
            E.delete_directory(f'{pasta}/{peca}_Bruto')
        importar([dela if os.path.exists(dela) else os.path.join(FONTE, 'Modelos', peca + '.glb')], f'{pasta}/{peca}_Bruto')
        for c in E.list_assets(f'{pasta}/{peca}_Bruto', recursive=True):
            if isinstance(E.load_asset(c.split('.')[0]), unreal.StaticMesh):
                mover(c.split('.')[0], f'{pasta}/{peca}')
        if not E.does_asset_exist(f'{pasta}/{peca}'):
            erros.append(f'{quem}: {peca} não entrou')
    espada_sem_nanite(quem)
    if quem == 'Boris':
        espada_do_boris()


def espada_sem_nanite(quem):
    """o importador liga o Nanite, mas nem os materiais da espada nem a geada que a cobre servem para ele: no jogo empacotado ela sairia com o material cinza padrão"""
    for peca in ('SM_Espada', 'SM_Bainha'):
        o = E.load_asset(f'/Game/{quem}/{peca}')
        if not o:
            erros.append(f'{quem}: falta {peca}')
            continue
        n = o.get_editor_property('nanite_settings')
        n.set_editor_property('enabled', False)
        o.set_editor_property('nanite_settings', n)
        E.save_asset(f'/Game/{quem}/{peca}', only_if_is_dirty=False)
        unreal.log(f'IMPORTAR: {quem} {peca}, {o.get_num_triangles(0)} triângulos, nanite {o.get_editor_property("nanite_settings").get_editor_property("enabled")}')


def espada_do_boris():
    """M_Espada_Boris, do cabo e da bainha, e M_Aco, da lâmina. O modelo e a pintura: Ferramentas/animar/corpo/boris/espada.py e espada_textura.py"""
    for a in ('T_Espada_Boris', 'T_Espada_Boris_N', 'T_Espada_Boris_ARM'):
        textura(os.path.join(FONTE, 'Arena', a + '.png'))
    m, _ = hlsl('M_Espada_Boris', ['espada_boris'], [], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Metal', 1, PROP.MP_METALLIC), ('Relevo', 3, PROP.MP_NORMAL)],
                [('tCor', 'T_Espada_Boris'), ('tNor', 'T_Espada_Boris_N'), ('tArm', 'T_Espada_Boris_ARM')], uvs=1, liga=PROP.MP_BASE_COLOR)
    material_do_aco()
    aco = E.load_asset('/Game/Materiais/M_Aco')
    for peca in ('SM_Espada', 'SM_Bainha'):
        o = E.load_asset('/Game/Boris/' + peca)
        nomes = [str(s.get_editor_property('material_slot_name')) for s in o.get_editor_property('static_materials')]
        for i, nome in enumerate(nomes):
            o.set_material(i, aco if nome == 'M_Espada_Aco' else m)
        E.save_asset('/Game/Boris/' + peca, only_if_is_dirty=False)
        unreal.log(f'IMPORTAR: Boris {peca}, materiais {nomes}')
        if peca == 'SM_Espada' and 'M_Espada_Aco' not in nomes:  # DKLutador procura a lâmina por este nome, para acendê-la
            erros.append('Boris: a lâmina perdeu o nome M_Espada_Aco')


def lutador(quem):
    """modelo e animações de Fonte/Modelos/SK_<quem>.glb, feito por Ferramentas/animar"""
    pasta = '/Game/' + quem
    with open(os.path.join(FONTE, 'Modelos', f'SK_{quem}.glb'), 'rb') as f:
        n = struct.unpack('<I', f.read(20)[12:16])[0]
        glb = json.loads(f.read(n))
    nomes = [a['name'] for a in glb['animations']]
    if quem in ('Dedos', 'Soberano') and E.does_asset_exist('/Game/Materiais/M_' + quem):  # usa as texturas que vão sair; pele_do_dedos faz de novo
        E.delete_asset('/Game/Materiais/M_' + quem)
    if quem in ('Dedos', 'Soberano') and E.does_asset_exist('/Game/Materiais/M_Rosto_Soberano'):  # este usa o relevo do Dedos
        E.delete_asset('/Game/Materiais/M_Rosto_Soberano')
    if quem == 'Boris' and E.does_asset_exist('/Game/Materiais/M_Boris'):  # idem, com pele_do_boris
        E.delete_asset('/Game/Materiais/M_Boris')
    if quem == 'Marcao' and E.does_asset_exist('/Game/Materiais/M_Marcao'):  # idem, com pele_do_marcao
        E.delete_asset('/Game/Materiais/M_Marcao')
    if quem == 'Mario' and E.does_asset_exist('/Game/Materiais/M_Mario'):  # idem, com pele_do_mario
        E.delete_asset('/Game/Materiais/M_Mario')
    if quem == 'Roveda' and E.does_asset_exist('/Game/Materiais/M_Roveda'):  # idem, com pele_do_roveda
        E.delete_asset('/Game/Materiais/M_Roveda')
    if quem == 'Raff' and E.does_asset_exist('/Game/Materiais/M_Raff'):  # idem, com pele_do_raff
        E.delete_asset('/Game/Materiais/M_Raff')
    if quem in ('Lee', 'Lee6', 'Lee8', 'Lendario') and E.does_asset_exist('/Game/Materiais/M_' + quem):  # idem, com pele_do_lee e pele_do_lendario
        E.delete_asset('/Game/Materiais/M_' + quem)
    for m in ('M_Rosto_' + quem, 'M_Cabelo_' + quem) if quem in ('Lee', 'Lee6', 'Lee8') else ():  # estes usam a foto do rosto, que também vai sair
        if E.does_asset_exist('/Game/Materiais/' + m):
            E.delete_asset('/Game/Materiais/' + m)
    if E.does_directory_exist(pasta):
        E.delete_directory(pasta)
    importar([os.path.join(FONTE, 'Modelos', f'SK_{quem}.glb')], pasta + '/Bruto')
    achadas = {}
    for c in E.list_assets(pasta + '/Bruto', recursive=True):
        c = c.split('.')[0]
        o = E.load_asset(c)
        if isinstance(o, unreal.SkeletalMesh):
            mover(c, f'{pasta}/SK_{quem}')
        elif isinstance(o, unreal.AnimSequence):
            curto = c.rsplit('/', 1)[1]
            # o importador cola o nome do arquivo na frente: SK_DedosAr_Jab. Tem de bater inteiro, senão Ar_Jab vira Jab
            nome = curto.removeprefix('SK_' + quem).lstrip('_')
            if nome in nomes:
                achadas[nome] = c
    for nome, c in achadas.items():
        mover(c, f'{pasta}/Anim/{nome}')
    faltam = sorted(set(nomes) - set(achadas))
    if faltam:
        erros.append(f'{quem}: animações que não entraram: ' + ', '.join(faltam))
    if not E.does_asset_exist(f'{pasta}/SK_{quem}'):
        erros.append(f'{quem}: o modelo não entrou')
    if any(n['name'] == 'Bainha' for n in glb['nodes']):
        guarda = E.load_asset(pasta + '/Anim/Guarda')
        for osso in ('EspadaMao', 'Bainha'):
            if not unreal.AnimationLibrary.does_bone_name_exist(guarda, osso):
                erros.append(f'{quem}: falta o osso {osso}')
        espada(quem)
    unreal.log(f'Lutador {quem}: {len(achadas)} de {len(nomes)} animações')


COM_MUSCULO = ('Raff', 'Lendario', 'Dedos', 'Soberano', 'Mario', 'Roveda', 'Boris', 'Lee', 'Lee6', 'Lee8')


def musculos(quem):
    """a musculatura que se mexe (Source/Darkatos/DKMusculo.h): o osso do deltoide, os pesos em volta dele e as formas Musculo_*, de Fonte/Musculos/<quem>.bin, feito por Ferramentas/animar/musculos/gerar.py. Não reimporta o modelo nem as animações"""
    corpo = E.load_asset(f'/Game/{quem}/SK_{quem}')
    if not corpo:
        erros.append(f'{quem}: falta o modelo')
        return
    sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)

    def de_longe():
        return [[(str(s.material_slot_name), s.settings.cast_shadow) for s in sub.list_sections(corpo, i)] for i in range(sub.get_lod_count(corpo))]
    antes, longe = expressoes_de(corpo), de_longe()
    arquivo = os.path.join(FONTE, 'Musculos', ('Lee' if quem in ('Lee6', 'Lee8') else quem) + '.bin')  # os portões têm a malha do Lee
    fez = str(unreal.DKMusculos.vestir(corpo, arquivo))
    if fez.startswith('ERRO'):
        erros.append(f'{quem}: a musculatura não entrou: {fez}')
        return
    for p in corpo.get_editor_property('materials'):  # sem esta marca o material não acompanha a forma no jogo empacotado
        m = p.get_editor_property('material_interface')
        m = m.get_base_material() if m else None
        if m and not m.get_editor_property('used_with_morph_targets'):
            m.set_editor_property('used_with_morph_targets', True)
            MEL.recompile_material(m)
            E.save_loaded_asset(m)
    # vestir já refez as versões de longe, com os ajustes que o modelo guarda; refazer de novo são mais uns quatro minutos
    if len(longe) < 4 or de_longe() != longe:
        otimizar_rosto_lods(corpo, quem)
    unreal.log(f'IMPORTAR: {quem}, triângulos de perto para longe: ' + ', '.join(str(sum(s.num_triangles for s in sub.list_sections(corpo, i))) for i in range(sub.get_lod_count(corpo))))
    with open(arquivo, 'rb') as f:
        pedidas = {x['nome'] for x in json.loads(f.read(struct.unpack('<I', f.read(8)[4:])[0]))['formas']}
    faltam = pedidas - set(formas_de(corpo))
    if faltam:
        erros.append(f'{quem}: formas de músculo que não entraram: ' + ', '.join(sorted(faltam)))
    if sorted(antes) != sorted(expressoes_de(corpo)):
        erros.append(f'{quem}: as expressões do rosto mudaram ao pôr a musculatura')
    E.save_loaded_asset(corpo, only_if_is_dirty=False)
    E.save_loaded_asset(corpo.get_editor_property('skeleton'), only_if_is_dirty=False)
    unreal.log(f'IMPORTAR: {quem} com musculatura: {fez}')


def chaves(quem, nome):
    """osso: giros do clipe em Fonte/Modelos/SK_<quem>.glb, já no jeito do Unreal"""
    with open(os.path.join(FONTE, 'Modelos', f'SK_{quem}.glb'), 'rb') as f:
        n = struct.unpack('<I', f.read(20)[12:16])[0]
        glb = json.loads(f.read(n))
        f.read(8)
        dados = f.read()
    anim = next(a for a in glb['animations'] if a['name'] == nome)
    saida = {}
    for c in anim['channels']:
        if c['target']['path'] == 'rotation':
            a = glb['accessors'][anim['samplers'][c['sampler']]['output']]
            de = glb['bufferViews'][a['bufferView']].get('byteOffset', 0) + a.get('byteOffset', 0)
            v = struct.unpack_from(f'<{a["count"] * 4}f', dados, de)
            saida[glb['nodes'][c['target']['node']]['name']] = [unreal.Quat(v[i], v[i + 2], v[i + 1], -v[i + 3]) for i in range(0, len(v), 4)]
    return saida


def entre(q, i):
    """o giro na posição i, que pode cair entre duas chaves"""
    a, b, u = q[int(i)], q[min(int(i) + 1, len(q) - 1)], i - int(i)
    s = -u if a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 else u
    v = [getattr(a, k) * (1 - u) + getattr(b, k) * s for k in 'xyzw']
    m = sum(x * x for x in v) ** 0.5
    return unreal.Quat(*(x / m for x in v))


def clipe(quem, nome):
    """troca as chaves de giro dos ossos que mudaram num clipe que já está no projeto"""
    A = unreal.AnimationLibrary
    pose = lambda s, osso, t: A.get_bone_pose_for_time(s, osso, t, False)
    longe = lambda a, b: 1 - abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)
    # a conta dos eixos tem de bater com a do importador: confere na guarda, que ninguém mexeu
    guarda = E.load_asset(f'/Game/{quem}/Anim/Guarda')
    tortos = [o for o, q in chaves(quem, 'Guarda').items() if longe(pose(guarda, o, 0.0).rotation, q[0]) > 1e-4]
    if tortos:
        erros.append(f'{quem}/{nome}: os eixos não batem em ' + ', '.join(tortos))
        return
    s = E.load_asset(f'/Game/{quem}/Anim/{nome}')
    n = A.get_num_keys(s)
    dura = s.get_play_length()
    mudou = []
    for osso, q in chaves(quem, nome).items():
        if n > 1 and (len(q) == 2 or osso[-1].isdigit() and 'Hand' in osso):  # os dedos têm poucas chaves no modelo
            q = [entre(q, i * (len(q) - 1) / (n - 1)) for i in range(n)]
        if n < 2 or (len(q) - 1) % (n - 1):
            erros.append(f'{quem}/{nome}: {len(q)} chaves no modelo e {n} no projeto')
            return
        q = q[::(len(q) - 1) // (n - 1)]  # o modelo vem a 60 quadros por segundo e o projeto guarda a 30
        t = pose(s, osso, 0.0)
        if any(longe(pose(s, osso, dura * i / (n - 1)).rotation, q[i]) > 1e-5 for i in {k * (n - 1) // 12 for k in range(13)}):
            if not s.controller.set_bone_track_keys(osso, [t.translation] * n, q, [t.scale3d] * n, False):
                erros.append(f'{quem}/{nome}: não troquei {osso}')
            elif max(longe(pose(s, osso, 0.0).rotation, q[0]), longe(pose(s, osso, dura).rotation, q[-1])) > 1e-4:
                erros.append(f'{quem}/{nome}: {osso} não ficou como no modelo')
            mudou.append(osso)
    E.save_loaded_asset(s, False)
    unreal.log(f'Clipe {quem}/{nome}: mudaram ' + (', '.join(mudou) or 'nenhum'))


def relevo(quem):
    """o mapa de relevo dos lutadores já vem com o verde para baixo, como o Unreal usa; o importador supõe o contrário e inverte, e aí a luz quebra nas emendas do rosto. Os do Lee são a exceção: vêm com o verde para cima (medido pela derivada cruzada da imagem) e precisam dessa inversão"""
    vira = quem.startswith('Lee')
    for c in E.list_assets(f'/Game/{quem}/Bruto', recursive=True):
        o = E.load_asset(c.split('.')[0])
        if isinstance(o, unreal.Texture2D) and o.get_name().endswith('_Normal') and o.get_editor_property('flip_green_channel') != vira:
            o.set_editor_property('flip_green_channel', vira)
            E.save_loaded_asset(o)


def foto(m, t, y):
    """a textura t dentro do material, lida do jeito em que ela foi gravada"""
    x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -1000, y)
    x.set_editor_property('texture', t)
    S, C = unreal.MaterialSamplerType, unreal.TextureCompressionSettings
    c = t.get_editor_property('compression_settings')
    x.set_editor_property('sampler_type', S.SAMPLERTYPE_NORMAL if c == C.TC_NORMALMAP else S.SAMPLERTYPE_MASKS if c == C.TC_MASKS else S.SAMPLERTYPE_COLOR if t.get_editor_property('srgb') else S.SAMPLERTYPE_LINEAR_COLOR)
    return x


def fotos_de(quem, comeco=''):
    """as texturas que vieram dentro do modelo: Cor, Normal e ORM. comeco: só as que têm esse nome, quando o modelo traz mais de um jogo delas"""
    fotos = {}
    for c in E.list_assets(f'/Game/{quem}/Bruto', recursive=True):
        o = E.load_asset(c.split('.')[0])
        if isinstance(o, unreal.Texture2D) and o.get_name().startswith(comeco):
            fotos[o.get_name().rsplit('_', 1)[1]] = o
    return fotos


def queimar_ao_sol(m, x, no, nova):
    """a última camada de M_Dedos_Sol e M_Soberano_Sol, que só vestem na transformação (materiais/queima.hlsl). x: o acabamento; no: a pele com calor; nova: é a roupa de baixo"""
    F = unreal.CustomMaterialOutputType
    antes = next(e for e in MEL.get_inputs_for_material_expression(m, x) if isinstance(e, unreal.MaterialExpressionVertexInterpolator))  # o mesmo do acabamento: com mais um, não cabe no que o vértice manda ao pixel
    q = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, 700, 0)
    q.set_editor_property('description', 'Queima ao sol')
    q.set_editor_property('output_type', F.CMOT_FLOAT3)
    q.set_editor_property('code', f'#define NOVA {int(nova)}\n' + ''.join(le_material(a) + '\n' for a in ('comum', 'espaco', 'queima')))
    ligas = [('Cor', x, 'return'), ('Asp', x, 'Aspereza'), ('Passa', x, 'Passa'), ('Brilho', no, 'Brilho'), ('Antes', antes, ''), ('Sol', parametro(m, 'Sol', 0.0, 4000), '')]
    saidas = [('Mascara', F.CMOT_FLOAT1, PROP.MP_OPACITY_MASK), ('Luz', F.CMOT_FLOAT3, PROP.MP_EMISSIVE_COLOR), ('Aspero', F.CMOT_FLOAT1, PROP.MP_ROUGHNESS)]
    ini, fora = [], []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    for n, t, _ in saidas:
        o = unreal.CustomOutput()
        o.set_editor_property('output_name', n)
        o.set_editor_property('output_type', t)
        fora.append(o)
    q.set_editor_property('inputs', ini)
    q.set_editor_property('additional_outputs', fora)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    for n, y, s in ligas:
        if not MEL.connect_material_expressions(y, s, q, n):
            erros.append(f'queima ao sol: não liguei {n}')
    for n, p in [('return', PROP.MP_BASE_COLOR)] + [(n, p) for n, _, p in saidas]:
        if not MEL.connect_material_property(q, n, p):
            erros.append(f'queima ao sol: não liguei a saída {n}')


def roupas_ao_sol(quais=('Dedos', 'Soberano')):
    """M_Dedos_Sol e M_Soberano_Sol: as duas roupas enquanto o sol queima uma e mostra a outra"""
    for quem in quais:
        fotos = fotos_de(quem)
        if not {'Cor', 'Normal', 'ORM'} <= set(fotos):
            erros.append(f'M_{quem}_Sol: faltam as texturas')
            continue
        pele_com_calor(f'M_{quem}_Sol', 'T_Olhos', fotos, quem == 'Dedos', sol=quem)
    if 'Dedos' in quais:
        material_da_capa('M_Capa_Sol')


def pele_com_calor(nome, olhos, fotos, rosto=True, sol=''):
    """pele/cabelo realista, trajes técnicos, desgaste de batalha, lip-sync/expressões e a visão de calor em volta dos olhos"""
    m, no = hlsl(nome, ['dano_corpo', 'pele_realista', 'calor_olhos'], ['T'], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], [('tO', olhos)], dict(Calor=0.0, Boca=0.0, Raiva=0.0, Dor=0.0, Dano=0.0, Queimado=0.0, Corte=0.0), uvs=3, extra={'Pele': lambda m: foto(m, fotos['Cor'], 1200), 'Orm': lambda m: foto(m, fotos['ORM'], 1500), 'Antes': em_repouso}, liga=PROP.MP_BASE_COLOR, antes='#define ROSTO_NOVO 1' if rosto else '', used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    x = acabamento(m, no, fotos, 'M_' + sol if sol else nome, rosto)
    if sol:
        queimar_ao_sol(m, x, no, sol == 'Soberano')
    # sem ligar_rosto_wpo: o WPO facial estava retornando zero e apenas forçava passe de WPO no VSM/Velocity/PrePass
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/' + nome)
    return m


def olho_castanho():
    """M_Olho: o globo do Dedos e do Soberano"""
    hlsl('M_Olho', ['olho_vivo'], ['T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Pupila=1.0, Sangue=0.0, Calor=0.0, Luz=0.0, Claro=1.0), dict(Mira=(0, 0, 0, 0)), has_pixel_animation=True, liga=PROP.MP_BASE_COLOR, uvs=2, used_with_skeletal_mesh=True, used_with_morph_targets=True)


def cabelos():
    """M_Cabelo* e as versões leves. Louro: só o Raff usa, e Castanho, o Mario e o Roveda; quem liga é DKLutador e DKPalco"""
    asp, ocl, esp = ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR)
    corpo = dict(liga=PROP.MP_BASE_COLOR, uvs=2, used_with_skeletal_mesh=True, used_with_morph_targets=True)
    fio = unreal.MaterialShadingModel.MSM_HAIR
    for nome, grisalho, escuro in (('M_Cabelo', 0.0, 0.0), ('M_Cabelo_Soberano', 1.0, 0.0), ('M_Cabelo_Boris', 0.0, 1.0)):
        hlsl(nome, ['cabelo'], ['Pixel'], [asp, ocl, esp, ('Espalha', 1, PROP.MP_METALLIC), ('Relevo', 3, PROP.MP_NORMAL), ('Mascara', 1, PROP.MP_OPACITY_MASK)], [], dict(Grisalho=grisalho, Escuro=escuro, Louro=0.0, Castanho=0.0, Cobre=0.0, Sombra=0.0), extra={'Antes': em_repouso}, two_sided=True, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=fio, has_pixel_animation=True, **corpo)
        hlsl(nome + '_Leve', ['cabelo_leve'], [], [asp, ocl, esp, ('Mascara', 1, PROP.MP_OPACITY_MASK)], [], dict(Grisalho=grisalho, Escuro=escuro, Louro=0.0, Castanho=0.0, Cobre=0.0, Sombra=0.0), extra={'Antes': em_repouso}, two_sided=True, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, **corpo)


def pecas_do_rosto():
    """o que o rosto novo (Dedos, Soberano e Boris) tem além da pele: M_Olho, M_Olho_Boris, M_Boca, M_Pelo* e M_Cabelo* (mais versões leves para PCs fracos). Quem mexe nos números é ADKLutador::Expressao"""
    for a in ('T_Rosto_Dedos', 'T_Rosto_Dedos_D', 'T_Rosto_Dedos_R', 'T_Rosto_Boris', 'T_Rosto_Boris_D', 'T_Rosto_Boris_R'):
        if os.path.exists(os.path.join(FONTE, 'Arena', a + '.png')) and mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    asp, ocl, esp = ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR)
    corpo = dict(liga=PROP.MP_BASE_COLOR, uvs=2, used_with_skeletal_mesh=True, used_with_morph_targets=True)
    olho_castanho()
    hlsl('M_Olho_Boris', ['olho_boris'], ['T'], [asp, ocl, ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Pupila=1.0, Sangue=0.0, Poder=0.0, FechaD=0.0, FechaE=0.0, Luz=0.0), dict(Mira=(0, 0, 0, 0)), liga=PROP.MP_BASE_COLOR, uvs=3, used_with_skeletal_mesh=True, used_with_morph_targets=True, has_pixel_animation=True)
    if os.path.exists(os.path.join(FONTE, 'Arena', 'T_Rosto_Lendario.png')):
        olho_do_lendario()
    hlsl('M_Boca', ['boca'], [], [asp, ocl, esp], [], dict(Abre=0.0), extra={'Antes': em_repouso}, two_sided=True, **corpo)
    for nome, grisalho, escuro in (('M_Pelo', 0.0, 0.0), ('M_Pelo_Soberano', 1.0, 0.0), ('M_Pelo_Boris', 0.0, 1.0)):
        hlsl(nome, ['pelo'], [], [asp, ocl, esp], [], dict(Grisalho=grisalho, Escuro=escuro, Louro=0.0), two_sided=True, **corpo)
    cabelos()
    # a geada e a sombra cobrem o corpo inteiro com outro material; nas fitas do cabelo vai este, mascarado em 0 para sair fora sem entrar no passe de transparência
    hlsl('M_Nada', ['nada'], [], [('Mascara', 1, PROP.MP_OPACITY_MASK)], used_with_skeletal_mesh=True, used_with_morph_targets=True, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    for nome in ('M_Geada', 'M_Sombra', 'M_Desintegra'):  # cobrem o corpo todo: precisam acompanhar as expressões
        m = E.load_asset('/Game/Materiais/' + nome)
        if m and not m.get_editor_property('used_with_morph_targets'):
            m.set_editor_property('used_with_morph_targets', True)
            MEL.recompile_material(m)
            E.save_asset('/Game/Materiais/' + nome)


def otimizar_rosto_lods(corpo, quem):
    """gera 4 LODs para rostos novos (Dedos, Soberano, Boris): desliga sombras VSM nas peças finas/mascaradas, menos o olho (a cabeça por baixo já projeta a sombra real) e remove M_Pelo*, M_Boca e M_Cabelo* progressivamente nos LODs distantes"""
    sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    # o globo do olho faz sombra: ele tapa a abertura das pálpebras. Sem isso o sol entra pelos olhos, atravessa a cabeça e acende o cabelo da nuca
    sem_sombra = {'M_Boca', 'M_Pelo', 'M_Pelo_Soberano', 'M_Pelo_Boris', 'M_Cabelo', 'M_Cabelo_Soberano', 'M_Cabelo_Boris'}
    ate_lod = {'M_Pelo': 0, 'M_Pelo_Soberano': 0, 'M_Pelo_Boris': 0, 'M_Boca': 1, 'M_Cabelo': 2, 'M_Cabelo_Soberano': 2, 'M_Cabelo_Boris': 2}
    for s in sub.list_sections(corpo, 0):
        slot = str(s.material_slot_name)
        if slot in sem_sombra:
            st = s.settings
            st.cast_shadow = False
            st.visible_in_ray_tracing = False
            if slot in ate_lod:
                st.generate_up_to_lod_index = ate_lod[slot]
            sub.set_section_settings(corpo, 0, s.index, st)
    if sub.get_lod_count(corpo) < 4:
        sub.regenerate_lod(corpo, 4, False, False)
    # ScreenSize calibrado para BoundsScale = 2.0: LOD0 até ~6,5 m (close-ups/menu/retratos/corpo-a-corpo), LOD1 até ~14 m (sem M_Pelo, mantém morphs), LOD2 até ~32 m (sem M_Boca/morphs), LOD3 > 32 m (sem M_Cabelo)
    lods = [
        (0, 2.00, None, None),
        (1, 1.15, 0.55, True),
        (2, 0.55, 0.30, False),
        (3, 0.22, 0.14, False),
    ]
    for idx, tela, tri_pct, morph in lods:
        if idx >= sub.get_lod_count(corpo):
            continue
        props = {'ScreenSize': f'(Default={tela:.6f})', 'LODHysteresis': '0.020000'}
        if tri_pct is not None:
            opt = unreal.SkeletalMeshOptimizationSettings()
            opt.set_editor_property('num_of_triangles_percentage', tri_pct)
            opt.set_editor_property('base_lod', 0)
            opt.set_editor_property('remap_morph_targets', morph)
            opt.set_editor_property('max_bones_per_vertex', 4 if idx < 3 else 2)
            props['ReductionSettings'] = opt.export_text()
        sub.set_lod_properties(corpo, idx, props)
    sub.regenerate_lod(corpo, 4, False, False)
    for idx in range(sub.get_lod_count(corpo)):
        resumo = []
        for s in sub.list_sections(corpo, idx):
            slot = str(s.material_slot_name)
            if slot in sem_sombra:
                sub.set_section_cast_shadow(corpo, idx, s.index, False)
                sub.set_section_visible_in_ray_tracing(corpo, idx, s.index, False)
            resumo.append(f'{slot}:{s.num_triangles}')
        unreal.log(f'IMPORTAR: {quem} LOD{idx} ({sum(s.num_triangles for s in sub.list_sections(corpo, idx))} tris): ' + ', '.join(resumo))


def pele_do_dedos(quem='Dedos'):
    """M_Dedos e M_Soberano, e M_Rosto_Soberano: a cabeça dele é a do Dedos, com o relevo do Dedos e uma foto só dela, com os lados e o bigode grisalhos (animar/corpo/dedos/11_cabeca.py). Quem mexe no número Calor é DKLutador"""
    fotos, rosto = fotos_de(quem), None
    corpo = E.load_asset(f'/Game/{quem}/SK_{quem}')
    if not corpo or not {'Cor', 'Normal', 'ORM'} <= set(fotos):
        erros.append(f'M_{quem}: faltam o modelo ou as texturas')
        return
    if {'pele', 'dedos'} & set(partes) or not E.does_asset_exist('/Game/Arena/T_Olhos'):
        textura(os.path.join(FONTE, 'Arena', 'T_Olhos.png'))
    pecas_do_rosto()
    m = pele_com_calor('M_' + quem, 'T_Olhos', fotos, quem == 'Dedos')  # o corpo do Soberano não tem cabeça: ela é outra peça
    if quem == 'Soberano':
        do_dedos = fotos_de('Dedos')
        if {'pele', 'soberano'} & set(partes) or not E.does_asset_exist('/Game/Arena/T_Rosto_Soberano'):
            textura(os.path.join(FONTE, 'Arena', 'T_Rosto_Soberano.png'))
        cor = E.load_asset('/Game/Arena/T_Rosto_Soberano')
        if not cor or not {'Normal', 'ORM'} <= set(do_dedos):
            erros.append('M_Rosto_Soberano: faltam as texturas; importe o Dedos antes')
            return
        rosto = pele_com_calor('M_Rosto_Soberano', 'T_Olhos', {**do_dedos, 'Cor': cor})
    roupas_ao_sol((quem,))
    pecas = []
    formas = expressoes_de(corpo)
    unreal.log(f'IMPORTAR: {quem} com as expressões {formas} e as peças {[str(p.get_editor_property("material_slot_name")) for p in corpo.get_editor_property("materials")]}')
    if len(formas) < 8:
        erros.append(f'{quem}: faltam expressões no modelo')
    for p in corpo.get_editor_property('materials'):  # cada peça vem como cópia: muda e devolve a lista inteira
        slot = str(p.get_editor_property('material_slot_name'))
        p.set_editor_property('material_interface', E.load_asset('/Game/Materiais/' + slot) if slot in ('M_Olho', 'M_Boca', 'M_Pelo', 'M_Pelo_Soberano', 'M_Cabelo', 'M_Cabelo_Soberano') else rosto if rosto and 'Rosto' in slot else m)
        pecas.append(p)
    corpo.set_editor_property('materials', pecas)
    vestiu = [p.get_editor_property('material_interface') for p in corpo.get_editor_property('materials')]
    if m not in vestiu or (rosto and rosto not in vestiu):
        erros.append(f'M_{quem}: o modelo não vestiu a pele')
    otimizar_rosto_lods(corpo, quem)
    E.save_asset(f'/Game/{quem}/SK_{quem}', only_if_is_dirty=False)


PANO = [('tPn', 'T_Pano_N'), ('tPa', 'T_Pano_ARM'), ('tPg', 'T_Pano_Gasto_N')]  # o tecido das capas do Dedos e do Soberano: materiais/pano.hlsl


def mais_nova(a):
    """a imagem de Fonte/Arena ainda não entrou, ou mudou depois de entrar"""
    de, para = os.path.join(FONTE, 'Arena', a + '.png'), os.path.join(RAIZ, 'Content', 'Arena', a + '.uasset')
    return not os.path.exists(para) or os.path.getmtime(de) > os.path.getmtime(para)


def tecido():
    """põe no projeto as imagens do pano que faltam ou mudaram"""
    for _, a in PANO:
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))


def capa_do_soberano():
    """o pano da capa modelada do Soberano; a malha dela é Content/Dados/capa_soberano.malha, que DKCapa sacode"""
    for a in ('T_Capa_Soberano', 'T_Capa_Soberano_N', 'T_Capa_Soberano_ARM'):
        if 'soberano' in partes or mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))
    if not E.does_asset_exist('/Game/Arena/T_Geada'):
        textura(os.path.join(FONTE, 'Arena', 'T_Geada.png'))
    tecido()
    hlsl('M_Capa_Soberano', ['pano', 'capa_soberano'], ['Face', 'Olhar', 'T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Relevo', 3, PROP.MP_NORMAL), ('Espelho', 1, PROP.MP_SPECULAR), ('Mascara', 1, PROP.MP_OPACITY_MASK), ('Passa', 3, PROP.MP_SUBSURFACE_COLOR)],
         [('tCor', 'T_Capa_Soberano'), ('tNor', 'T_Capa_Soberano_N'), ('tArm', 'T_Capa_Soberano_ARM'), ('tF', 'T_Geada')] + PANO, dict(Poder=0.0, Cobre=0.0, Dano=0.0, Queimado=0.0, Corte=0.0), uvs=1, liga=PROP.MP_BASE_COLOR, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, shading_model=FINO)


def material(nome, montar, dois_lados=False, energia=False):
    c = '/Game/Materiais/' + nome
    if E.does_asset_exist(c):
        m = E.load_asset(c)
        MEL.delete_all_material_expressions(m)
    else:
        m = FERR.create_asset(nome, '/Game/Materiais', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('two_sided', dois_lados)
    if energia:
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
    montar(m)
    MEL.recompile_material(m)
    E.save_asset(c)


def liso(cor, aspereza):
    def montar(m):
        a = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
        a.set_editor_property('constant', unreal.LinearColor(*cor))
        MEL.connect_material_property(a, '', unreal.MaterialProperty.MP_BASE_COLOR)
        b = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 200)
        b.set_editor_property('r', aspereza)
        MEL.connect_material_property(b, '', unreal.MaterialProperty.MP_ROUGHNESS)
    return montar


def constante(m, v):
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 1200)
    c.set_editor_property('r', v)
    return c


def por_peca(quantos, inicio=0):
    """números que cada cópia do modelo leva consigo"""
    def faz(m):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionPerInstanceCustomData3Vector, -1000, 900)
        x.set_editor_property('data_index', inicio)
        return x
    return faz


def cena_pronta(qual):
    def faz(m):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -1000, 300 * (1 + qual.value % 5))
        x.set_editor_property('scene_texture_id', qual)
        return x
    return faz


def textura(arquivo):
    """fotos do cenário, mapas de relevo (_N), de oclusão, aspereza e metal (_ARM) e de brilho (_E), filmes de fogo e fumaça (T_Fx_) e ruídos"""
    nome = os.path.splitext(os.path.basename(arquivo))[0]
    importar([arquivo], '/Game/Arena')
    t = E.load_asset('/Game/Arena/' + nome)
    if not t:
        erros.append(f'{nome} não entrou')
        return
    filme, ruido = nome.startswith('T_Fx_'), nome.startswith('T_Ruido')
    t.set_editor_property('srgb', not (filme or ruido or nome in ('T_Ceu_HDR', 'T_Chao_Altura', 'T_Olhos', 'T_Geada', 'T_Gelo', 'T_Sol', 'T_Sol_Borda', 'T_Tigre') or nome.startswith('T_Dano_') or nome.endswith(('_N', '_ARM', '_E')) or (nome.startswith('T_Rosto_') and nome.endswith(('_D', '_R')))))
    t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP if ruido else unreal.TextureCompressionSettings.TC_HDR_COMPRESSED if nome == 'T_Ceu_HDR' else unreal.TextureCompressionSettings.TC_BC7)
    astro = nome in ('T_Planeta', 'T_Planeta_Cor', 'T_Planeta_N', 'T_Lua', 'T_Lua_N', 'T_Sol', 'T_Sol_Borda', 'T_Saturno', 'T_Saturno_Anel', 'T_Galaxia')  # mapas que dão a volta; com versões menores, para não cintilar de longe
    inteira = nome in ('T_Ceu', 'T_Ceu_HDR')
    if filme or inteira:  # quadros vizinhos não podem se misturar
        t.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    elif astro:  # sem isto fica valendo a escolha do arquivo antigo
        t.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    if filme or inteira or astro:
        t.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP if filme else unreal.TextureAddress.TA_WRAP)
        t.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    t.set_editor_property('never_stream', filme or ruido or inteira or astro or nome.startswith('T_Cartaz_'))  # os cartazes aparecem no primeiro segundo: não dá para esperar chegarem
    if nome in ('T_Rosto_Dedos', 'T_Rosto_Boris', 'T_Rosto_Lendario', 'T_Rosto_Raff'):
        t.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
    elif nome.startswith('T_Rosto_') and nome.endswith(('_D', '_R')):
        t.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP)
    E.save_asset('/Game/Arena/' + nome)


def forma(arquivo, inteira=False):
    """um modelo parado de Fonte/Arena; inteira: sem simplificar de longe, para o material poder mover cada ponto"""
    nome = os.path.splitext(os.path.basename(arquivo))[0]
    bruto = '/Game/Arena/Bruto_' + nome
    importar([arquivo], bruto)
    for c in E.list_assets(bruto, recursive=True):
        if isinstance(E.load_asset(c.split('.')[0]), unreal.StaticMesh):
            mover(c.split('.')[0], '/Game/Arena/' + nome)
    E.delete_directory(bruto)
    m = E.load_asset('/Game/Arena/' + nome)
    if not m:
        erros.append(f'{nome} não entrou')
        return
    if inteira:
        n = m.get_editor_property('nanite_settings')
        antes = n.get_editor_property('enabled')
        n.set_editor_property('enabled', False)
        m.set_editor_property('nanite_settings', n)
        unreal.log(f'IMPORTAR: {nome} inteira, {m.get_num_triangles(0)} triângulos, nanite era {antes}')
    E.save_asset('/Game/Arena/' + nome)


PROP = unreal.MaterialProperty
NOS = {  # nome usado nos arquivos .hlsl: (tipo do nó, saída)
    'Lugar': (unreal.MaterialExpressionWorldPosition, ''), 'Meio': (unreal.MaterialExpressionObjectPositionWS, ''), 'Face': (unreal.MaterialExpressionVertexNormalWS, ''),
    'T': (unreal.MaterialExpressionTime, ''), 'Fundo': (unreal.MaterialExpressionPixelDepth, ''), 'FundoCena': (unreal.MaterialExpressionSceneDepth, ''), 'Vc': (unreal.MaterialExpressionVertexColor, ''),
    'Pixel': (unreal.MaterialExpressionScreenPosition, 'PixelPosition'), 'Centro': (unreal.MaterialExpressionActorPositionWS, ''), 'Olhar': (unreal.MaterialExpressionCameraVectorWS, ''),
    'Olho': (unreal.MaterialExpressionCameraPositionWS, ''),
    'Solto': (unreal.MaterialExpressionWorldPosition, ''),  # onde o ponto estava antes de o material mexer nele
}


def hlsl(nome, arquivos, entradas, saidas=(), texturas=(), numeros=None, cores=None, uvs=0, antes='', depois='', extra=None, tipo=unreal.CustomMaterialOutputType.CMOT_FLOAT3, liga=PROP.MP_EMISSIVE_COLOR, trocaveis=(), so_pixel=(), **opcoes):
    """material com a conta escrita em Ferramentas/materiais; saidas: (nome, quantos números, onde liga); trocaveis: as fotos que o jogo troca, como a de cada carro; so_pixel: entradas que não existem na conta que empurra os pontos, e nela valem zero"""
    c = '/Game/Materiais/' + nome
    if E.does_asset_exist(c):
        m = E.load_asset(c)
        MEL.delete_all_material_expressions(m)
    else:
        m = FERR.create_asset(nome, '/Game/Materiais', unreal.Material, unreal.MaterialFactoryNew())
    for k, v in opcoes.items():
        m.set_editor_property(k, v)
    if nome in ('M_Caco', 'M_Capim', 'M_Chao', 'M_Chao_Praca', 'M_Ferro', 'M_Lasca', 'M_Montanhas', 'M_Pedra', 'M_Chao_Fim', 'M_Montanhas_Fim', 'M_Pedaco_Fim', 'M_Praca', 'M_Ruina_Cidade', 'M_Carro', 'M_Lasca_Praca'):  # vestem modelos em Nanite
        m.set_editor_property('used_with_nanite', True)
    # o Unreal zera, sem avisar, o que empurra os pontos quando isso vem de uma saída extra: essa conta ganha um nó só dela
    empurra, saidas = [s for s in saidas if s[2] == PROP.MP_WORLD_POSITION_OFFSET], [s for s in saidas if s[2] != PROP.MP_WORLD_POSITION_OFFSET]
    no = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
    texto = ''
    for a in ['comum'] + list(arquivos):
        with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', a + '.hlsl'), encoding='utf-8') as f:
            texto += f.read() + '\n'
        if a == 'comum':
            texto += antes + '\n'
    if depois:
        texto += depois + '\n'
    no.set_editor_property('description', nome)
    no.set_editor_property('output_type', tipo)
    ligas = []
    for e in entradas:
        x = MEL.create_material_expression(m, NOS[e][0], -800, len(ligas) * 120)
        if e == 'Solto':
            x.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        ligas.append((e, x, NOS[e][1]))
    for i in range(uvs):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1000, i * 120)
        x.set_editor_property('coordinate_index', i)
        ligas.append((f'U{i}' if uvs > 1 else 'UV', x, ''))
    for t, arquivo in dict(texturas).items():
        x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter if t in trocaveis else unreal.MaterialExpressionTextureObject, -1200, len(ligas) * 120)
        if t in trocaveis:
            x.set_editor_property('parameter_name', t)
        o = E.load_asset(arquivo if arquivo.startswith('/') else '/Game/Arena/' + arquivo)
        x.set_editor_property('texture', o)
        S = unreal.MaterialSamplerType
        x.set_editor_property('sampler_type', S.SAMPLERTYPE_COLOR if o.get_editor_property('srgb') else S.SAMPLERTYPE_LINEAR_COLOR)
        ligas.append((t, x, ''))
    for n, v in (numeros or {}).items():
        x = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -1400, len(ligas) * 120)
        x.set_editor_property('parameter_name', n)
        x.set_editor_property('default_value', v)
        ligas.append((n, x, ''))
    for n, v in (cores or {}).items():
        x = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -1400, len(ligas) * 120)
        x.set_editor_property('parameter_name', n)
        x.set_editor_property('default_value', unreal.LinearColor(*v))
        ligas.append((n, x, 'RGBA' if n in BURACOS or n in ('Foco', 'Partes', 'Medidas', 'Olhos', 'Vento', 'Dim') or n.startswith(('Mossa', 'Esmaga', 'Ferida', 'Poeira', 'Dano', 'Viz', 'Marca')) else ''))  # a saída comum só leva três números; buraco, vento, a medida dos carros, os rombos dos prédios e as nuvens de poeira usam os quatro
    for n, faz in (extra or {}).items():
        ligas.append((n, faz(m), ''))
    ini = []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    no.set_editor_property('inputs', ini)
    fora = []
    F = unreal.CustomMaterialOutputType
    for n, q, _ in saidas:
        o = unreal.CustomOutput()
        o.set_editor_property('output_name', n)
        o.set_editor_property('output_type', {1: F.CMOT_FLOAT1, 2: F.CMOT_FLOAT2, 3: F.CMOT_FLOAT3}[q])
        fora.append(o)
    no.set_editor_property('additional_outputs', fora)
    TIPO = {1: 'float', 2: 'float2', 3: 'float3'}
    no.set_editor_property('code', ''.join(f'{TIPO[q]} {n} = 0;\n' for n, q, _ in empurra) + texto.replace('DESENHA', '1'))
    for n, x, s in ligas:
        if not MEL.connect_material_expressions(x, s, no, n):
            erros.append(f'{nome}: não liguei {n}')
    if liga:
        MEL.connect_material_property(no, 'return' if saidas else '', liga)
    for n, _, p in saidas:
        if not MEL.connect_material_property(no, n, p):
            erros.append(f'{nome}: não liguei a saída {n}')
    for n, q, p in empurra:
        v = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 600)
        v.set_editor_property('description', f'{nome} {n}')
        v.set_editor_property('output_type', F.CMOT_FLOAT3)
        v.set_editor_property('inputs', [i for i, (a, _, _) in zip(ini, ligas) if a not in so_pixel])
        v.set_editor_property('code', ''.join(f'float {a} = 0;\n' for a in so_pixel) + ''.join(f'{TIPO[k]} {a} = 0;\n' for a, k, _ in [*empurra, *saidas]) + texto[:texto.rindex('return ')].replace('DESENHA', '0') + f'return {n};')
        for a, x, s in ligas:
            if a not in so_pixel and not MEL.connect_material_expressions(x, s, v, a):
                erros.append(f'{nome}: não liguei {a} em {n}')
        if not MEL.connect_material_property(v, '', p):
            erros.append(f'{nome}: não liguei a saída {n}')
    MEL.layout_material_expressions(m)
    MEL.recompile_material(m)
    E.save_asset(c)
    return m, no


def tinta(hexa):
    """cor da tela para cor de luz"""
    v = [int(hexa[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in v) + (1,)


# onde o chão está aberto (DKRuina.cpp preenche; tudo zero = chão inteiro). A conta fica em materiais/buraco.hlsl
BURACOS = {f'Buraco{i}': (0, 0, 0, 0) for i in range(4)}
# o mapa de tudo o que já quebrou na luta (DKRuina.cpp pinta com M_Carimbo e troca a foto preta por ele). A conta fica em materiais/dano.hlsl
DANO, DANO_ONDE = ('tD', '/Engine/EngineResources/Black'), {'DanoOnde': (0, 0, 100, 0)}
# as outras crateras que encostam nesta (materiais/vizinho.hlsl)
VIZINHOS = {f'Viz{a}{i}': (0, 0, 0, 0) for a in 'AB' for i in range(3)}


def raiz(m):
    """o pé de cada cópia do modelo, no mundo"""
    zero = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -1200, 1100)
    x = MEL.create_material_expression(m, unreal.MaterialExpressionTransformPosition, -1000, 1100)
    x.set_editor_property('transform_source_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE)
    x.set_editor_property('transform_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    if not MEL.connect_material_expressions(zero, '', x, ''):
        erros.append('M_Capim: não achei o pé do tufo')
    return x


def materiais_da_ruina(so_lado=False):
    """crateras, lava, valas e placas de chão partido dos especiais; quem mexe nos números é DKRuina.cpp. so_lado: só os lados das placas"""
    COR = PROP.MP_BASE_COLOR
    vai, brilho = [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR)]
    solido = [('Normal', 3, PROP.MP_NORMAL), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION)] + brilho + vai
    pedra, terra, lava = [('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N'), ('tAr', 'T_Rocha_ARM')], [('tT', 'T_Terra')], [('tLe', 'T_Lava_E')]
    numeros = dict(t=0.0, Calor=0.0, Vidro=0.0, Eletrico=0.0)
    cores = {**BURACOS, 'Cor': (1, 0.05, 0.006, 1), 'Quente': (1, 0.4, 0.1, 1)}
    inteiro = dict(liga=COR, two_sided=True, tangent_space_normal=False, has_pixel_animation=True, blend_mode=unreal.BlendMode.BLEND_MASKED)
    solido, fim = solido + [('Mascara', 1, PROP.MP_OPACITY_MASK)], {**cores, **VIZINHOS}
    if not so_lado:
        hlsl('M_Poco', ['ruina', 'vizinho', 'poco'], ['Solto', 'Lugar'], solido, pedra + terra + lava + [('tL', 'T_Lava')], numeros, fim, uvs=2, antes='#define NO_POCO U0.x', **inteiro)
    hlsl('M_Placa_Lado', ['ruina', 'vizinho', 'placa', 'placa_lado'], ['Solto', 'Face', 'Lugar'], solido, pedra[:1] + terra + [('tTn', 'T_Terra_N')] + lava, {**numeros, 'Asfalto': 0.0}, {**fim, 'Giro': (1, 0, 0, 0)}, uvs=4, antes='float3 N = Face;', material_decal_response=unreal.MaterialDecalResponse.MDR_NONE, **inteiro)
    if so_lado:
        return
    m, _ = hlsl('M_Racha', ['dano', 'ruina', 'racha'], ['Lugar'], [('Cobre', 1, PROP.MP_OPACITY), ('Aspereza', 1, PROP.MP_ROUGHNESS)] + brilho, [DANO],
                dict(t=0.0, Racha=0.0, Acende=0.0, Eletrico=0.0), {**cores, **DANO_ONDE}, trocaveis=('tD',), liga=COR, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL, tangent_space_normal=False)
    MEL.connect_material_property(constante(m, 0.15), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Racha')
    material_do_carimbo()
    placa_de_chao()


def material_do_carimbo():
    """M_Carimbo: pinta o mapa de dano, de uma foto para a outra; não aparece na tela"""
    hlsl('M_Carimbo', ['ruina', 'carimbo'], [], (), [DANO], dict(Racha=0.0, Queimado=0.0, Abre=0.0), {**BURACOS, **DANO_ONDE, **{f'Marca{i}': (0, 0, 0, 0) for i in range(8)}}, uvs=1, trocaveis=('tD',), shading_model=unreal.MaterialShadingModel.MSM_UNLIT)


def placa_de_chao(de='M_Chao', para='M_Placa'):
    """o topo das placas é o próprio chão: uma cópia de M_Chao que anda e gira com cada placa, sem emenda enquanto ela não se mexe"""
    c = '/Game/Materiais/' + para
    if E.does_asset_exist(c):
        E.delete_asset(c)
    m = E.duplicate_asset('/Game/Materiais/' + de, c)
    if not m:
        erros.append(f'{para}: não consegui copiar {de}')
        return
    for k, v in dict(blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, used_with_nanite=False, has_pixel_animation=True, enable_tessellation=False).items():
        m.set_editor_property(k, v)
    # as fotos ficam onde o chão estava antes de a placa sair do lugar
    fila, vistos = [MEL.get_material_property_input_node(m, p) for p in (PROP.MP_BASE_COLOR, PROP.MP_NORMAL, PROP.MP_ROUGHNESS, PROP.MP_AMBIENT_OCCLUSION)], set()
    while fila:
        x = fila.pop()
        if not x or x.get_name() in vistos:
            continue
        vistos.add(x.get_name())
        if isinstance(x, unreal.MaterialExpressionWorldPosition):
            x.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        fila += MEL.get_inputs_for_material_expression(m, x)
    normal, saida = MEL.get_material_property_input_node(m, PROP.MP_NORMAL), MEL.get_material_property_input_node_output_name(m, PROP.MP_NORMAL)
    solto = MEL.create_material_expression(m, NOS['Solto'][0], -900, 1500)
    solto.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    ligas = [('Solto', solto, '')]
    for i in (1, 2, 3):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 1500 + i * 100)
        x.set_editor_property('coordinate_index', i)
        ligas.append((f'U{i}', x, ''))
    for i, (n, v) in enumerate({**BURACOS, 'Giro': (1, 0, 0, 0), **VIZINHOS}.items()):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1900 + i * 200)
        x.set_editor_property('parameter_name', n)
        x.set_editor_property('default_value', unreal.LinearColor(*v))
        ligas.append((n, x, 'RGBA'))
    ligas.append(('t', parametro(m, 't', 0.0, 2900), ''))
    texto = ''
    onde = MEL.create_material_expression(m, NOS['Lugar'][0], -900, 1400)
    ligas.append(('Lugar', onde, ''))
    tapa = ''
    for a in ('comum', 'ruina', 'placa', 'vizinho'):
        with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', a + '.hlsl'), encoding='utf-8') as f:
            conta = f.read() + '\n'
        texto += conta if a in ('ruina', 'placa') else ''
        tapa += conta if a in ('comum', 'ruina', 'vizinho') else ''
    for antes, fim, mais, p in (('float3 Vai = 0, N = float3(0, 0, 1);', 'return Vai;', [], PROP.MP_WORLD_POSITION_OFFSET), ('float3 Vai = 0;', 'return normalize(giro);', [('N', normal, saida)], PROP.MP_NORMAL),
                                ('float Mascara = 1;', 'return Mascara;', [], PROP.MP_OPACITY_MASK)):
        no = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1500 if mais else 2100)
        no.set_editor_property('description', 'M_Placa')
        no.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1 if p == PROP.MP_OPACITY_MASK else unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        ini = []
        for n, _, _ in ligas + mais:
            i = unreal.CustomInput()
            i.set_editor_property('input_name', n)
            ini.append(i)
        no.set_editor_property('inputs', ini)
        no.set_editor_property('code', antes + '\n' + (tapa if p == PROP.MP_OPACITY_MASK else texto) + fim)
        for n, x, s in ligas + mais:
            if not MEL.connect_material_expressions(x, s, no, n):
                erros.append(f'M_Placa: não liguei {n}')
        if not MEL.connect_material_property(no, '', p):
            erros.append('M_Placa: não liguei o movimento')
    MEL.recompile_material(m)
    E.save_asset(c)


def pedra_quebrada(nome='M_Pedra_Quebrada', foto='T_Paredao'):
    """a pedra que levou golpe e os pedaços dela: a mesma foto da inteira, a quebra em pedra viva e a beira em brasa (Source/Darkatos/DKPedras.cpp)"""
    m, no = hlsl(nome, ['pedra_quebrada'], ['Vc'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Normal', 3, PROP.MP_NORMAL), ('Fogo', 3, PROP.MP_EMISSIVE_COLOR)],
                 [('tA', foto), ('tAn', foto + '_N'), ('tAr', foto + '_ARM'), ('tG', 'T_Grama'), ('tR', 'T_Ruido_Chao')], dict(Esfria=1.0, Granito=0.0), dict(Origem=(0, 0, 0, 0), Cor=(1, 0.4, 0.1, 1)), uvs=3, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False)
    girar_com_a_pedra(m, no, nome)


def girar_com_a_pedra(m, no, nome):
    """o relevo vem contado na pedra inteira; o pedaço que tomba leva o dele junto"""
    gira = MEL.create_material_expression(m, unreal.MaterialExpressionTransform, 100, 400)
    gira.set_editor_property('transform_source_type', unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    gira.set_editor_property('transform_type', unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    reto = MEL.create_material_expression(m, unreal.MaterialExpressionNormalize, 300, 400)
    if not (MEL.connect_material_expressions(no, 'Normal', gira, '') and MEL.connect_material_expressions(gira, '', reto, '') and MEL.connect_material_property(reto, '', PROP.MP_NORMAL)):
        erros.append(f'{nome}: o relevo não girou com a pedra')
    MEL.connect_material_property(constante(m, 0.25), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/' + nome)


def relevo_do_chao(m, nome, contas, fotos, fim=''):
    """o volume: o Nanite parte o chão em triângulos do tamanho de dois ou três pontos da tela e empurra cada um. Longe, onde o relevo não aparece, ele para de partir. A conta precisa de um nó só dela: vinda de uma saída extra, o Unreal a zera.
    A imagem vale 56 cm: 8 para cima do plano em que se pisa e 48 para baixo, as fendas do chão quebrado"""
    x = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
    x.set_editor_property('description', nome + ' Relevo')
    x.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    texto = ''
    for a in ['comum'] + contas:
        with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', a + '.hlsl'), encoding='utf-8') as f:
            texto += f.read() + '\n'
    ligas = [('Lugar', MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1200), '')]
    ligas[0][1].set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    for n, arquivo in fotos:
        y = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter if n == 'tD' else unreal.MaterialExpressionTextureObject, -900, 1300 + 120 * len(ligas))
        if n == 'tD':
            y.set_editor_property('parameter_name', n)
        o = E.load_asset(arquivo if arquivo.startswith('/') else '/Game/Arena/' + arquivo)
        y.set_editor_property('texture', o)
        y.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if o.get_editor_property('srgb') else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        ligas.append((n, y, ''))
    y = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 2000)
    y.set_editor_property('parameter_name', 'DanoOnde')
    y.set_editor_property('default_value', unreal.LinearColor(*DANO_ONDE['DanoOnde']))
    ligas += [('DanoOnde', y, 'RGBA'), ('Molhado', parametro(m, 'Molhado', 0.0, 1800), '')]
    ini = []
    for n, _, _ in ligas:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini.append(i)
    x.set_editor_property('inputs', ini)
    x.set_editor_property('code', texto + fim)
    for n, y, s in ligas:
        if not MEL.connect_material_expressions(y, s, x, n):
            erros.append(f'{nome}: o relevo não recebeu {n}')
    if not MEL.connect_material_property(x, '', PROP.MP_DISPLACEMENT):
        erros.append(f'{nome}: o relevo não ligou')
    m.set_editor_property('enable_tessellation', True)
    m.set_editor_property('displacement_scaling', unreal.DisplacementScaling(magnitude=56.0, center=48 / 56))
    m.set_editor_property('enable_displacement_fade', True)
    m.set_editor_property('displacement_fade_range', unreal.DisplacementFadeRange(start_size_pixels=26.0, end_size_pixels=11.0))  # 56 cm nesse tamanho: some entre uns 16 e 40 metros


def material_do_chao():
    """M_Chao: grama, terra e praia; as pedras e os torrões em volume (chao_alto) e as poças da tempestade (poca). Molhado quem mexe é DKArena"""
    fotos = [('tG', 'T_Grama'), ('tGn', 'T_Grama_N'), ('tGa', 'T_Grama_ARM'), ('tT', 'T_Terra'), ('tTn', 'T_Terra_N'), ('tTa', 'T_Terra_ARM'), ('tR', 'T_Ruido_Chao'), ('tH', 'T_Chao_Altura')]
    if mais_nova('T_Chao_Altura'):
        textura(os.path.join(FONTE, 'Arena', 'T_Chao_Altura.png'))
    m, _ = hlsl('M_Chao', ['dano', 'ruina', 'buraco', 'poca', 'chao'], ['Lugar', 'T', 'Fundo'], [('Normal', 3, PROP.MP_NORMAL), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR), ('Mascara', 1, PROP.MP_OPACITY_MASK)], fotos + [DANO], dict(Molhado=0.0), cores={**BURACOS, **DANO_ONDE}, trocaveis=('tD',), liga=PROP.MP_BASE_COLOR,
                blend_mode=unreal.BlendMode.BLEND_MASKED, tangent_space_normal=False)
    relevo_do_chao(m, 'M_Chao', ['poca', 'dano', 'chao_alto'], [f for f in fotos if f[0] in ('tG', 'tR', 'tH')] + [DANO])
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Chao')


# os rombos abertos nos prédios (DKDestrocos.cpp preenche): lugar em metros e raio em centímetros, com o calor na parte quebrada do número. A conta fica em materiais/praca.hlsl
FERIDAS = {f'Ferida{i}': (0, 0, 0, 0) for i in range(12)}


def no_modelo(m):
    """o ponto contado do pé do próprio modelo: não muda quando ele anda ou tomba"""
    onde = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1200, 1300)
    x = MEL.create_material_expression(m, unreal.MaterialExpressionTransformPosition, -1000, 1300)
    x.set_editor_property('transform_source_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    x.set_editor_property('transform_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    if not MEL.connect_material_expressions(onde, '', x, ''):
        erros.append('M_Praca: não achei o lugar no modelo')
    return x


def so_onde_brilha(m, no):
    """a camada de verniz só onde há vidro, esmalte ou letreiro: no resto da parede a conta da luz é a comum, mais barata"""
    se = MEL.create_material_expression(m, unreal.MaterialExpressionIf, 200, 700)
    com, sem = (MEL.create_material_expression(m, unreal.MaterialExpressionShadingModel, 0, 700 + 100 * i) for i in range(2))
    com.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    sem.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    limite = constante(m, 0.02)
    liga = lambda de, saida, *nomes: any(MEL.connect_material_expressions(de, saida, se, n) for n in nomes)  # o nome da entrada muda conforme a versão do Unreal
    ok = [liga(no, 'Verniz', 'A'), liga(limite, '', 'B'), liga(com, '', 'A > B', 'AGreaterThanB'), liga(sem, '', 'A < B', 'ALessThanB'), liga(sem, '', 'A == B', 'AEqualsB'), MEL.connect_material_property(se, '', PROP.MP_SHADING_MODEL)]
    if not all(ok):
        erros.append(f'M_Praca: o verniz não ligou {ok}')


def materiais_das_paredes():
    """tudo o que é de concreto na Praça Sete: os prédios, o Pirulito inteiro e quebrado, os destroços que voam e o monte que sobra"""
    luz = [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL)]
    foto = lambda t, nome: [(t, 'T_Praca_' + nome), (t + 'n', f'T_Praca_{nome}_N')]
    m, no = hlsl('M_Praca', ['concreto', 'praca'], ['Face', 'Fundo', 'Olhar'], luz + [('Verniz', 1, PROP.MP_CUSTOM_DATA0)], foto('tC', 'Concreto') + foto('tP', 'Pastilha') + foto('tR', 'Reboco') + foto('tT', 'Tijolo') + foto('tQ', 'Quebra') + [('tS', 'T_Praca_Piso_ARM'), ('tM', 'T_Praca_Mancha_ARM')],
                 dict(Ouro=0.0, Feridas=0.0, Apagao=0.0, Ruina=0.0, Semente=0.0), cores=FERIDAS, uvs=3, extra={'Local': no_modelo}, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, two_sided=False, shading_model=unreal.MaterialShadingModel.MSM_FROM_MATERIAL_EXPRESSION)
    so_onde_brilha(m, no)
    MEL.connect_material_property(constante(m, 0.05), '', PROP.MP_CUSTOM_DATA1)  # o verniz é liso
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Praca')
    # o Pirulito quebrado veste a mesma conta do inteiro
    m, no = hlsl('M_Pedra_Quebrada_Praca', ['concreto', 'pirulito_quebrado'], ['Vc'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Normal', 3, PROP.MP_NORMAL), ('Fogo', 3, PROP.MP_EMISSIVE_COLOR)], foto('tC', 'Concreto') + foto('tQ', 'Quebra'), dict(Esfria=1.0), dict(Cor=(1, 0.4, 0.1, 1)), uvs=3, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False)
    girar_com_a_pedra(m, no, 'M_Pedra_Quebrada_Praca')
    hlsl('M_Monte_Praca', ['concreto', 'monte'], ['Lugar', 'Face', 'Fundo'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Normal', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], foto('tC', 'Concreto') + foto('tT', 'Tijolo') + foto('tQ', 'Quebra'), dict(Brasa=0.0), liga=PROP.MP_BASE_COLOR, tangent_space_normal=False)
    lasca_da_praca()
    for nome in ('M_Praca', 'M_Pedra_Quebrada_Praca', 'M_Monte_Praca', 'M_Lasca_Praca'):  # espera compilar: conta escrita errada aparece aqui, e não no jogo
        q = MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome))
        n = q.get_editor_property('num_pixel_shader_instructions')
        unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto, {q.get_editor_property("num_samplers")} amostradores')
        if n <= 0:
            erros.append(f'{nome} não compilou')


def material_da_quebra():
    """M_Praca_Quebra: os oito prédios que se quebram por dentro. A fachada é a mesma conta de M_Praca; cada peça vai para onde a física a levou, lido de uma imagem que o jogo atualiza (DKEstruturas.cpp)"""
    nome = 'M_Praca_Quebra'
    luz = [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL)]
    foto = lambda t, n: [(t, 'T_Praca_' + n), (t + 'n', f'T_Praca_{n}_N')]

    def do_ponto(tipo):  # o lugar e a face de fábrica, antes de a peça se mexer
        def faz(m):
            x = MEL.create_material_expression(m, tipo, -1200, 1300)
            v = MEL.create_material_expression(m, unreal.MaterialExpressionVertexInterpolator, -1000, 1300)
            if not MEL.connect_material_expressions(x, '', v, ''):
                erros.append(f'{nome}: o ponto de fábrica não ligou')
            return v
        return faz
    m, no = hlsl(nome, ['quebra_lugar', 'concreto', 'quebra', 'praca'], ['Fundo', 'Olhar'], luz + [('Verniz', 1, PROP.MP_CUSTOM_DATA0)], foto('tC', 'Concreto') + foto('tP', 'Pastilha') + foto('tR', 'Reboco') + foto('tT', 'Tijolo') + foto('tQ', 'Quebra') + [('tS', 'T_Praca_Piso_ARM'), ('tM', 'T_Praca_Mancha_ARM'), ('tD', 'T_Praca_Mancha_ARM')],
                 dict(Ouro=0.0, Feridas=0.0, Apagao=0.0, Ruina=0.0, Semente=0.0), cores=FERIDAS, uvs=4, extra={'Local': do_ponto(unreal.MaterialExpressionPreSkinnedPosition), 'Face': do_ponto(unreal.MaterialExpressionPreSkinnedNormal)}, trocaveis=('tD',), liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, two_sided=False, shading_model=unreal.MaterialShadingModel.MSM_FROM_MATERIAL_EXPRESSION)
    so_onde_brilha(m, no)
    MEL.connect_material_property(constante(m, 0.05), '', PROP.MP_CUSTOM_DATA1)
    with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', 'quebra_lugar.hlsl'), encoding='utf-8') as f:
        lugar = f.read()
    imagem = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -1200, 1700)
    imagem.set_editor_property('parameter_name', 'tD')
    o = E.load_asset('/Game/Arena/T_Praca_Mancha_ARM')
    imagem.set_editor_property('texture', o)
    imagem.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    qual = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1200, 1850)
    qual.set_editor_property('coordinate_index', 3)
    ponto = MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedPosition, -1200, 1950)

    def conta(descricao, codigo, entradas, y):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -600, y)
        x.set_editor_property('description', f'{nome} {descricao}')
        x.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        ini = []
        for n, _, _ in entradas:
            i = unreal.CustomInput()
            i.set_editor_property('input_name', n)
            ini.append(i)
        x.set_editor_property('inputs', ini)
        x.set_editor_property('code', lugar + codigo)
        for n, de, s in entradas:
            if not MEL.connect_material_expressions(de, s, x, n):
                erros.append(f'{nome}: não liguei {n} em {descricao}')
        return x
    troca = MEL.create_material_expression(m, unreal.MaterialExpressionPreviousFrameSwitch, -200, 1800)  # o quadro anterior tem o lugar dele: sem isso o borrão de movimento e a imagem reconstruída tremem
    for k, nomes in enumerate((('Current Frame', 'CurrentFrame'), ('Previous Frame', 'PreviousFrame'))):
        x = conta('Anda' + str(k), f'return Qb.empurra(tD, U3.x, {k}, P);', [('tD', imagem, ''), ('U3', qual, ''), ('P', ponto, '')], 1700 + 200 * k)
        if not any(MEL.connect_material_expressions(x, '', troca, n) for n in nomes):
            erros.append(f'{nome}: o quadro {nomes[0]} não ligou')
    gira = conta('Vira', 'float4 o, g; Qb.peca(tD, U3.x, 0, o, g); return normalize(Qb.gira(g, N));', [('tD', imagem, ''), ('U3', qual, ''), ('N', no, 'Normal')], 2200)
    if not (MEL.connect_material_property(troca, '', PROP.MP_WORLD_POSITION_OFFSET) and MEL.connect_material_property(gira, '', PROP.MP_NORMAL)):
        erros.append(f'{nome}: o movimento das peças não ligou')
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/' + nome)
    q = MEL.get_statistics(m)
    n = q.get_editor_property('num_pixel_shader_instructions')
    unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto, {q.get_editor_property("num_vertex_shader_instructions")} por vértice, {q.get_editor_property("num_samplers")} amostradores')
    if n <= 0:
        erros.append(f'{nome} não compilou')


def predio_quebrado(arquivo):
    """um dos oito, já partido em peças: cada ponto se move sozinho, então nada de Nanite nem de simplificar, e o número da peça passa de 2048, que a coordenada comum arredonda"""
    nome = os.path.splitext(os.path.basename(arquivo))[0]
    forma(arquivo, True)
    m = E.load_asset('/Game/Arena/' + nome)
    if not m:
        return
    ED = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    b = ED.get_lod_build_settings(m, 0)
    for k, v in dict(use_full_precision_u_vs=True, generate_lightmap_u_vs=False, distance_field_resolution_scale=0.0, remove_degenerates=False).items():
        b.set_editor_property(k, v)
    ED.set_lod_build_settings(m, 0, b)
    E.save_loaded_asset(m)
    c = m.get_bounding_box()
    unreal.log(f'IMPORTAR: {nome}: {m.get_num_triangles(0)} triângulos, {ED.get_number_verts(m, 0)} pontos, {m.get_num_uv_channels(0) if hasattr(m, "get_num_uv_channels") else ED.get_num_uv_channels(m, 0)} coordenadas, de {c.min.x / 100:.1f},{c.min.y / 100:.1f},{c.min.z / 100:.1f} a {c.max.x / 100:.1f},{c.max.y / 100:.1f},{c.max.z / 100:.1f} m')


def chao_da_praca():
    """M_Chao_Praca: o asfalto; quebrado, abre em relevo como o chão da ilha"""
    foto = lambda t, nome: [(t, 'T_Praca_' + nome), (t + 'n', f'T_Praca_{nome}_N')]
    m, _ = hlsl('M_Chao_Praca', ['dano', 'ruina', 'buraco', 'asfalto', 'chao_praca'], ['Solto', 'T', 'Fundo'], [('Normal', 3, PROP.MP_NORMAL), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR), ('Mascara', 1, PROP.MP_OPACITY_MASK)],
                [('tR', 'T_Ruido_Chao')] + foto('tA', 'Asfalto') + foto('tP', 'Asfalto_Piche') + foto('tM', 'Asfalto_Rua') + [('tC', 'T_Praca_Asfalto_Trinca_N'), ('tG', 'T_Praca_Asfalto_Guia_ARM'), ('tS', 'T_Praca_Piso_ARM'), ('tQ', 'T_Praca_Quebra'), DANO], dict(Molhado=0.0), cores={**BURACOS, **DANO_ONDE, 'Praca': (-8, -24, 50.5, 0)}, trocaveis=('tD',), antes='float3 Lugar = Solto;', liga=PROP.MP_BASE_COLOR, blend_mode=unreal.BlendMode.BLEND_MASKED, tangent_space_normal=False)
    relevo_do_chao(m, 'M_Chao_Praca', ['dano'], [DANO], 'float2 q = WSDemote(Lugar).xy * 0.01; return saturate((48 + Dano.alto(Dano.ler(tD, tDSampler, q, DanoOnde), q)) / 56);')
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Chao_Praca')
    placa_de_chao('M_Chao_Praca', 'M_Placa_Praca')


def material_do_horizonte():
    """M_Horizonte: a Belo Horizonte de longe (Ferramentas/arena/horizonte.mjs), com as janelas, as ruas e a serra calculadas"""
    m, _ = hlsl('M_Horizonte', ['horizonte'], ['T', 'Fundo', 'Olhar', 'Lugar', 'Olho'], [('Empurra', 3, PROP.MP_WORLD_POSITION_OFFSET), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], (), dict(NevoaLonge=0.0006), uvs=3, liga=PROP.MP_BASE_COLOR, so_pixel=('Fundo', 'Olhar'), two_sided=True)  # dos dois lados: as luzes giram com a câmera
    n = MEL.get_statistics(m).get_editor_property('num_pixel_shader_instructions')
    unreal.log(f'IMPORTAR: M_Horizonte: {n} instruções por ponto')
    if n <= 0:
        erros.append('M_Horizonte não compilou')


def forma_de_longe(arquivo):
    """uma fatia do horizonte: tem 10 km, então os lugares na parede vão sem arredondar, e ela não entra nas contas de luz indireta, que seriam enormes"""
    m = E.load_asset('/Game/Arena/' + os.path.splitext(os.path.basename(arquivo))[0]) if forma(arquivo, True) is None else None
    if not m:
        return
    ED = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.get_default_object(unreal.StaticMeshEditorSubsystem)  # na linha de comando o editor não cria o dele
    b = ED.get_lod_build_settings(m, 0)
    for k, v in dict(use_full_precision_u_vs=True, generate_lightmap_u_vs=False, distance_field_resolution_scale=0.0).items():
        b.set_editor_property(k, v)
    ED.set_lod_build_settings(m, 0, b)
    E.save_loaded_asset(m)
    c = m.get_bounding_box()
    unreal.log(f'IMPORTAR: {m.get_name()} de {c.min.x / 100:.0f},{c.min.y / 100:.0f},{c.min.z / 100:.0f} a {c.max.x / 100:.0f},{c.max.y / 100:.0f},{c.max.z / 100:.0f} m, coordenadas inteiras: {ED.get_lod_build_settings(m, 0).get_editor_property("use_full_precision_u_vs")}')


def no_nanite(arquivo, precisao=None, reserva=0.35, guarda_uv=True):
    """um modelo em Nanite que só se vê de longe ou aos montes: sem luz indireta nem campo de distância. precisao: o passo dos pontos é de 2 elevado a menos isto, em cm; reserva: quanto sobra dos triângulos onde não há Nanite"""
    forma(arquivo)
    m = E.load_asset('/Game/Arena/' + os.path.splitext(os.path.basename(arquivo))[0])
    if not m:
        return None
    ED = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    b = ED.get_lod_build_settings(m, 0)
    for k, v in dict(use_full_precision_u_vs=True, recompute_normals=False, generate_lightmap_u_vs=False, distance_field_resolution_scale=0.0).items():
        b.set_editor_property(k, v)
    n = m.get_editor_property('nanite_settings')
    muda = dict(enabled=True, lerp_u_vs=guarda_uv, fallback_target=unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, fallback_percent_triangles=reserva)
    if precisao is not None:
        muda['position_precision'] = precisao
    for k, v in muda.items():
        try:
            n.set_editor_property(k, v)
        except Exception as e:
            erros.append(f'{m.get_name()}: {k} não entrou: {e}')
    m.set_editor_property('nanite_settings', n)
    ED.set_lod_build_settings(m, 0, b)  # refaz o modelo com as duas coisas
    E.save_loaded_asset(m)
    c = m.get_bounding_box()
    unreal.log(f'IMPORTAR: {m.get_name()} em Nanite, {m.get_num_triangles(0)} triângulos na reserva, de {c.min.x / 100:.1f},{c.min.y / 100:.1f},{c.min.z / 100:.1f} a {c.max.x / 100:.1f},{c.max.y / 100:.1f},{c.max.z / 100:.1f} m')
    return m


def confere(*nomes):
    for nome in nomes:
        n = MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome)).get_editor_property('num_pixel_shader_instructions')
        unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto')
        if n <= 0:
            erros.append(f'{nome} não compilou')


def material_da_cidade():
    """M_Cidade: os prédios, as casas e as árvores de longe (Ferramentas/arena/cidade.mjs), com as janelas fundas"""
    hlsl('M_Cidade', ['cidade'], ['Face', 'Fundo', 'Olhar'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], (), dict(NevoaLonge=0.0006), uvs=3, liga=PROP.MP_BASE_COLOR, two_sided=False, used_with_nanite=True)
    confere('M_Cidade')


def materiais_do_transito():
    """M_Transito e M_Transito_Luz: os carros da cidade em volta da Praça Sete e as luzes deles (DKTransito.cpp); cada cópia leva a sua tinta, o freio e a seta"""
    hlsl('M_Transito', ['transito'], ['Face', 'Fundo'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Metal', 1, PROP.MP_METALLIC), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [('tA', 'T_Carro_0')], dict(NevoaLonge=0.0006), uvs=4, extra={'Tinta': por_peca(3), 'Estado': por_peca(3, 3)}, trocaveis=('tA',), liga=PROP.MP_BASE_COLOR, used_with_nanite=True, used_with_instanced_static_meshes=True)
    hlsl('M_Transito_Luz', ['transito_luz'], ['Lugar', 'Face', 'T', 'Fundo', 'Olhar', 'Olho'], [('Empurra', 3, PROP.MP_WORLD_POSITION_OFFSET)], (), dict(NevoaLonge=0.0006), uvs=3, extra={'Aceso': por_peca(3)}, so_pixel=('Fundo', 'Olhar'), two_sided=True, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, used_with_instanced_static_meshes=True)
    confere('M_Transito', 'M_Transito_Luz')


def material_do_carro():
    """M_Carro: a lataria, que amassa, risca, perde os vidros e queima (as fotos do queimado: Ferramentas/arena/queimado.mjs)"""
    fotos_que_faltam('T_Queimado_Lata', 'T_Queimado_Lata_N')
    luz = [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL)]
    m, no = hlsl('M_Carro', ['carro'], ['Lugar', 'Face', 'T', 'Fundo'], luz + [('Metal', 1, PROP.MP_METALLIC), ('Verniz', 1, PROP.MP_CUSTOM_DATA0), ('Mascara', 1, PROP.MP_OPACITY_MASK), ('Empurra', 3, PROP.MP_WORLD_POSITION_OFFSET)], [('tA', 'T_Carro_0'), ('tQ', 'T_Queimado_Lata'), ('tQn', 'T_Queimado_Lata_N')], dict(Amassado=0.0, Vidro=0.0, Falta=0.0, So=-1.0, Roda=0.0, Farol=1.0, Freio=0.0, Queimado=0.0, Brasa=1.0), cores={'Pintura': (0.6, 0.6, 0.58, 1), 'Dim': (1.88, 1.45, 0.81, 0.28), 'Eixo': (1.097, -1.337, 0, 0), 'Esmaga0': (0, 0, 0, 0), 'Esmaga1': (0, 0, 0, 0), **{f'Mossa{i}': (0, 0, 0, 0) for i in range(8)}}, uvs=4, trocaveis=('tA',), liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, two_sided=True, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    MEL.connect_material_property(constante(m, 0.06), '', PROP.MP_CUSTOM_DATA1)  # o verniz é liso
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Carro')
    n = MEL.get_statistics(m).get_editor_property('num_pixel_shader_instructions')
    unreal.log(f'IMPORTAR: M_Carro: {n} instruções por ponto')
    if n <= 0:
        erros.append('M_Carro não compilou')


SOME = dict(cores=dict(Some0=(0, 0, -1e6, 0), Some1=(0, 0, -1e6, 0)))  # onde estão os dois que lutam (Ferramentas/materiais/some.hlsl); sem luta, ninguém


def folhagem_da_praca():
    """as árvores de reserva e o guarda-corpo, que somem em pontilhado quando tapam a luta"""
    m, _ = hlsl('M_Folha_Praca', ['some', 'folha_praca'], ['Lugar', 'Face', 'Olho', 'Pixel'], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL), ('Mascara', 1, PROP.MP_OPACITY_MASK)], [('tF', 'T_Praca_Folha')], dict(Largo=1.7), uvs=3, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, two_sided=True, blend_mode=unreal.BlendMode.BLEND_MASKED, **SOME)
    MEL.connect_material_property(constante(m, 0.85), '', PROP.MP_ROUGHNESS)
    MEL.connect_material_property(constante(m, 0.04), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Folha_Praca')
    m, _ = hlsl('M_Grade_Praca', ['some', 'grade_praca'], ['Lugar', 'Face', 'Olho', 'Pixel'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL), ('Mascara', 1, PROP.MP_OPACITY_MASK)], [], dict(Largo=1.0), uvs=3, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, blend_mode=unreal.BlendMode.BLEND_MASKED, **SOME)
    MEL.connect_material_property(constante(m, 0.35), '', PROP.MP_METALLIC)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Grade_Praca')
    conferir_folhagem('M_Folha_Praca', 'M_Grade_Praca')


def conferir_folhagem(*nomes):
    for nome in nomes:
        n = MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome)).get_editor_property('num_pixel_shader_instructions')
        unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto')
        if n <= 0:
            erros.append(f'{nome} não compilou')


def arvores_da_praca():
    """as árvores do pacote HighPoly_Tree_Model, da Fab; antes, node Ferramentas/arena/arvore.mjs . faz os dois modelos. Sem o pacote, o jogo usa as de reserva"""
    cheia, leve = (os.path.join(FONTE, 'Praca', a) for a in ('SM_Arvore_Praca.glb', 'SM_Arvore_Leve.glb'))
    pacote = '/Game/HighPoly_Tree_Model/Textures/'
    if not (os.path.exists(cheia) and os.path.exists(leve) and E.does_asset_exist(pacote + 'Leaf/T_HP_Tree_Leaf')):
        unreal.log_warning('IMPORTAR: sem o pacote HighPoly_Tree_Model ou os modelos de arvore.mjs: ficam as árvores de reserva')
        return
    for de, para, cor in (('Leaf/T_HP_Tree_Leaf', 'T_Arvore_Folha', True), ('Trunk/T_HP_Tree_Trunk', 'T_Arvore_Casca', True), ('Trunk/T_HP_Tree_Trunk_normal', 'T_Arvore_Casca_N', False)):  # cópias: o pacote fica como veio
        c = '/Game/Arena/' + para
        t = E.load_asset(c) if E.does_asset_exist(c) else E.duplicate_asset(pacote + de, c)
        if not t:
            erros.append(f'{para} não foi copiada do pacote')
            return
        for k, v in dict(virtual_texture_streaming=False, srgb=cor, compression_settings=unreal.TextureCompressionSettings.TC_BC7, max_texture_size=2048).items():
            t.set_editor_property(k, v)
        E.save_asset(c)
    m, _ = hlsl('M_Arvore_Praca', ['some', 'arvore_praca'], ['Lugar', 'Face', 'Olho', 'Pixel'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL), ('Passa', 3, PROP.MP_SUBSURFACE_COLOR), ('Mascara', 1, PROP.MP_OPACITY_MASK)], [('tF', 'T_Arvore_Folha'), ('tC', 'T_Arvore_Casca'), ('tN', 'T_Arvore_Casca_N')], dict(Largo=1.7), uvs=2, extra={'Tom': por_peca(1)}, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, two_sided=True, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=FINO, used_with_nanite=True, used_with_instanced_static_meshes=True, **SOME)
    MEL.connect_material_property(constante(m, 0.2), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Arvore_Praca')
    conferir_folhagem('M_Arvore_Praca')
    ED = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.get_default_object(unreal.StaticMeshEditorSubsystem)  # na linha de comando o editor não cria o dele
    for a, nanite in ((cheia, True), (leve, False)):
        forma(a, not nanite)
        c = '/Game/Arena/' + os.path.splitext(os.path.basename(a))[0]
        x = E.load_asset(c)
        if not x:
            continue
        b = ED.get_lod_build_settings(x, 0)
        for k, v in dict(use_full_precision_u_vs=True, recompute_normals=False, generate_lightmap_u_vs=False, distance_field_resolution_scale=0.0).items():
            b.set_editor_property(k, v)
        ED.set_lod_build_settings(x, 0, b)
        try:
            if nanite:
                n = x.get_editor_property('nanite_settings')
                n.set_editor_property('enabled', True)
                n.set_editor_property('shape_preservation', unreal.NaniteShapePreservation.PRESERVE_AREA)  # de longe a copa não fica careca
                x.set_editor_property('nanite_settings', n)
            else:
                o = unreal.StaticMeshReductionOptions()
                o.set_editor_property('auto_compute_lod_screen_size', False)
                o.set_editor_property('reduction_settings', [unreal.StaticMeshReductionSettings(percent_triangles=p, screen_size=s) for p, s in ((1.0, 1.0), (0.55, 0.7), (0.3, 0.4), (0.14, 0.2))])
                ED.set_lods(x, o)
        except Exception as e:
            erros.append(f'{c}: ajuste de longe não entrou: {e}')
        E.save_loaded_asset(x)
        d = x.get_bounding_box()
        unreal.log(f'IMPORTAR: {c}: {x.get_num_triangles(0)} triângulos, {x.get_num_lods()} versões, altura {(d.max.z - d.min.z) / 100:.2f} m')


def nevoa_da_praca():
    """a neblina da Praça Sete, que vai com a luta (ADKArena::Atualizar)"""
    material_da_nevoa('M_Nevoa_Praca', 'nevoa_praca', {**dict(CorFogo=(1, 0.05, 0, 1), OndeFogo=(0, 0, 0, 1), Praca=(-8, -24, 50.5, 0)), **{f'Poeira{i}': (0, 0, 0, 0) for i in range(4)}})


def materiais_da_praca():
    """a Praça Sete de noite: o asfalto, que abre como o chão da ilha, as placas dele e a cidade"""
    chao_da_praca()
    luz = [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Espelho', 1, PROP.MP_SPECULAR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Normal', 3, PROP.MP_NORMAL)]
    folhagem_da_praca()
    material_do_carro()
    material_do_ceu('M_Ceu_Praca')
    nevoa_da_praca()
    materiais_das_paredes()
    material_do_horizonte()


def lasca_da_praca():
    """M_Lasca_Praca: os pedaços de concreto, asfalto e tijolo; o asfalto usa as mesmas fotos da rua"""
    fotos_que_faltam('T_Praca_Asfalto', 'T_Praca_Asfalto_N')
    material_da_lasca('M_Lasca_Praca', 'T_Praca_Quebra', 'f2eee6', ['lasca_praca'], [('tF', 'T_Praca_Asfalto'), ('tFn', 'T_Praca_Asfalto_N')])
    n = MEL.get_statistics(E.load_asset('/Game/Materiais/M_Lasca_Praca')).get_editor_property('num_pixel_shader_instructions')
    unreal.log(f'IMPORTAR: M_Lasca_Praca: {n} instruções por ponto')
    if n <= 0:
        erros.append('M_Lasca_Praca não compilou')


def fotos_que_faltam(*nomes):
    """põe no projeto só as fotos de Fonte/Arena que ainda não entraram ou mudaram"""
    for a in nomes:
        if mais_nova(a):
            textura(os.path.join(FONTE, 'Arena', a + '.png'))


def material_da_lasca(nome='M_Lasca', foto='T_Rocha', cor='e8d2bd', contas=('calor', 'pedra'), mais=()):
    """as pedras soltas que voam; na Praça Sete são de concreto, asfalto e tijolo (materiais/lasca_praca.hlsl)"""
    m, no = hlsl(nome, contas, [], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Normal', 3, PROP.MP_NORMAL), ('Fogo', 3, PROP.MP_EMISSIVE_COLOR)], [('tA', foto), ('tAn', foto + '_N'), ('tAr', foto + '_ARM'), ('tG', 'T_Grama'), ('tR', 'T_Ruido_Chao'), *mais], dict(Escala=0.42, Topo=0.0), dict(Tinta=tinta(cor)), uvs=3,
                 antes='float3 p = float3(U0, U1.x) * Quem.x + Quem.y * 0.37, n = normalize(float3(U1.y, U2));\n', liga=PROP.MP_BASE_COLOR, used_with_instanced_static_meshes=True, extra={'Quem': por_peca(2), 'Calor': por_peca(3, 3), 'Tipo': por_peca(1, 2)}, tangent_space_normal=False)
    # o relevo sai na posição de fábrica da pedra e gira junto com ela
    gira = MEL.create_material_expression(m, unreal.MaterialExpressionTransform, 100, 400)
    gira.set_editor_property('transform_source_type', unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE)
    gira.set_editor_property('transform_type', unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    reto = MEL.create_material_expression(m, unreal.MaterialExpressionNormalize, 300, 400)
    if not (MEL.connect_material_expressions(no, 'Normal', gira, '') and MEL.connect_material_expressions(gira, '', reto, '') and MEL.connect_material_property(reto, '', PROP.MP_NORMAL)):
        erros.append(nome + ': o relevo não girou com a pedra')
    MEL.connect_material_property(constante(m, 0.25), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/' + nome)


def materiais_da_arena():
    COR = PROP.MP_BASE_COLOR
    relevo = [('Normal', 3, PROP.MP_NORMAL)]
    gasto = [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION)]
    chapado = dict(tangent_space_normal=False)
    R = ('tR', 'T_Ruido_Chao')
    material_do_chao()
    mundo = 'float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy);'
    for nome, mapa, escala, topo, cor in (('M_Pedra', 'T_Paredao', 0.16, 1.0, 'ffffff'), ('M_Montanhas', 'T_Paredao', 0.022, 1.0, 'ffffff')):
        m, _ = hlsl(nome, ['pedra'], ['Lugar', 'Face'], relevo + gasto, [('tA', mapa), ('tAn', mapa + '_N'), ('tAr', mapa + '_ARM'), ('tG', 'T_Grama'), R], dict(Escala=escala, Topo=topo), dict(Tinta=tinta(cor)), antes=mundo, liga=COR, **chapado)
        MEL.connect_material_property(constante(m, 0.25), '', PROP.MP_SPECULAR)
        MEL.recompile_material(m)
        E.save_asset('/Game/Materiais/' + nome)
    pedra_quebrada()
    material_da_lasca()
    material_do_mar()
    material_do_capim()
    materiais_das_arvores()
    m, _ = hlsl('M_Marca', ['marca'], [], [('Cobre', 1, PROP.MP_OPACITY), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Relevo', 3, PROP.MP_NORMAL)], [('tQ', 'T_Queimado'), ('tT', 'T_Terra'), ('tTn', 'T_Terra_N'), R], dict(Id=0.0), dict(Cor=tinta('6e4a2c')), uvs=1, liga=COR, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
    MEL.connect_material_property(constante(m, 0.1), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Marca')
    material_da_nevoa()
    material_do_ceu()
    materiais_da_praca()


def material_do_capim():
    m, _ = hlsl('M_Capim', ['dano', 'ruina', 'capim'], ['Lugar', 'T', 'Face'], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET), ('Normal', 3, PROP.MP_NORMAL), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Passa', 3, PROP.MP_SUBSURFACE_COLOR)], [DANO], trocaveis=('tD',), cores={**BURACOS, **DANO_ONDE, 'Vento': (1.0, 0.35, 0.0, 0.6)}, uvs=1, liga=PROP.MP_BASE_COLOR, two_sided=True, used_with_instanced_static_meshes=True, extra={'Cor': por_peca(3), 'Raiz': raiz}, tangent_space_normal=False, shading_model=FINO)
    MEL.connect_material_property(constante(m, 0.25), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Capim')


def material_da_arvore():
    m, _ = hlsl('M_Arvore', ['arvore'], ['Lugar', 'T', 'Vc'], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET), ('Aspereza', 1, PROP.MP_ROUGHNESS)], [], cores={'Vento': (1.0, 0.35, 0.0, 0.6)}, uvs=1, liga=PROP.MP_BASE_COLOR, two_sided=True)
    MEL.connect_material_property(constante(m, 0.18), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Arvore')


def material_do_mar():
    m, _ = hlsl('M_Mar', ['mar'], ['Lugar', 'T', 'Fundo', 'Olhar'], [('Normal', 3, PROP.MP_NORMAL), ('Aspereza', 1, PROP.MP_ROUGHNESS)], [('tR', 'T_Ruido_Chao'), ('tT', 'T_Terra')], cores=dict(RumoSol=RUMO_SOL), liga=PROP.MP_BASE_COLOR, tangent_space_normal=False)
    MEL.connect_material_property(constante(m, 0.40), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Mar')


def materiais_das_arvores():
    """Texturas PBR CC0 e materiais AAA dos coqueiros (M_Tronco, M_Folha, M_FolhaSolta) usados por ADKArvores"""
    pasta = os.path.join(FONTE, 'Texturas')
    specs = [
        ('T_Tronco_Cor', True, unreal.TextureCompressionSettings.TC_BC7),
        ('T_Tronco_Normal', False, unreal.TextureCompressionSettings.TC_NORMALMAP),
        ('T_Tronco_ORM', False, unreal.TextureCompressionSettings.TC_BC7),
        ('T_Coqueiro_Cor', True, unreal.TextureCompressionSettings.TC_BC7),
        ('T_Coqueiro_Normal', False, unreal.TextureCompressionSettings.TC_NORMALMAP),
        ('T_FolhaSolta_Cor', True, unreal.TextureCompressionSettings.TC_BC7),
    ]
    tex = {}
    for nome, srgb, comp in specs:
        arq = os.path.join(pasta, nome + '.png')
        if not os.path.exists(arq):
            erros.append(f'árvores: falta {arq}')
            return
        if {'arvores', 'arvore', 'arena'} & set(partes) or not E.does_asset_exist('/Game/Arena/' + nome):
            importar([arq], '/Game/Arena')
        else:  # a foto é a mesma: só os materiais mudam
            tex[nome] = E.load_asset('/Game/Arena/' + nome)
            continue
        t = E.load_asset('/Game/Arena/' + nome)
        if not t:
            erros.append(f'árvores: {nome} não entrou')
            return
        t.set_editor_property('srgb', srgb)
        t.set_editor_property('compression_settings', comp)
        E.save_asset('/Game/Arena/' + nome)
        tex[nome] = t

    def abrir_mat(nome):
        c = '/Game/Materiais/' + nome
        if E.does_asset_exist(c):
            m = E.load_asset(c)
            MEL.delete_all_material_expressions(m)
        else:
            m = FERR.create_asset(nome, '/Game/Materiais', unreal.Material, unreal.MaterialFactoryNew())
        return m, c

    def ligar_wpo(m, nome_mat, arquivo, com_uv0):
        wpo = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 1200)
        wpo.set_editor_property('description', f'{nome_mat} Vento')
        wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        with open(os.path.join(RAIZ, 'Ferramentas', 'materiais', arquivo), encoding='utf-8') as f:
            wpo.set_editor_property('code', f.read())
        lugar = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1200)
        lugar.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        uv1 = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 1320)
        uv1.set_editor_property('coordinate_index', 1)
        vento = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 1440)
        vento.set_editor_property('parameter_name', 'Vento')
        vento.set_editor_property('default_value', unreal.LinearColor(1.0, 0.35, 0.0, 0.6))
        fixa = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 1620)
        fixa.set_editor_property('parameter_name', 'Fixa')
        fixa.set_editor_property('default_value', 1.0)
        ligas = [
            ('T', MEL.create_material_expression(m, unreal.MaterialExpressionTime, -900, 1080), ''),
            ('Lugar', lugar, ''),
            ('UV1', uv1, ''),
            ('Vento', vento, 'RGBA'),
            ('Fixa', fixa, ''),
        ]
        if com_uv0:
            uv0 = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 1260)
            uv0.set_editor_property('coordinate_index', 0)
            ligas.insert(2, ('UV0', uv0, ''))
        ini = []
        for n, _, _ in ligas:
            i = unreal.CustomInput()
            i.set_editor_property('input_name', n)
            ini.append(i)
        wpo.set_editor_property('inputs', ini)
        for n, x, s in ligas:
            if not MEL.connect_material_expressions(x, s, wpo, n):
                erros.append(f'{nome_mat} WPO: não liguei {n}')
        if not MEL.connect_material_property(wpo, '', PROP.MP_WORLD_POSITION_OFFSET):
            erros.append(f'{nome_mat}: WPO não ligou')

    # 1) M_Tronco: PBR opaco com casca + anéis de madeira recém-cortada quando VertexColor.a < 0.5
    m, c = abrir_mat('M_Tronco')
    cor_tex = foto(m, tex['T_Tronco_Cor'], 0)
    norm_tex = foto(m, tex['T_Tronco_Normal'], 300)
    orm_tex = foto(m, tex['T_Tronco_ORM'], 600)
    vc = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -1000, -250)
    uv0 = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1000, -100)
    uv0.set_editor_property('coordinate_index', 0)
    corte = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 0)
    corte.set_editor_property('description', 'M_Tronco Corte')
    corte.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    corte.set_editor_property('code', 'float2 d = UV0 - 0.5; float rn = saturate(length(d) * 2.0); float ang = atan2(d.y, d.x); float anel = 0.84 + 0.16 * sin(rn * 38.0 + sin(ang * 5.0 + rn * 9.0) * 1.4); float fibra = 0.90 + 0.10 * sin(ang * 34.0 + rn * 18.0) * sin(rn * 22.0); float3 miolo = float3(0.68, 0.54, 0.34); float3 borda = float3(0.32, 0.20, 0.10); float3 madeira = lerp(miolo, borda, smoothstep(0.52, 0.96, rn)) * anel * fibra; return lerp(madeira, Casca, saturate((VcA - 0.45) * 20.0));')
    ligas_corte = [('Casca', cor_tex, 'RGB'), ('VcA', vc, 'A'), ('UV0', uv0, '')]
    ini_corte = []
    for n, _, _ in ligas_corte:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', n)
        ini_corte.append(i)
    corte.set_editor_property('inputs', ini_corte)
    for n, x, s in ligas_corte:
        if not MEL.connect_material_expressions(x, s, corte, n):
            erros.append(f'M_Tronco: não liguei {n}')
    asp_corte = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -400, 560)
    MEL.connect_material_expressions(constante(m, 0.78), '', asp_corte, 'A')
    MEL.connect_material_expressions(orm_tex, 'G', asp_corte, 'B')
    MEL.connect_material_expressions(vc, 'A', asp_corte, 'Alpha')
    if not (
        MEL.connect_material_property(corte, '', PROP.MP_BASE_COLOR)
        and MEL.connect_material_property(norm_tex, 'RGB', PROP.MP_NORMAL)
        and MEL.connect_material_property(asp_corte, '', PROP.MP_ROUGHNESS)
        and MEL.connect_material_property(orm_tex, 'R', PROP.MP_AMBIENT_OCCLUSION)
    ):
        erros.append('M_Tronco: falha ao ligar PBR')
    ligar_wpo(m, 'M_Tronco', 'tronco.hlsl', False)
    MEL.recompile_material(m)
    E.save_asset(c)

    # 2) M_Folha: folha de coqueiro masked two-sided com translucidez solar e WPO elástico
    m, c = abrir_mat('M_Folha')
    m.set_editor_property('shading_model', FINO)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property('two_sided', True)
    cor_f = foto(m, tex['T_Coqueiro_Cor'], 0)
    norm_f = foto(m, tex['T_Coqueiro_Normal'], 300)
    vc_f = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -1000, -250)
    base_f = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -550, 0)
    MEL.connect_material_expressions(cor_f, 'RGB', base_f, 'A')
    MEL.connect_material_expressions(vc_f, '', base_f, 'B')
    luz_f = vezes(m, base_f, tom(m, (0.95, 1.0, 0.30)), -300, 180)  # contra o sol a folha acende, verde-amarelada
    if not (
        MEL.connect_material_property(base_f, '', PROP.MP_BASE_COLOR)
        and MEL.connect_material_property(luz_f, '', PROP.MP_SUBSURFACE_COLOR)
        and MEL.connect_material_property(cor_f, 'A', PROP.MP_OPACITY_MASK)
        and MEL.connect_material_property(norm_f, 'RGB', PROP.MP_NORMAL)
        and MEL.connect_material_property(constante(m, 0.48), '', PROP.MP_ROUGHNESS)
    ):
        erros.append('M_Folha: falha ao ligar canais')
    ligar_wpo(m, 'M_Folha', 'folha.hlsl', True)
    MEL.recompile_material(m)
    E.save_asset(c)

    # 3) M_FolhaSolta: masked two-sided para folhas individuais voando no vento
    m, c = abrir_mat('M_FolhaSolta')
    m.set_editor_property('shading_model', FINO)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property('two_sided', True)
    cor_s = foto(m, tex['T_FolhaSolta_Cor'], 0)
    vc_s = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -1000, -250)
    base_s = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -550, 0)
    MEL.connect_material_expressions(cor_s, 'RGB', base_s, 'A')
    MEL.connect_material_expressions(vc_s, '', base_s, 'B')
    if not (
        MEL.connect_material_property(base_s, '', PROP.MP_BASE_COLOR)
        and MEL.connect_material_property(vezes(m, base_s, tom(m, (0.70, 0.62, 0.25)), -300, 180), '', PROP.MP_SUBSURFACE_COLOR)
        and MEL.connect_material_property(cor_s, 'A', PROP.MP_OPACITY_MASK)
        and MEL.connect_material_property(constante(m, 0.55), '', PROP.MP_ROUGHNESS)
    ):
        erros.append('M_FolhaSolta: falha ao ligar canais')
    MEL.recompile_material(m)
    E.save_asset(c)


def tom(m, cor):
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -550, 220)
    c.set_editor_property('constant', unreal.LinearColor(*cor, 1))
    return c


RUMO_SOL = (0.737, 0.573, 0.358, 0.0)  # de onde vem o sol da arena; quem manda no valor de verdade é DKArena (AlturaSol)


def material_do_ceu(nome='M_Ceu'):
    de, para = os.path.join(FONTE, 'Arena', 'T_Ceu_HDR.exr'), os.path.join(RAIZ, 'Content', 'Arena', 'T_Ceu_HDR.uasset')
    if nome == 'M_Ceu' and (not os.path.exists(para) or os.path.getmtime(de) > os.path.getmtime(para)):
        textura(de)
    hlsl(nome, ['atmosfera', 'nuvens', 'ceu'], ['Lugar', 'Olho', 'T', 'Pixel'], [], [('tC', 'T_Ceu_HDR')], dict(Tempestade=0.0, Brasa=0.0, Raio=0.0, Noite=0.0, Luto=0.0, Nuvens=0.0, Passos=18.0), dict(RumoSol=RUMO_SOL, Furo=(0, 0, 0, 0), CorBrasa=(1, 0.05, 0, 1), OndeRaio=(0, 0, 1, 1)), shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, is_sky=True)


def material_da_chuva():
    """as gotas, a cortina e os respingos da tempestade do Boris (ADKChuva)"""
    hlsl('M_Chuva', ['chuva'], ['Olho', 'Solto', 'Fundo', 'FundoCena'], [('Alfa', 1, PROP.MP_OPACITY), ('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)], numeros=dict(Relogio=0.0), cores=dict(Quanta=(0, 0, 0, 0), Andou=(0, 0, 0, 0), Vel=(0, 0, -1750, 0), Cor=(0.4, 0.4, 0.5, 1)), uvs=4, so_pixel=('Fundo', 'FundoCena'),
         shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)


def material_da_nevoa(nome='M_Nevoa', conta='nevoa', cores=None):
    hlsl(nome, [conta], ['Lugar', 'T'], [('Extincao', 3, PROP.MP_SUBSURFACE_COLOR), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [('tR', 'T_Ruido_Chao')], dict(Tempestade=0.0, Fogo=0.0, Fim=0.0), cores or dict(CorFogo=(1, 0.05, 0, 1), OndeFogo=(0, 0, 0, 1)), liga=PROP.MP_BASE_COLOR, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, material_domain=unreal.MaterialDomain.MD_VOLUME)  # DKArena mexe nos números


def no_da_pedra(face):
    """o lugar, ou o rumo da face, no espaço da própria pedra: assim a textura acompanha a rocha que gira no ar"""
    def faz(m):
        if face:
            a, x = MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -1300, 900), MEL.create_material_expression(m, unreal.MaterialExpressionTransform, -1100, 900)
            x.set_editor_property('transform_source_type', unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
            x.set_editor_property('transform_type', unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
        else:
            a, x = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1300, 700), MEL.create_material_expression(m, unreal.MaterialExpressionTransformPosition, -1100, 700)
            x.set_editor_property('transform_source_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
            x.set_editor_property('transform_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
        if not MEL.connect_material_expressions(a, '', x, ''):
            erros.append('M_Pedaco_Fim: não liguei o espaço da pedra')
        return x
    return faz


def chao_do_fim():
    COR, solido, rocha = PROP.MP_BASE_COLOR, [('Normal', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)], [('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N')]
    m, _ = hlsl('M_Chao_Fim', ['dano', 'ruina', 'buraco', 'fim', 'chao_fim'], ['Lugar', 'T', 'Olhar'], solido + [('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Mascara', 1, PROP.MP_OPACITY_MASK)], rocha + [DANO], cores={**BURACOS, **DANO_ONDE}, trocaveis=('tD',), liga=COR, blend_mode=unreal.BlendMode.BLEND_MASKED, tangent_space_normal=False)
    MEL.connect_material_property(constante(m, 0.2), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Chao_Fim')


def materiais_do_fim():
    """o planeta destruído, que fica no lugar da arena depois do Tengai Shinsei do Boris, quando o rival sobrevive"""
    COR = PROP.MP_BASE_COLOR
    solido = [('Normal', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Aspereza', 1, PROP.MP_ROUGHNESS)]
    rocha = [('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N')]
    def fecha(nome, m, brilho):
        MEL.connect_material_property(constante(m, brilho), '', PROP.MP_SPECULAR)
        MEL.recompile_material(m)
        E.save_asset('/Game/Materiais/' + nome)
    chao_do_fim()
    m, _ = hlsl('M_Mar_Fim', ['fim', 'mar_fim'], ['Lugar', 'T', 'Fundo'], solido, liga=COR, tangent_space_normal=False)
    fecha('M_Mar_Fim', m, 0.15)
    m, _ = hlsl('M_Montanhas_Fim', ['fim', 'monte_fim'], ['Lugar', 'Face', 'T'], solido, [('tA', 'T_Paredao'), ('tAn', 'T_Paredao_N')], dict(Escala=0.022, Tam=1.0), antes='float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy);', liga=COR, tangent_space_normal=False)
    fecha('M_Montanhas_Fim', m, 0.2)
    m, _ = hlsl('M_Pedaco_Fim', ['fim', 'monte_fim'], ['Face', 'T'], solido, [('tA', 'T_Paredao'), ('tAn', 'T_Paredao_N')], dict(Escala=0.22, Tam=0.35), antes='#define PEDACO 1\nfloat3 p = Perto * 0.01, n = normalize(PertoFace.xzy); p = p.xzy; float baixo = normalize(Face).z;', extra={'Perto': no_da_pedra(False), 'PertoFace': no_da_pedra(True)}, liga=COR, tangent_space_normal=False)
    fecha('M_Pedaco_Fim', m, 0.2)
    hlsl('M_Ceu_Fim', ['fim', 'ceu_fim'], ['Lugar', 'Meio', 'T'], (), [('tG', 'T_Galaxia')], antes='float Medindo = View.RenderingReflectionCaptureMask;', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, is_sky=True)


def material_do_raio():
    hlsl('M_Raio', ['feixe', 'raio'], ['Vc', 'Fundo', 'FundoCena'], [('Alfa', 1, PROP.MP_OPACITY)], [('tN', 'T_Ruido')], uvs=8, disable_depth_test=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)


def material_da_aura_solar():
    hlsl('M_Aura_Sol', ['aura_solar'], ['Fundo', 'FundoCena'], [('Alfa', 1, PROP.MP_OPACITY)], [('tN', 'T_Ruido')], uvs=8, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)


def material_da_luz():
    hlsl('M_Luz', ['luz'], ['Vc', 'Fundo', 'FundoCena'], [('Alfa', 1, PROP.MP_OPACITY)], [('tN', 'T_Ruido')], uvs=8, disable_depth_test=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)


def material_do_fogo_do_mario():
    hlsl('M_Fogo_Mario', ['fogo_mario'], ['Vc', 'Fundo', 'FundoCena', 'Face', 'Olhar', 'T'], [('Alfa', 1, PROP.MP_OPACITY)], [('tN', 'T_Ruido'), ('tF', 'T_Fx_Chama')], uvs=4, disable_depth_test=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)


def materiais_do_tigre():
    """o Tigre de Brasa: o corpo em brasa e as labaredas presas nele. Quem mexe nos números é ADKFogo::Tigre"""
    luz = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, used_with_skeletal_mesh=True, has_pixel_animation=True)
    hlsl('M_Tigre', ['tigre'], ['Face', 'Olhar', 'Lugar'], [('Mascara', 1, PROP.MP_OPACITY_MASK)], [('tM', 'T_Tigre'), ('tR', 'T_Tigre_N')], dict(t=0.0, nasce=1.0, sol=0.0), uvs=2, extra={'Rep': em_repouso}, blend_mode=unreal.BlendMode.BLEND_MASKED, **luz)
    hlsl('M_Tigre_Chama', ['tigre_chama'], ['Solto', 'Olho', 'Face', 'Fundo', 'FundoCena'], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET), ('Alfa', 1, PROP.MP_OPACITY)], [('tN', 'T_Ruido'), ('tF', 'T_Fx_Chama')], dict(t=0.0, nasce=1.0, sol=0.0, Tam=1.0), dict(Vento=(0, -1, 0, 0.95)), uvs=3, antes='#define OLHO_MENOS_SOLTO (WSDemote(Olho) - WSDemote(Solto))', so_pixel=('Fundo', 'FundoCena'), blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, use_translucency_vertex_fog=False, **luz)
    for nome in ('M_Tigre', 'M_Tigre_Chama'):  # espera compilar: conta escrita errada aparece aqui, e não no jogo
        try:
            unreal.log(f"IMPORTAR: {nome}: {MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome)).get_editor_property('num_pixel_shader_instructions')} instruções por ponto")
        except RuntimeError as e:
            erros.append(f'{nome} não compilou: {e}')


def tigre():
    """o modelo, as máscaras e os clipes do Tigre de Brasa, feitos por Ferramentas/cenas/tigre.py"""
    for a in ('T_Tigre', 'T_Tigre_N'):
        textura(os.path.join(FONTE, 'Arena', a + '.png'))
    lutador('Tigre')
    materiais_do_tigre()
    corpo = E.load_asset('/Game/Tigre/SK_Tigre')
    if not corpo:
        return
    pecas = []
    for p in corpo.get_editor_property('materials'):
        slot = str(p.get_editor_property('material_slot_name'))
        if slot not in ('M_Tigre', 'M_Tigre_Chama'):
            erros.append(f'Tigre: peça desconhecida {slot}')
        else:
            p.set_editor_property('material_interface', E.load_asset('/Game/Materiais/' + slot))
        pecas.append(p)
    corpo.set_editor_property('materials', pecas)
    if len(pecas) != 2:
        erros.append(f'Tigre: {len(pecas)} peças no lugar de duas')
    E.save_asset('/Game/Tigre/SK_Tigre', only_if_is_dirty=False)


def material_do_filme():
    """fogo, fumaça, terra e poeira; o que não é fogo pega a luz do sol e do céu da cena"""
    hlsl('M_Filme', ['filme'], ['Vc', 'Fundo', 'FundoCena'], [('Alfa', 1, PROP.MP_OPACITY)], [('t0', 'T_Fx_Explosao'), ('t1', 'T_Fx_Estouro'), ('t2', 'T_Fx_Fogo'), ('t3', 'T_Fx_Chama'), ('t4', 'T_Fx_Fumaca'), ('t5', 'T_Fx_Terra'), ('t6', 'T_Fx_Nuvem'), ('t7', 'T_Fx_Gasolina'), ('tN', 'T_Ruido')], uvs=8,
         shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)


def materiais_dos_efeitos(so_raios=False):
    N = ('tN', 'T_Ruido')
    luz = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)
    cobre = [('Alfa', 1, PROP.MP_OPACITY)]
    prof = ['Vc', 'Fundo', 'FundoCena']
    material_do_filme()
    material_da_luz()
    if so_raios:
        return
    material_do_raio()
    hlsl('M_Aura', ['aura'], prof, cobre, [('tF', 'T_Fx_Chama'), N], uvs=8, **luz)
    material_da_aura_solar()
    hlsl('M_Ar', ['ar', 'ar_veu'], prof, cobre, [N], uvs=8, disable_depth_test=True, **luz)
    hlsl('M_Bola', ['bola'], prof, cobre, [('tF', 'T_Fx_Fogo'), N], uvs=8, **luz)
    for nome, arquivos in (('M_Torto_Raio', ['feixe', 'raio_torto']), ('M_Torto_Onda', ['onda_torta']), ('M_Torto_Ar', ['ar', 'ar_torto'])):  # não aparecem: só entortam a imagem
        m, _ = hlsl(nome, arquivos, prof, [], [N], uvs=8, tipo=unreal.CustomMaterialOutputType.CMOT_FLOAT2, liga=PROP.MP_REFRACTION, refraction_method=unreal.RefractionMode.RM_2D_OFFSET, disable_depth_test=True, **luz)
        MEL.connect_material_property(constante(m, 0.0), '', PROP.MP_OPACITY)
    material_da_imagem()
    material_da_velocidade()
    materiais_do_gelo()


def material_da_imagem():
    """a lente, o filme e a correção de cor da imagem final. Lente: 0 desliga vinheta, borda colorida e grão; Nitidez: 0 desliga"""
    hlsl('M_Imagem', ['imagem'], ['Pixel'], [], [], dict(Forca=1.0, Lente=1.0, Exposicao=1.10, Nitidez=0.8, Luto=0.0), material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_REPLACING_TONEMAPPER,
                 extra={'Cena': cena_pronta(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0), 'Clarao': cena_pronta(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT2)})


def material_da_velocidade():
    """o fundo que borra quando se voa depressa; quem mexe nos números é ADKModo::Borrar. Longe: a partir de quantos cm; Limite: o maior borrão, em alturas de tela"""
    hlsl('M_Velocidade', ['velocidade'], ['Pixel'], [], [], dict(Longe=1400.0, Limite=0.16), dict(Vel=(0, 0, 0, 0), Alvo=(-9, -9, 0.01, 0)), material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM,
         extra={'Cena': cena_pronta(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0), 'Perto': cena_pronta(unreal.SceneTextureId.PPI_SCENE_DEPTH)})  # Perto não entra na conta: só avisa o motor de que ela lê a distância


def material_do_berro():
    """a luz do grito do Raff na transformação; quem mexe nos números é ADKModo::Berrar"""
    hlsl('M_Berro', ['berro'], ['Pixel'], [], [], dict(Tempo=0.0, Brilho=0.0, Raio=0.03, Breu=0.0), dict(Olhos=(0.5, 0.5, 0.5, 0.5), Foco=(0.5, 0.5, 1.78, 200), Partes=(0, 0, 0, 0), Medidas=(0, 0.05, 0.8, 0.2), Cor=(0.05, 0.93, 0.80, 0)), material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING,
         extra={'Cena': cena_pronta(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0), 'Perto': cena_pronta(unreal.SceneTextureId.PPI_SCENE_DEPTH)})


def repouso(face):
    """onde cada ponto do corpo fica quando ele está na pose de fábrica (ou para onde a pele olha nela)"""
    def faz(m):
        a = MEL.create_material_expression(m, unreal.MaterialExpressionPreSkinnedNormal if face else unreal.MaterialExpressionPreSkinnedPosition, -1200, 900 + 200 * face)
        x = MEL.create_material_expression(m, unreal.MaterialExpressionVertexInterpolator, -1000, 900 + 200 * face)  # só existe nos vértices: isto leva até os pontos da tela
        if not MEL.connect_material_expressions(a, '', x, ''):
            erros.append('M_Geada: não achei a pose de fábrica')
        return x
    return faz


def capa_com_geada():
    """a capa do Dedos enquanto o Sopro Congelante a cobre: o mesmo pano, com o gelo por cima"""
    tecido()
    hlsl('M_Capa_Geada', ['pano', 'geada'], ['Face', 'Olhar'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Relevo', 3, PROP.MP_NORMAL), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR)],
         [('tF', 'T_Geada')] + PANO, dict(Cobre=0.0), uvs=1, antes='#define PANO', liga=PROP.MP_BASE_COLOR, two_sided=True)


def materiais_do_gelo():
    """tudo o que o Sopro Congelante deixa: geada no corpo, na capa e no chão, o bloco de gelo e os cacos. Quem mexe nos números é DKLutador e DKEfeitos"""
    COR = PROP.MP_BASE_COLOR
    gasto, brilho, cobre, relevo = [('Aspereza', 1, PROP.MP_ROUGHNESS)], [('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [('Alfa', 1, PROP.MP_OPACITY)], [('Normal', 3, PROP.MP_NORMAL)]
    vidro = dict(liga=COR, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING, tangent_space_normal=False)
    F, G = ('tF', 'T_Geada'), ('tG', 'T_Gelo')
    hlsl('M_Bloco_Gelo', ['gelo'], ['Lugar', 'Centro', 'Face', 'Olhar'], cobre + gasto + brilho + relevo + [('Quebra', 1, PROP.MP_REFRACTION)], [G, ('tGn', 'T_Gelo_N'), F], dict(Nasce=1.0), refraction_method=unreal.RefractionMode.RM_INDEX_OF_REFRACTION, **vidro)
    hlsl('M_Geada', ['geada'], ['Lugar', 'Face', 'Olhar'], cobre + gasto + brilho + relevo, [F], dict(Cobre=0.0), extra={'Rep': repouso(False), 'RepFace': repouso(True)}, used_with_morph_targets=True, used_with_skeletal_mesh=True, **vidro)
    capa_com_geada()
    hlsl('M_Geada_Chao', ['geada_chao'], ['Lugar'], cobre + gasto, [F, ('tR', 'T_Ruido_Chao')], dict(Cobre=0.0, Molha=0.0, Raio=0.0, Avanca=0.0), dict(Boca=(0, 0, 0, 0), Rumo=(1, 0, 0, 0)), liga=COR, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
    hlsl('M_Caco', ['caco'], ['Face', 'Olhar'], gasto + brilho, [G], uvs=3, extra={'Quem': por_peca(2)}, liga=COR, used_with_instanced_static_meshes=True)


def materiais_da_lua(fim=''):
    """a lua que o Boris parte; com fim, a cópia que arde em verde para o Raff"""
    solido = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    luz = dict(blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, **solido)
    cobre, vai = [('Alfa', 1, PROP.MP_OPACITY)], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)]
    # a lua que se parte: os mesmos pedaços, pedras e bola de fogo da Terra, no tamanho dela e com eletricidade no lugar da lava
    some, poco = (dict(suga=0.0), dict(poco=(1, 0, 0, 1))) if fim else ({}, None)  # os pedaços da do Raff caem na massa dele
    lua = '#define ASTRO %d\n#define LUA%s' % ((4500, '\n#define SUGA') if fim else (850, ''))  # a do Raff é do tamanho de uma lua: RLUA, em Regras/Cena.h
    hlsl('M_Lua_Partida' + fim, ['espaco', 'lua_partida'], ['Solto', 'Centro', 'Face', 'Olho'], vai, [('tF', 'T_Lua'), ('tFn', 'T_Lua_N'), ('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N')], dict(t=0.0, racha=0.0, ex=0.0, giro=0.0, fogo=0.0, raios=0.0, verde=0.0, **some), poco, uvs=5, antes=lua, has_pixel_animation=True, two_sided=True, **solido)
    hlsl('M_Cascalho_Lua' + fim, ['espaco', 'cascalho'], ['Solto', 'Centro', 'Face'], vai, [], dict(t=0.0, racha=0.0, ex=0.0, giro=0.0, fogo=0.0, verde=0.0, **some), poco, uvs=2, antes=lua, two_sided=True, has_pixel_animation=True, **solido)
    hlsl('M_Fogo_Lua' + fim, ['espaco', 'fogo_terra'], ['Lugar', 'Centro', 'Olho', 'Fundo', 'FundoCena'], cobre, [], dict(t=0.0, ex=0.0, fogo=0.0, raioF=0.0, verde=0.0), antes=lua, disable_depth_test=True, **luz)


def material_da_fera(nome, antes=''):
    """o dragão das cenas; M_Fera_Fogo é o que o jogo usa, no Purgatório Carmesim do Mario e na cena do dragão"""
    hlsl(nome, ['fera'], ['Face', 'Olhar', 'Pixel', 'Lugar'], [('Mascara', 1, PROP.MP_OPACITY_MASK)], [], dict(t=0.0, a=1.0, nasce=1.0), dict(Cor=(1, 1, 1, 1)), uvs=4, has_pixel_animation=True, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, antes=antes)


def materiais_das_cenas(so_lua=False):
    solido = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    recorte = dict(blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, **solido)
    luz = dict(blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, **solido)
    cobre, mascara, vai = [('Alfa', 1, PROP.MP_OPACITY)], [('Mascara', 1, PROP.MP_OPACITY_MASK)], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)]
    materiais_da_lua()
    if so_lua:
        return
    material_da_fera('M_Fera')
    material_das_estrelas()
    materiais_da_terra()
    hlsl('M_Halo', ['espaco', 'halo'], ['Lugar', 'Centro', 'Olho'], cobre, [], dict(racha=0.0, ex=0.0), **luz)
    hlsl('M_Anel', ['espaco', 'anel'], [], cobre, [], dict(onda=0.0), uvs=1, **luz)
    hlsl('M_Lua', ['espaco', 'lua'], ['Lugar', 'Centro', 'Olho'], [], [('tF', 'T_Lua'), ('tFn', 'T_Lua_N')], dict(giro=0.0), **solido)
    hlsl('M_Clarao_Lua', ['espaco', 'clarao_lua'], [], cobre, [], uvs=1, **luz)
    materiais_do_sol()
    materiais_da_galaxia()
    materiais_do_raio()
    material_da_orbita()
    meteoro()


def compilou(*nomes):
    """espera compilar: conta escrita errada aparece aqui, e não no jogo"""
    for nome in nomes:
        try:
            q = MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome))
            n = q.get_editor_property('num_pixel_shader_instructions')
            unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto, {q.get_editor_property("num_samplers")} amostradores')
            if n <= 0:
                erros.append(f'{nome} não compilou')
        except RuntimeError as e:
            erros.append(f'{nome} não compilou: {e}')


def meteoro():
    """a pedra do Tengai Shinsei e o ar em chamas em volta dela; o relevo é de Ferramentas/cenas/meteoro.py, e a forma, de Content/Dados/meteoro.alto"""
    if mais_nova('T_Meteoro_N'):
        textura(os.path.join(FONTE, 'Arena', 'T_Meteoro_N.png'))
    m, _ = hlsl('M_Meteoro', ['espaco', 'meteoro'], ['Lugar', 'T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)],
                [('tM', 'T_Meteoro_N'), ('tA', 'T_Rocha'), ('tN', 'T_Rocha_N'), ('tR', 'T_Rocha_ARM')], dict(Raio=100.0, giro=0.0, calor=1.0, entrada=0.0), dict(Onde=(0, 0, 0, 0), rumo=(0, 0, -1, 0)), liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, has_pixel_animation=True)
    MEL.connect_material_property(constante(m, 0.22), '', PROP.MP_SPECULAR)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Meteoro')
    hlsl('M_Cauda_Meteoro', ['espaco', 'cauda_meteoro'], ['Lugar', 'Olho', 'Fundo', 'FundoCena', 'Pixel'], [('Alfa', 1, PROP.MP_OPACITY)], [], dict(Raio=100.0, forca=0.0, longo=7.0, t=0.0, passos=30.0), dict(Onde=(0, 0, 0, 0), rumo=(0, 0, -1, 0)), disable_depth_test=True, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)

    foto = lambda t, nome: [(t, 'T_Praca_' + nome), (t + 'n', f'T_Praca_{nome}_N')]  # os quarteirões que ela derruba
    hlsl('M_Ruina_Cidade', ['concreto', 'ruina_cidade'], ['Solto', 'Lugar', 'Face', 'Fundo', 'Olhar', 'T'], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET), ('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Normal', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)],
         foto('tC', 'Concreto') + foto('tT', 'Tijolo') + foto('tQ', 'Quebra'), {}, dict(Onda=(0, 0, 0, 0)), uvs=2, liga=PROP.MP_BASE_COLOR, tangent_space_normal=False, so_pixel=('Fundo', 'Olhar'), has_pixel_animation=True,
         max_world_position_offset_displacement=12000.0)  # o quanto um prédio desce: sem isso o Nanite recorta o entulho pelo lugar onde o prédio estava


def materiais_da_terra():
    """a Terra das cenas do espaço e o fogo dela no Ultimate do Dedos"""
    solido = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    hlsl('M_Terra', ['espaco', 'terra'], ['Solto', 'Centro', 'Face', 'Olho'], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)], [('tC', 'T_Planeta_Cor'), ('tF', 'T_Planeta'), ('tFn', 'T_Planeta_N'), ('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N'), ('tLe', 'T_Lava_E')], dict(t=0.0, racha=0.0, ex=0.0, giro=0.96, fogo=0.0, sai=0.0, inteira=0.0, golpe=0.0), uvs=5, has_pixel_animation=True, two_sided=True, **solido)
    hlsl('M_Fogo_Terra', ['espaco', 'explosao_terra'], ['Lugar', 'Centro', 'Olho', 'Fundo', 'FundoCena'], [('Alfa', 1, PROP.MP_OPACITY)], [], dict(t=0.0, ex=0.0, fogo=0.0, raioF=0.0, entra=0.0, sai=0.0, vaza=0.0, golpe=0.0, ar=0.0, nucleo=0.0), dict(eixo=(0, 0, -1, 1)), disable_depth_test=True, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, **solido)
    hlsl('M_Cascalho', ['espaco', 'cascalho'], ['Solto', 'Centro', 'Face'], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)], [], dict(t=0.0, racha=0.0, ex=0.0, giro=0.96, fogo=0.0), uvs=2, two_sided=True, has_pixel_animation=True, **solido)


def material_das_estrelas():
    """o céu das cenas do espaço; puxa e poco fazem ele escorrer para a massa do Raff"""
    hlsl('M_Estrelas', ['espaco', 'estrelas'], ['Lugar', 'Centro'], [], [], dict(t=0.0, brilho=1.0, puxa=0.0), dict(poco=(0, 0, -1, 1)), two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)


def material_da_orbita():
    """o espaço da transformação do Soberano: a Terra lá embaixo, a linha do ar, o sol e as estrelas, tudo numa bola só em volta da câmera (DKCena)"""
    hlsl('M_Orbita', ['espaco', 'atmosfera', 'nuvens', 'orbita'], ['Lugar', 'Olho', 'Pixel'], [], [('tF', 'T_Planeta')], dict(t=0.0, carga=0.0, altura=1.0, noite=0.0, furo=0.1), dict(sol=(0, -0.19, 0.98, 1), solDia=(0.737, 0.358, 0.573, 1)), two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)


def materiais_da_galaxia():
    """o que o Raff destrói: Marte, que ele arremessa, o sistema solar, a Via Láctea, e cópias da lua e do sol que ardem em verde"""
    material_das_estrelas()
    materiais_da_lua('_Raff')
    materiais_do_sol('_Raff')
    solido = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    luz = dict(blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, **solido)
    cobre, anel = [('Alfa', 1, PROP.MP_OPACITY)], ('tA', 'T_Saturno_Anel')
    hlsl('M_Saturno', ['espaco', 'saturno'], ['Lugar', 'Meio', 'Olho'], [], [('tF', 'T_Saturno'), anel], dict(giro=0.0, luzBola=0.0), dict(eixo=(0, 1, 0, 1), bola=(0, 0, 1, 1)), **solido)
    hlsl('M_Saturno_Anel', ['espaco', 'anel_saturno'], ['Lugar', 'Meio'], cobre, [anel], dict(luzBola=0.0, giro=0.0, quebra=0.0), dict(bola=(0, 0, 1, 1)), uvs=1, **luz)
    # Marte inteiro e em pedaços, as pedras e o fogo dele: os mesmos modelos da Terra. RMARTE, em Regras/Cena.h
    vai, dele = [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)], '#define ASTRO 7000\n#define LUA\n#define MARTE'
    hlsl('M_Marte', ['espaco', 'marte'], ['Lugar', 'Meio', 'Olho'], [], [('tF', 'T_Lua'), ('tFn', 'T_Lua_N')], dict(giro=0.0, luzBola=0.0), dict(eixo=(0, 1, 0, 1), bola=(0, 0, 1, 1)), **solido)
    hlsl('M_Marte_Partido', ['espaco', 'marte_partido'], ['Solto', 'Centro', 'Face', 'Olho'], vai, [('tF', 'T_Lua'), ('tFn', 'T_Lua_N'), ('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N')], dict(t=0.0, racha=0.0, ex=0.0, roda=0.0, fogo=0.0, suga=0.0), dict(eixo=(0, 1, 0, 1), poco=(1, 0, 0, 1)), uvs=5, antes=dele, has_pixel_animation=True, two_sided=True, **solido)
    hlsl('M_Cascalho_Marte', ['espaco', 'cascalho'], ['Solto', 'Centro', 'Face'], vai, [], dict(t=0.0, racha=0.0, ex=0.0, giro=1.357, fogo=0.0, verde=1.0, suga=0.0), dict(poco=(1, 0, 0, 1)), uvs=2, antes=dele, two_sided=True, has_pixel_animation=True, **solido)
    hlsl('M_Marte_Ceu', ['espaco', 'marte_ceu'], ['Lugar', 'Centro'], [], [], dict(t=0.0, gira=0.0, vel=0.0), dict(bola=(0, -1, 0, 1)), two_sided=True, **solido)
    hlsl('M_Marte_Chao', ['espaco', 'marte_chao'], ['Lugar', 'Centro', 'Face'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Normal', 3, PROP.MP_NORMAL), ('Fogo', 3, PROP.MP_EMISSIVE_COLOR)], [('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N')], dict(t=0.0, crava=0.0), dict(bola=(0, -1, 0, 1)), liga=PROP.MP_BASE_COLOR, tangent_space_normal=False)
    hlsl('M_Planeta', ['espaco', 'planeta'], ['Lugar', 'Meio', 'Olho'], [], [], dict(t=0.0, faixas=0.0, sorte=0.0), dict(corA=(0.5, 0.4, 0.3, 1), corB=(0.2, 0.15, 0.1, 1), luz=(1, 0, 0, 1), bola=(0, 0, 1, 1)), **solido)
    hlsl('M_Orbitas', ['espaco', 'orbitas'], ['Lugar', 'Centro'], cobre, [], dict(puxa=0.0), dict(poco=(0, 0, 0, 1)), **luz)
    hlsl('M_Fogo_Marte', ['espaco', 'fogo_terra'], ['Lugar', 'Centro', 'Olho', 'Fundo', 'FundoCena'], cobre, [], dict(t=0.0, ex=0.0, fogo=0.0, raioF=0.0, verde=1.0), antes=dele, disable_depth_test=True, **luz)
    hlsl('M_Massa', ['espaco', 'massa'], ['Lugar', 'Meio', 'Olho', 'Fundo', 'FundoCena'], cobre, [], dict(t=0.0, raio=6.0, forca=0.0), disable_depth_test=True, **luz)
    hlsl('M_Galaxia', ['espaco', 'galaxia'], [], cobre, [('tG', 'T_Galaxia')], dict(t=0.0, onda=0.0, puxa=0.0), dict(astro=(0, -0.42, 0, 1)), uvs=1, **luz)


def materiais_do_raio():
    """o Ultimate do Dedos: o corpo do rival se desfazendo"""
    recorte = dict(blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    mascara = [('Mascara', 1, PROP.MP_OPACITY_MASK)]
    hlsl('M_Desintegra', ['espaco', 'desintegra'], ['Face', 'Olhar'], mascara, [], dict(some=0.0), extra={'Rep': repouso(False)}, used_with_morph_targets=True, used_with_skeletal_mesh=True, **recorte)


def materiais_do_sol(fim=''):
    """o sol que o Marcão apaga: a bola que se parte (o mesmo modelo da Terra), o que sai para fora do disco e o jato do furo"""
    solido = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    luz = dict(blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, **solido)
    cobre, vai, anda, alvo = [('Alfa', 1, PROP.MP_OPACITY)], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)], dict(t=0.0, desde=0.0, apaga=0.0, verde=0.0, tam=1.0, bico=0.0), dict(alvo=(0, 0, 1, 1))
    hlsl('M_Sol' + fim, ['espaco', 'sol'], ['Solto', 'Centro', 'Face', 'Olho'], vai, [('tF', 'T_Sol'), ('tL', 'T_Rocha'), ('tLn', 'T_Rocha_N'), ('tLe', 'T_Lava_E')], anda, alvo, uvs=5, has_pixel_animation=True, two_sided=True, **solido)
    hlsl('M_Coroa' + fim, ['espaco', 'coroa'], ['Lugar', 'Centro', 'Olho'], cobre, [('tB', 'T_Sol_Borda')], anda, **luz)
    hlsl('M_Jato_Sol' + fim, ['espaco', 'jato_sol'], ['Lugar', 'Centro', 'Olho', 'Fundo', 'FundoCena'], cobre, [], anda, alvo, disable_depth_test=True, **luz)


def cartazes():
    """os lutadores da tela de carregamento. Antes, para refazer as fotos: o jogo com -DKCartaz, que as guarda em Fonte/Telas e fecha"""
    for f in sorted(glob.glob(os.path.join(FONTE, 'Telas', 'T_Cartaz_*.png'))):
        textura(f)
    hlsl('M_Cartaz', ['cartaz'], [], [('Alfa', 1, PROP.MP_OPACITY)], [('Foto', 'T_Cartaz_Dedos')], uvs=2, trocaveis=('Foto',), material_domain=unreal.MaterialDomain.MD_UI, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)


def materiais_das_telas():
    tela = dict(material_domain=unreal.MaterialDomain.MD_UI, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    cobre = [('Alfa', 1, PROP.MP_OPACITY)]

    def foto(m):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -1200, 0)
        x.set_editor_property('parameter_name', 'Foto')
        x.set_editor_property('texture', E.load_asset('/Game/Arena/T_Ruido'))
        x.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        return x
    if not E.does_asset_exist('/Game/Arena/T_Menu_Fundo'):
        textura(os.path.join(FONTE, 'Arena', 'T_Menu_Fundo.png'))
    hlsl('M_Tinta', ['tinta'], [], cobre, uvs=2, **tela)
    hlsl('M_Noite', ['noite'], [], cobre, [], dict(Tempo=0.0, Asp=1.78, Raio=0.0, Meio=0.71, Frente=0.0), dict(Cor=(0.1, 0.1, 0.8, 1)), uvs=2, **tela)
    hlsl('M_Palco', ['palco'], [], cobre, [], dict(Cinza=0.0), uvs=2, extra={'Foto': foto}, **tela)
    # o chefão da torre: por cima do corpo de qualquer lutador, e um pano só dele
    fogo = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    m, _ = hlsl('M_Sombra', ['sombra'], ['Face', 'Olhar'], cobre, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, used_with_morph_targets=True, used_with_skeletal_mesh=True, **fogo)
    hlsl('M_Capa_Sombra', ['sombra'], ['Face', 'Olhar'], [('Alfa', 1, PROP.MP_AMBIENT_OCCLUSION)], **fogo)


def parametro(m, nome, padrao, y):
    p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, y)
    p.set_editor_property('parameter_name', nome)
    p.set_editor_property('default_value', padrao)
    return p


def vezes(m, a, b, x, y):
    v = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, x, y)
    MEL.connect_material_expressions(a, '', v, 'A')
    MEL.connect_material_expressions(b, '', v, 'B')
    return v


def rastro(m):
    """fita que a lâmina deixa no ar: a cor e o quanto já sumiu vêm de cada vértice"""
    v = vezes(m, MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 0), parametro(m, 'Forca', 7.0, 200), -400, 0)
    MEL.connect_material_property(v, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def material_do_aco():
    """M_Aco: a lâmina do Boris, de aço escovado, com veios de raio dentro do metal que acendem com o ki"""
    m, _ = hlsl('M_Aco', ['aco'], ['T'], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Relevo', 3, PROP.MP_NORMAL), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR)], [], dict(Forca=0.0), dict(Cor=(0.2, 0.03, 1, 1)), uvs=1, liga=PROP.MP_BASE_COLOR)
    MEL.connect_material_property(constante(m, 0.95), '', PROP.MP_METALLIC)
    MEL.recompile_material(m)
    E.save_asset('/Game/Materiais/M_Aco')


def material_da_capa(nome='M_Capa'):
    """M_Capa: capa do Dedos com rasgos progressivos na barra inferior (UV.y > 0.55), queimaduras e cortes de espada. M_Capa_Sol: a mesma, enquanto o sol a queima na transformação"""
    tecido()
    sol = nome == 'M_Capa_Sol'
    hlsl(nome, ['pano', 'capa'], [], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Brilho', 3, PROP.MP_EMISSIVE_COLOR), ('Mascara', 1, PROP.MP_OPACITY_MASK), ('Relevo', 3, PROP.MP_NORMAL), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION), ('Espelho', 1, PROP.MP_SPECULAR), ('Passa', 3, PROP.MP_SUBSURFACE_COLOR)], PANO,
         dict(Dano=0.0, Queimado=0.0, Corte=0.0, **(dict(Sol=0.0) if sol else {})), antes='#define QUEIMA_SOL' if sol else '', uvs=1, liga=PROP.MP_BASE_COLOR, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, shading_model=FINO)


# como cada lutador queima no Amaterasu (materiais/carvao.hlsl). Foco: onde o fogo pega primeiro, no modelo em repouso (x para o lado, y para a frente, z para cima, em cm), e o atraso; Alcance: cm que ele anda até o fim; Rede e RedePano: o tamanho das placas do carvão; Fenda: quanto elas se abrem;
# AtrasoPele: quanto a pele resiste mais que a roupa; Buraco: quanto do pano some; Casca: a cor do carvão; Brasa_: a das rachaduras
QUEIMA = {
    'Boris': dict(Foco1=(16, 2, 143, 0), Foco2=(-12, 6, 60, 0.06), Alcance=125, Rede=5.0, RedePano=7.5, Fenda=0.11, AtrasoPele=0.06, Buraco=0.42, Casca=(0.011, 0.010, 0.014), Brasa_=(1.0, 0.22, 0.05)),  # dos ombros e da barra do uniforme
    'Dedos': dict(Foco1=(0, 12, 126, 0), Foco2=(0, -12, 148, 0), Alcance=130, Rede=4.6, RedePano=2.6, Fenda=0.10, AtrasoPele=0.10, Buraco=0.30, Casca=(0.007, 0.007, 0.008), Brasa_=(1.0, 0.27, 0.06)),  # do peito para fora; a malha do traje racha miúda, como vidro
    'Soberano': dict(Foco1=(0, -14, 148, 0), Foco2=(0, 10, 62, 0.10), Alcance=135, Rede=5.2, RedePano=4.2, Fenda=0.12, AtrasoPele=0.14, Buraco=0.26, Casca=(0.010, 0.010, 0.013), Brasa_=(1.0, 0.24, 0.04), Emblema=1),  # a capa primeiro; o A do peito fica em brasa por cima do carvão
    'Lee': dict(Foco1=(-13, 2, 22, 0), Foco2=(13, 2, 40, 0.03), Alcance=185, Rede=4.4, RedePano=6.2, Fenda=0.12, AtrasoPele=0.0, Buraco=0.46, Casca=(0.012, 0.011, 0.009), Brasa_=(1.0, 0.26, 0.05)),  # sobe das pernas; o macacão abre em buracos
    'Lee6': dict(Foco1=(-44, 2, 92, 0), Foco2=(44, 2, 92, 0), Alcance=120, Rede=5.4, RedePano=6.2, Fenda=0.15, AtrasoPele=-0.06, Buraco=0.46, Casca=(0.016, 0.009, 0.007), Brasa_=(1.0, 0.20, 0.03)),  # o sangue já fervia: começa pelas mãos, e a pele vai antes do pano
    'Lee8': dict(Foco1=(0, 10, 118, 0), Foco2=(0, 4, 160, 0.02), Alcance=120, Rede=7.0, RedePano=6.2, Fenda=0.20, AtrasoPele=-0.10, Buraco=0.52, Casca=(0.020, 0.009, 0.006), Brasa_=(1.0, 0.40, 0.09)),  # a pele já era brasa: racha fundo, do peito para fora, e arde mais claro
    'Raff': dict(Foco1=(-42, 0, 106, 0), Foco2=(40, 0, 112, 0.05), Alcance=120, Rede=5.8, RedePano=5.5, Fenda=0.13, AtrasoPele=-0.05, Buraco=0.32, Casca=(0.012, 0.011, 0.010), Brasa_=(1.0, 0.30, 0.06)),  # os braços nus primeiro; a armadura só pega fuligem e fica em brasa
    'Lendario': dict(Foco1=(0, 16, 124, 0), Foco2=(0, -14, 120, 0.05), Alcance=130, Rede=9.5, RedePano=6.0, Fenda=0.21, AtrasoPele=-0.03, Buraco=0.40, Casca=(0.014, 0.012, 0.010), Brasa_=(1.0, 0.46, 0.10)),  # o peito nu racha em placas grandes, com a energia dele vazando
    'Mario': dict(Foco1=(0, -12, 64, 0), Foco2=(18, 4, 118, 0.05), Alcance=125, Rede=3.8, RedePano=6.8, Fenda=0.08, AtrasoPele=0.24, Buraco=0.48, Casca=(0.013, 0.010, 0.009), Brasa_=(1.0, 0.32, 0.05)),  # vive no meio do fogo: a roupa se vai bem antes da pele, que racha fino
    'Roveda': dict(Foco1=(0, -12, 62, 0), Foco2=(-24, 2, 126, 0.05), Alcance=125, Rede=4.8, RedePano=6.4, Fenda=0.11, AtrasoPele=0.10, Buraco=0.42, Casca=(0.012, 0.010, 0.012), Brasa_=(1.0, 0.26, 0.05)),  # das abas e das mangas; a armadura só pega fuligem e fica em brasa
}
CARBONIZA = {  # material: (de quem, jeito, o que muda)
    'M_Boris': ('Boris', 'corpo'), 'M_Dedos': ('Dedos', 'corpo'), 'M_Dedos_Sol': ('Dedos', 'corpo'), 'M_Soberano': ('Soberano', 'corpo'), 'M_Soberano_Sol': ('Soberano', 'corpo'), 'M_Rosto_Soberano': ('Soberano', 'corpo'),
    'M_Raff': ('Raff', 'corpo'), 'M_Lendario': ('Lendario', 'corpo'), 'M_Mario': ('Mario', 'corpo'), 'M_Roveda': ('Roveda', 'corpo'),
    **{f'M_{q}': (q, 'corpo') for q in ('Lee', 'Lee6', 'Lee8')}, **{f'M_Rosto_{q}': (q, 'pele') for q in ('Lee', 'Lee6', 'Lee8')}, **{f'M_Mao_{q}': (q, 'pele') for q in ('Lee', 'Lee6', 'Lee8')}, **{f'M_Cabelo_{q}': (q, 'cabelo') for q in ('Lee', 'Lee6', 'Lee8')},
    'M_Capa': ('Dedos', 'capa'), 'M_Capa_Sol': ('Dedos', 'capa'), 'M_Capa_Soberano': ('Soberano', 'capa'), 'M_Capa_Mario': ('Mario', 'capa'), 'M_Capa_Roveda': ('Roveda', 'capa'),
    **{m: ('Boris', 'cabelo') for m in ('M_Pelo', 'M_Pelo_Boris', 'M_Pelo_Raff', 'M_Pelo_Soberano', 'M_Cabelo', 'M_Cabelo_Leve', 'M_Cabelo_Boris', 'M_Cabelo_Boris_Leve', 'M_Cabelo_Soberano', 'M_Cabelo_Soberano_Leve')},
    **{m: ('Boris', 'olho') for m in ('M_Olho', 'M_Olho_Boris', 'M_Olho_Raff', 'M_Olho_Lendario', 'M_Olho_Mario', 'M_Olho_Roveda', 'M_Olho_Lee', 'M_Boca')},
}


def carbonizar(refaz=False):
    """põe materiais/carvao.hlsl no fim de cada material de lutador, entre a conta dele e as saídas. Roda no fim de toda importação e só mexe em quem ainda não a tem; refaz: troca a conta de todos, que é o que a parte 'carvao' faz"""
    F, S = unreal.CustomMaterialOutputType, unreal.MaterialShadingModel
    conta, novos = le_material('comum') + '\n' + le_material('carvao'), []
    for nome, (quem, jeito) in CARBONIZA.items():
        m = E.load_asset('/Game/Materiais/' + nome)
        if not m:
            continue
        ja = MEL.get_material_property_input_node(m, PROP.MP_BASE_COLOR)
        tem = isinstance(ja, unreal.MaterialExpressionCustom) and ja.get_editor_property('description') == 'Carvao'
        if tem and not refaz:
            continue
        modo = m.get_editor_property('shading_model')
        q = {'Emblema': 0, 'Atraso': {'capa': -0.06, 'cabelo': 0.02, 'olho': 0.25}.get(jeito, 0), **QUEIMA[quem]}
        texto = ''.join(f'const float{len(v) if isinstance(v, tuple) else ""} {n} = ' + (f'float{len(v)}({", ".join(f"{float(x):.4f}" for x in v)})' if isinstance(v, tuple) else f'{float(v):.4f}') + ';\n' for n, v in q.items())
        texto = {'pele': '#define SO_PELE\n', 'capa': '#define SO_PANO\n#define FINO_\n', 'cabelo': '#define CABELO_\n', 'olho': '#define OLHO_\n'}.get(jeito, '') + texto + conta
        texto += '\n#undef SO_PELE\n#undef SO_PANO\n#undef FINO_\n#undef CABELO_\n#undef OLHO_\n'
        if tem:
            ja.set_editor_property('code', texto)
        else:
            x = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, 700, 0)
            x.set_editor_property('description', 'Carvao')
            x.set_editor_property('output_type', F.CMOT_FLOAT3)
            campos = [('Cor', 3, PROP.MP_BASE_COLOR, (0.5,) * 3, 'return'), ('Asp', 1, PROP.MP_ROUGHNESS, 0.5, 'Aspereza'), ('Rel', 3, PROP.MP_NORMAL, (0, 0, 1), 'Relevo'), ('Met', 1, PROP.MP_METALLIC, 0, 'Metal'), ('Bri', 3, PROP.MP_EMISSIVE_COLOR, (0,) * 3, 'Brilho'),
                      ('Pas', 1, PROP.MP_OPACITY, 0, 'Passa'), ('Mas', 1, PROP.MP_OPACITY_MASK, 1, 'Mascara')] + ([('Sub', 3, PROP.MP_SUBSURFACE_COLOR, (0,) * 3, 'SubCor')] if jeito == 'capa' else [])
            ini, fora, ligas, saidas = [], [], [], []
            for i, (n, largura, prop, falta, sai) in enumerate(campos):
                de = MEL.get_material_property_input_node(m, prop)
                porta = MEL.get_material_property_input_node_output_name(m, prop) if de else ''
                if not de:
                    de = constante(m, float(falta)) if largura == 1 else MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, 500, 300 + 80 * i)
                    if largura == 3:
                        de.set_editor_property('constant', unreal.LinearColor(*falta, 0))
                ligas.append((n, de, porta))
                # só volta para o material o que muda nele: o que não tinha conta e continua igual fica como estava
                if sai in ('return', 'Aspereza', 'Brilho') or (porta or MEL.get_material_property_input_node(m, prop)) and not (sai == 'Relevo' and jeito in ('cabelo', 'olho')) or sai == 'Mascara' and m.get_editor_property('blend_mode') == unreal.BlendMode.BLEND_MASKED:
                    saidas.append((sai, prop))
                if sai != 'return':
                    o = unreal.CustomOutput()
                    o.set_editor_property('output_name', sai)
                    o.set_editor_property('output_type', F.CMOT_FLOAT1 if largura == 1 else F.CMOT_FLOAT3)
                    fora.append(o)
            if jeito == 'capa':  # a capa balança solta do corpo: o lugar no pano faz as vezes do lugar no modelo, com a gola em cima
                uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, 300, 1500)
                antes = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, 500, 1500)
                antes.set_editor_property('output_type', F.CMOT_FLOAT3)
                antes.set_editor_property('description', 'Lugar no pano')
                e = unreal.CustomInput()
                e.set_editor_property('input_name', 'UV')
                antes.set_editor_property('inputs', [e])
                antes.set_editor_property('code', 'return float3((UV.x - 0.5) * 110, -14, 148 - UV.y * 140);')
                MEL.connect_material_expressions(uv, '', antes, 'UV')
            else:
                antes = None  # o mesmo ponto em repouso que a conta do lutador já usa: com mais um, não cabe no que o vértice manda ao pixel
                fila, vistos = [l[1] for l in ligas], set()
                while fila and not antes:
                    y = fila.pop()
                    if y and y.get_name() not in vistos:
                        vistos.add(y.get_name())
                        antes = y if isinstance(y, unreal.MaterialExpressionVertexInterpolator) and any(isinstance(z, unreal.MaterialExpressionPreSkinnedPosition) for z in MEL.get_inputs_for_material_expression(m, y)) else None
                        fila += MEL.get_inputs_for_material_expression(m, y)
                antes = antes or em_repouso(m)
            ligas += [('Antes', antes, ''), ('Carvao', parametro(m, 'Carvao', 0.0, 4600), ''), ('Brasa', parametro(m, 'Brasa', 1.0, 4700), '')]
            for n, _, _ in ligas:
                e = unreal.CustomInput()
                e.set_editor_property('input_name', n)
                ini.append(e)
            x.set_editor_property('inputs', ini)
            x.set_editor_property('additional_outputs', fora)
            x.set_editor_property('code', texto)
            for n, y, s in ligas:
                if not MEL.connect_material_expressions(y, s, x, n):
                    erros.append(f'{nome}: o carvão não recebeu {n}')
            for s, p in saidas:
                if not MEL.connect_material_property(x, s, p):
                    erros.append(f'{nome}: o carvão não ligou {s}')
        MEL.recompile_material(m)
        E.save_asset('/Game/Materiais/' + nome)
        novos.append(nome)
    if novos:
        compilou(*novos)


partes = sys.argv[1:] or ['arena', 'materiais', 'dedos', 'soberano', 'marcao', 'boris', 'raff', 'lendario', 'mario', 'roveda', 'sons']
INTEIRAS = ('SM_Terra.glb', 'SM_Cascalho.glb', 'SM_Bola.glb', 'SM_Placa.glb', 'SM_Bloco_Gelo.glb', *(f'SM_Capacete_Roveda_{i:02d}.glb' for i in range(20)))
if 'arena' in partes:
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'T_*'))):
        textura(a)
if 'arena' in partes or 'formas' in partes:
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'SM_*.glb'))):
        forma(a, os.path.basename(a) in INTEIRAS)
if 'novos' in partes:  # só o que está em Fonte/Arena e ainda não entrou, sem mexer no resto
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'T_*')) + glob.glob(os.path.join(FONTE, 'Arena', 'SM_*.glb'))):
        if not E.does_asset_exist('/Game/Arena/' + os.path.splitext(os.path.basename(a))[0]):
            forma(a, os.path.basename(a) in INTEIRAS) if a.endswith('.glb') else textura(a)
if {'praca', 'praca_texturas'} & set(partes):  # as fotos dos materiais (Ferramentas/arena/praca_texturas.sh e praca_fotos.mjs)
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'T_Praca_*.png'))):
        textura(a)
if 'horizonte_leve' in partes:  # só a versão da qualidade baixa; antes, node Ferramentas/arena/horizonte.mjs . leve
    for a in sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_Horizonte_L_*.glb'))):
        forma_de_longe(a)
if 'horizonte' in partes:  # só a cidade ao longe; antes, node Ferramentas/arena/horizonte.mjs .
    for a in sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_Horizonte_*.glb'))):
        forma_de_longe(a)
    material_do_horizonte()
if 'cidade' in partes:  # os prédios, as casas e as árvores dela; antes, node Ferramentas/arena/cidade.mjs . (uns 12 minutos)
    for i, a in enumerate(sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_Cidade_*.glb')))):  # as oito primeiras são o anel de perto
        no_nanite(a, 1 if i < 8 else 0)
    material_da_cidade()
if 'transito' in partes:  # os carros da cidade; antes, node Ferramentas/arena/transito.mjs .
    for i in range(6):
        no_nanite(os.path.join(FONTE, 'Praca', f'SM_Transito_{i}.glb'), None, 0.06)
        forma_de_longe(os.path.join(FONTE, 'Praca', f'SM_Transito_Luz_{i}.glb'))
    materiais_do_transito()
if 'transito_materiais' in partes:
    materiais_do_transito()
if 'horizonte_materiais' in partes:
    material_do_horizonte()
    material_da_cidade()
if 'entorno' in partes:  # os quarteirões em volta da Praça Sete, até o fim do mapa, e a neblina que vai com a luta; antes, node Ferramentas/arena/entorno.mjs .
    for a in sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_Entorno_*.glb'))):
        forma(a, True)
    nevoa_da_praca()
if 'praca_predios' in partes:  # só os prédios, cada um numa peça, e a cidade atrás deles
    for a in sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_Predio_*.glb'))) + [os.path.join(FONTE, 'Praca', 'SM_Praca_Cidade.glb')]:
        forma(a, True)
if 'praca' in partes:  # a Praça Sete inteira; antes, node Ferramentas/arena/praca.mjs . faz os modelos em Fonte/Praca
    for a in sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_*.glb'))):
        if 'SM_Horizonte' in a:
            forma_de_longe(a)
            continue
        if 'SM_Cidade_' in a or 'SM_Transito_' in a:  # horizonte e transito
            continue
        if 'SM_Arvore_' in a:  # arvores_da_praca
            continue
        forma(a, 'SM_Praca_Chao' not in a)  # sem simplificar: as janelas e as lajes finas se deformavam. O chão fica em Nanite, que é quem o quebra em relevo
if {'praca', 'carros', 'carros_malha'} & set(partes):  # os carros de verdade (Ferramentas/arena/carros_reais.py); carros_malha: só a forma deles
    for a in sorted(glob.glob(os.path.join(FONTE, 'Carros', 'T_*.png'))) if 'carros_malha' not in partes else []:
        textura(a)
    for a in sorted(glob.glob(os.path.join(FONTE, 'Carros', 'SM_*.glb'))):
        picado = os.path.join(FONTE, 'Carros_Malha', os.path.basename(a))  # a mesma forma com mais pontos, para a lataria dobrar (Ferramentas/arena/carros_malha.mjs)
        forma(picado if os.path.exists(picado) else a)
    if 'carros' in partes and 'praca' not in partes:
        material_do_carro()
if 'explosao' in partes:  # só o filme da explosão de gasolina (Ferramentas/arena/explosao_gasolina.py) e o material que passa os filmes
    textura(os.path.join(FONTE, 'Arena', 'T_Fx_Gasolina.png'))
    material_do_filme()
    n = MEL.get_statistics(E.load_asset('/Game/Materiais/M_Filme')).get_editor_property('num_pixel_shader_instructions')
    unreal.log(f'IMPORTAR: M_Filme: {n} instruções por ponto')
    if n <= 0:
        erros.append('M_Filme não compilou')
if 'carro' in partes:  # só o material dos carros
    material_do_carro()
if 'praca_fotos' in partes:  # só as fotos das paredes
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'T_Praca_*.png'))):
        if not a.endswith(('Asfalto_ARM.png', 'Piso_ARM.png', 'Folha.png')) and mais_nova(os.path.splitext(os.path.basename(a))[0]):
            textura(a)
if 'asfalto' in partes:  # só o chão da Praça Sete: as fotos do asfalto (Ferramentas/arena/praca_asfalto.mjs), M_Chao_Praca e as placas dele
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'T_Praca_Asfalto*.png'))):
        if not a.endswith('Asfalto_ARM.png') and mais_nova(os.path.splitext(os.path.basename(a))[0]):  # a antiga, que ninguém mais usa
            textura(a)
    chao_da_praca()
    materiais_da_ruina(True)
    for nome in ('M_Chao_Praca', 'M_Placa_Praca', 'M_Placa_Lado'):  # espera compilar: conta escrita errada aparece aqui, e não no jogo
        q = MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome))
        n = q.get_editor_property('num_pixel_shader_instructions')
        unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto, {q.get_editor_property("num_samplers")} amostradores')
        if n <= 0:
            erros.append(f'{nome} não compilou')
if 'praca_arvores' in partes:  # só as árvores e o guarda-corpo: antes, node Ferramentas/arena/praca.mjs . e node Ferramentas/arena/arvore.mjs .
    for a in ('SM_Praca_Rua', 'SM_Praca_Arvores', 'SM_Praca_Grade'):
        forma(os.path.join(FONTE, 'Praca', a + '.glb'), True)
    folhagem_da_praca()
if {'praca', 'praca_arvores'} & set(partes):
    arvores_da_praca()
if {'praca', 'praca_materiais'} & set(partes):
    materiais_da_praca()
if 'praca_paredes' in partes:
    materiais_das_paredes()
if 'lasca_praca' in partes:  # só os pedaços soltos da Praça Sete
    lasca_da_praca()
if 'gelo' in partes:  # só o do Sopro Congelante
    for a in ('T_Geada', 'T_Gelo', 'T_Gelo_N'):
        textura(os.path.join(FONTE, 'Arena', a + '.png'))
    forma(os.path.join(FONTE, 'Arena', 'SM_Bloco_Gelo.glb'), True)
    materiais_do_gelo()
if 'sol' in partes:  # só o sol da cena final do Marcão
    for a in ('T_Sol', 'T_Sol_Borda'):
        textura(os.path.join(FONTE, 'Arena', a + '.png'))
    materiais_do_sol()
if 'terra' in partes:  # só a Terra vista do espaço, com os mapas de perto, e a explosão dela
    for a in ('T_Planeta_Cor.jpg', 'T_Planeta_N.png'):
        de, para = os.path.join(FONTE, 'Arena', a), os.path.join(RAIZ, 'Content', 'Arena', os.path.splitext(a)[0] + '.uasset')
        if not os.path.exists(para) or os.path.getmtime(de) > os.path.getmtime(para):  # são enormes: só quando mudam
            textura(de)
    materiais_da_terra()
if 'meteoro' in partes:  # só a pedra do Tengai Shinsei e o fogo da queda dela
    meteoro()
    compilou('M_Meteoro', 'M_Cauda_Meteoro', 'M_Ruina_Cidade')
if 'orbita' in partes:  # só o espaço da transformação do Soberano
    material_da_orbita()
if 'colossal' in partes:  # só o que o Ultimate do Dedos usa: o corpo do rival se desfazendo
    materiais_do_raio()
if 'galaxia' in partes:  # só o que o especial e o final do Raff usam
    for a in ('T_Saturno', 'T_Saturno_Anel', 'T_Galaxia'):
        textura(os.path.join(FONTE, 'Arena', a + '.png'))
    materiais_da_galaxia()
if 'cenas' in partes and 'arena' not in partes:
    for a in ['T_Planeta.png', 'T_Planeta_Cor.jpg', 'T_Planeta_N.png', 'T_Lua.png', 'T_Lua_N.png', 'T_Sol.png', 'T_Sol_Borda.png', 'T_Saturno.png', 'T_Saturno_Anel.png', 'T_Galaxia.png']:
        textura(os.path.join(FONTE, 'Arena', a))
    for a in ['SM_Terra', 'SM_Cascalho', 'SM_Bola', 'SM_Placa']:
        forma(os.path.join(FONTE, 'Arena', a + '.glb'), True)
if 'materiais' in partes:  # depois da arena: usam as texturas dela
    material_da_capa()
    material('M_Rastro', rastro, dois_lados=True, energia=True)
    material_do_aco()
if 'materiais' in partes or 'efeitos' in partes:
    materiais_da_arena()
    material_da_chuva()
    materiais_dos_efeitos()
    materiais_da_ruina()
if 'materiais' in partes or 'cenas' in partes:
    materiais_das_cenas()
if 'raios' in partes:  # só o que a tempestade do Boris usa: fogo negro, relâmpagos, nuvens e a lua que se parte
    material_do_ceu()
    materiais_dos_efeitos(True)
    materiais_das_cenas(True)
if 'vfx' in partes:  # só os shaders de raios, fogo, aura, bola e as roupas (Boris e Raff)
    N = ('tN', 'T_Ruido')
    luz = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)
    cobre = [('Alfa', 1, PROP.MP_OPACITY)]
    prof = ['Vc', 'Fundo', 'FundoCena']
    material_do_filme()
    material_da_luz()
    hlsl('M_Raio', ['feixe', 'raio'], prof, cobre, [N], uvs=8, disable_depth_test=True, **luz)
    hlsl('M_Aura', ['aura'], prof, cobre, [('tF', 'T_Fx_Chama'), N], uvs=8, **luz)
    material_da_aura_solar()
    hlsl('M_Bola', ['bola'], prof, cobre, [('tF', 'T_Fx_Fogo'), N], uvs=8, **luz)
    material_do_capim()
    materiais_das_arvores()
    pele_do_boris()
    pele_do_raff()
    pele_do_mario()
if 'solar' in partes:  # só a aura do Soberano
    material_da_aura_solar()
if 'queima' in partes:  # só o que o sol faz na transformação do Dedos: as duas roupas e a capa
    roupas_ao_sol()
    for nome in ('M_Dedos_Sol', 'M_Soberano_Sol', 'M_Capa_Sol'):  # espera compilar: conta escrita errada aparece aqui, e não no jogo
        try:
            unreal.log(f"IMPORTAR: {nome}: {MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome)).get_editor_property('num_pixel_shader_instructions')} instruções por ponto")
        except RuntimeError as e:
            erros.append(f'{nome} não compilou: {e}')
if 'feixe' in partes:  # só os raios de energia
    material_do_raio()
if 'vento' in partes:  # só o capim, árvores e as roupas (vento global)
    material_do_capim()
    materiais_das_arvores()
    pele_do_boris()
    pele_do_raff()
    pele_do_mario()
if 'arvores' in partes or 'arvore' in partes:
    materiais_das_arvores()
if 'visual_aaa' in partes:  # coqueiros AAA + overhaul gráfico (céu HDRI, mar planar, chão e pedras PBR)
    materiais_das_arvores()
    material_do_ceu()
    material_do_mar()
    R = ('tR', 'T_Ruido_Chao')
    relevo, gasto, chapado = [('Normal', 3, PROP.MP_NORMAL)], [('Aspereza', 1, PROP.MP_ROUGHNESS), ('Oclusao', 1, PROP.MP_AMBIENT_OCCLUSION)], dict(tangent_space_normal=False)
    material_do_chao()
    mundo = 'float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy);'
    for nome, mapa, escala, topo, cor in (('M_Pedra', 'T_Paredao', 0.16, 1.0, 'ffffff'), ('M_Montanhas', 'T_Paredao', 0.022, 1.0, 'ffffff')):
        m, _ = hlsl(nome, ['pedra'], ['Lugar', 'Face'], relevo + gasto, [('tA', mapa), ('tAn', mapa + '_N'), ('tAr', mapa + '_ARM'), ('tG', 'T_Grama'), R], dict(Escala=escala, Topo=topo), dict(Tinta=tinta(cor)), antes=mundo, liga=PROP.MP_BASE_COLOR, **chapado)
        MEL.connect_material_property(constante(m, 0.25), '', PROP.MP_SPECULAR)
        MEL.recompile_material(m)
        E.save_asset('/Game/Materiais/' + nome)
    material_do_capim()
    pele_do_boris()
    pele_do_raff()
    pele_do_mario()
if 'dano' in partes:  # só o chão que quebra: os três chãos, as placas, o poço, a brasa, o capim e o carimbo do mapa de dano
    a = E.load_asset('/Game/Arena/SM_Praca_Chao')
    n = a.get_editor_property('nanite_settings')
    if not n.get_editor_property('enabled'):  # sem Nanite o asfalto não ganha relevo
        for k, v in dict(enabled=True, keep_percent_triangles=1.0, trim_relative_error=0.0).items():
            n.set_editor_property(k, v)
        a.set_editor_property('nanite_settings', n)
        E.save_asset('/Game/Arena/SM_Praca_Chao')
    material_do_chao()
    materiais_da_ruina()
    chao_da_praca()
    material_do_capim()
    chao_do_fim()
    for nome in ('M_Chao', 'M_Chao_Praca', 'M_Chao_Fim', 'M_Capim', 'M_Poco', 'M_Placa', 'M_Placa_Praca', 'M_Placa_Lado', 'M_Racha', 'M_Carimbo'):  # espera compilar: conta escrita errada aparece aqui, e não no jogo
        q = MEL.get_statistics(E.load_asset('/Game/Materiais/' + nome))
        n = q.get_editor_property('num_pixel_shader_instructions')
        unreal.log(f'IMPORTAR: {nome}: {n} instruções por ponto, {q.get_editor_property("num_samplers")} amostradores')
        if n <= 0:
            erros.append(f'{nome} não compilou')
if {'fim', 'materiais', 'efeitos'} & set(partes):  # o planeta destruído
    materiais_do_fim()
    if 'fim' in partes:  # a fumaça com volume e as gotas de lava
        material_da_nevoa()
        material_da_luz()
if 'capim' in partes:
    material_do_capim()
if 'capa' in partes:
    material_da_capa()
    capa_com_geada()
if 'rostos' in partes or 'dano_trajes' in partes:  # recompila todos os lutadores (trajes + desgaste + rostos/lip-sync) e as capas
    pele_do_boris()
    pele_do_dedos()
    pele_do_dedos('Soberano')
    pele_do_raff()
    pele_do_marcao()
    pele_do_mario()
    material_da_capa()
    capa_do_soberano()
if 'melhorias' in partes:  # reimporta apenas os materiais das melhorias (árvores, capa e corpos)
    material_da_arvore()
    material_da_capa()
    pele_do_boris()
    pele_do_dedos()
    pele_do_dedos('Soberano')
    pele_do_raff()
    pele_do_mario()
if 'materiais' in partes or 'telas' in partes or 'menu' in partes:
    if 'menu' in partes:
        textura(os.path.join(FONTE, 'Arena', 'T_Menu_Fundo.png'))
    materiais_das_telas()
for quem in ('Dedos', 'Soberano', 'Marcao', 'Boris', 'Raff', 'Lendario', 'Mario', 'Roveda', 'Lee', 'Lee6', 'Lee8'):
    if quem.lower() in partes or (quem in ('Lee6', 'Lee8') and 'lee' in partes):
        lutador(quem)
    if quem.lower() in partes or (quem in ('Lee6', 'Lee8') and 'lee' in partes) or 'relevo' in partes:
        relevo(quem)
if 'aco' in partes:  # só o material da lâmina do Boris
    material_do_aco()
if 'espadas' in partes:  # só a espada e a bainha do Boris, e o Nanite das do Mario
    espada('Boris')
    espada_sem_nanite('Mario')
for p in partes:
    if p.startswith('clipe='):
        clipe(*p[6:].split('/'))
if {'dedos', 'pele_dedos', 'pele', 'materiais', 'efeitos'} & set(partes):  # pele_dedos: só as peles dele e do Soberano, sem reimportar os modelos
    pele_do_dedos()
if {'soberano', 'dedos', 'pele_dedos', 'pele', 'materiais', 'efeitos'} & set(partes):
    pele_do_dedos('Soberano')
if {'soberano', 'capa', 'materiais', 'efeitos'} & set(partes):
    capa_do_soberano()
if {'boris', 'pele_boris', 'olho', 'roupas', 'materiais', 'efeitos'} & set(partes):
    pele_do_boris()
if 'cabelos' in partes:  # só o material das mechas de todos
    cabelos()
if 'olho_real' in partes:  # só os olhos do Raff, do Mario e do Roveda
    olho_real('Raff')
    olho_real('Mario')
    olho_real('Roveda')
if {'raff', 'pele_raff', 'roupas', 'materiais', 'efeitos'} & set(partes):  # pele_raff: só a pele, sem reimportar o modelo
    pele_do_raff()
if {'lendario', 'pele_lendario', 'roupas', 'materiais', 'efeitos', 'acabamento'} & set(partes):  # o Raff transformado; pele_lendario: só a pele, sem reimportar o modelo
    pele_do_lendario()
if {'mario', 'pele_mario', 'roupas', 'materiais', 'efeitos'} & set(partes):  # pele_mario: só o material do corpo
    pele_do_mario()
if {'mario', 'mario_panos', 'roupas', 'materiais', 'efeitos'} & set(partes):  # mario_panos: só a capa e a espada
    panos_do_mario()
if {'mario', 'mario_panos', 'materiais', 'cenas', 'mario_fogo'} & set(partes):  # mario_fogo: só o fogo dele e o dragão
    material_da_fera('M_Fera_Fogo')
    material_do_fogo_do_mario()
if {'roveda', 'pele_roveda', 'roupas', 'rostos', 'materiais', 'efeitos', 'acabamento'} & set(partes):  # pele_roveda: só o material do corpo, sem reimportar o modelo
    pele_do_roveda()
if {'roveda', 'roveda_panos', 'roveda_formas', 'roupas', 'materiais', 'efeitos', 'acabamento'} & set(partes):  # roveda_panos: só a capa, o capacete e o ferro; roveda_formas: traz de novo também os modelos do capacete e do ferro
    panos_do_roveda()
if 'tigre' in partes:  # o modelo, os clipes e o material do Tigre de Brasa; tigre_materiais: só os materiais
    tigre()
elif {'tigre_materiais', 'materiais', 'efeitos'} & set(partes):
    materiais_do_tigre()
if {'marcao', 'pele', 'materiais', 'efeitos'} & set(partes):
    pele_do_marcao()
if 'longe_lee' in partes:
    longe_do_lee()
if {'lee', 'pele_lee', 'pele', 'rostos', 'materiais', 'efeitos'} & set(partes):  # pele_lee: só as peles dele, sem reimportar o modelo
    pele_do_lee()
for quem in COM_MUSCULO:  # depois da pele, que refaz as peças e as versões de longe; reimportar o modelo apaga a musculatura, então ela volta aqui
    if {'musculos', 'musculos=' + quem, quem.lower()} & set(partes) or (quem in ('Lee6', 'Lee8') and 'lee' in partes):
        musculos(quem)
if 'pedras' in partes:  # só o material da pedra quebrada
    pedra_quebrada()
if 'sons' in partes:
    # só os que faltam: importar de novo muda o arquivo mesmo com o som igual. Para trocar um som, apague antes o de Content/Sons
    todos = sorted(glob.glob(os.path.join(FONTE, 'Sons', '*.ogg')) + glob.glob(os.path.join(FONTE, 'Vozes', '*.wav')))
    novos = [s for s in todos if not E.does_asset_exist('/Game/Sons/' + os.path.splitext(os.path.basename(s))[0])]
    if novos:
        importar(novos, '/Game/Sons')
if 'acabamento' in partes:  # todos os lutadores, com o relevo de perto e a pele que espalha a luz, as capas e o aço
    pele_do_dedos()
    pele_do_dedos('Soberano')
    pele_do_boris()
    pele_do_raff()
    pele_do_marcao()
    pele_do_mario()
    pele_do_lee()
    panos_do_mario()
    material_da_capa()
    capa_do_soberano()
    material_do_aco()
if 'cenario' in partes:  # chão, pedras, mar, céu, névoa, capim, árvores, marcas, rachaduras e a fumaça
    materiais_da_arena()
    materiais_da_ruina()
    material_do_filme()
if 'imagem' in partes:  # só a lente, o filme e a correção de cor
    material_da_imagem()
if 'ceu' in partes:  # só o céu da ilha e o da praça
    material_do_ceu()
    material_do_ceu('M_Ceu_Praca')
if 'chuva' in partes:  # só a chuva da tempestade do Boris
    material_da_chuva()
if 'luz' in partes:  # só as luzes, os cortes e as ondas
    material_da_luz()
if 'velocidade' in partes:  # só o borrão do fundo no voo rápido
    material_da_velocidade()
if 'quebra' in partes:  # só o material dos prédios que se quebram por dentro
    material_da_quebra()
if 'predios' in partes or any(p.startswith('predios_') for p in partes):  # os oito da praça, por dentro; antes, node Ferramentas/arena/predios.mjs . — predios_03: só um deles
    for f in sorted(glob.glob(os.path.join(FONTE, 'Praca', 'SM_Quebra_*.glb'))):
        if 'predios' in partes or 'predios_' + os.path.basename(f)[10:12] in partes:
            predio_quebrado(f)
if 'berro' in partes:  # só a luz do grito do Raff
    material_do_berro()
if 'cartazes' in partes:  # só os lutadores da tela de carregamento
    cartazes()
if 'musicas' in partes:
    # tocadas do disco, aos poucos: são onze minutos de som
    todas = sorted(glob.glob(os.path.join(FONTE, 'Musicas', '*.ogg')))
    novas = [s for s in todas if not E.does_asset_exist('/Game/Musicas/' + os.path.splitext(os.path.basename(s))[0])]
    if novas:
        importar(novas, '/Game/Musicas')
    for s in novas:
        som = E.load_asset('/Game/Musicas/' + os.path.splitext(os.path.basename(s))[0])
        som.set_editor_property('looping', 'especial_' not in s)
        som.set_editor_property('virtualization_mode', unreal.VirtualizationMode.PLAY_WHEN_SILENT)
if set(partes) - {'sons', 'musicas', 'cartazes', 'meteoro', 'terra'}:  # carvao: só o corpo que o Amaterasu carboniza
    carbonizar('carvao' in partes)
E.save_directory('/Game', only_if_is_dirty=True, recursive=True)
for e in erros:
    unreal.log_error('IMPORTAR: ' + e)
unreal.log('IMPORTAR: ' + ('com problemas' if erros else 'tudo certo'))

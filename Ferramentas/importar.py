"""Leva a arena, os lutadores, os sons e os materiais para dentro do Unreal. Pode rodar de novo: substitui o que já existe.
Uso, com o editor fechado:
  UnrealEditor-Cmd.exe Darkatos.uproject -run=pythonscript -script="<projeto>/Ferramentas/importar.py" -AllowCommandletRendering
Para refazer só uma parte, ponha arena, formas (só os modelos dela), materiais, efeitos (só os da arena e dos poderes), cenas (o que só aparece nos especiais e nos finais), telas (menus e placar), dedos, marcao, boris ou sons depois do nome do script, dentro das aspas.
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


def mover(de, para):
    if de == para:
        return
    if E.does_asset_exist(para):
        E.delete_asset(para)
    if not E.rename_asset(de, para):
        erros.append(f'não consegui mover {de} para {para}')


def lutador(quem):
    """modelo e animações de Fonte/Modelos/SK_<quem>.glb, feito por Ferramentas/animar"""
    pasta = '/Game/' + quem
    with open(os.path.join(FONTE, 'Modelos', f'SK_{quem}.glb'), 'rb') as f:
        n = struct.unpack('<I', f.read(20)[12:16])[0]
        glb = json.loads(f.read(n))
    nomes = [a['name'] for a in glb['animations']]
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
        for peca in ('SM_Espada', 'SM_Bainha'):
            importar([os.path.join(FONTE, 'Modelos', peca + '.glb')], f'{pasta}/{peca}_Bruto')
            for c in E.list_assets(f'{pasta}/{peca}_Bruto', recursive=True):
                if isinstance(E.load_asset(c.split('.')[0]), unreal.StaticMesh):
                    mover(c.split('.')[0], f'{pasta}/{peca}')
            if not E.does_asset_exist(f'{pasta}/{peca}'):
                erros.append(f'{quem}: {peca} não entrou')
    unreal.log(f'Lutador {quem}: {len(achadas)} de {len(nomes)} animações')


def relevo(quem):
    """o mapa de relevo dos lutadores já vem com o verde para baixo, como o Unreal usa; o importador supõe o contrário e inverte, e aí a luz quebra nas emendas do rosto"""
    for c in E.list_assets(f'/Game/{quem}/Bruto', recursive=True):
        o = E.load_asset(c.split('.')[0])
        if isinstance(o, unreal.Texture2D) and o.get_name().endswith('_Normal') and o.get_editor_property('flip_green_channel'):
            o.set_editor_property('flip_green_channel', False)
            E.save_loaded_asset(o)


def material(nome, montar, dois_lados=False, energia=False):
    c = '/Game/Materiais/' + nome
    if E.does_asset_exist(c):
        E.delete_asset(c)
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


def por_peca(quantos):
    """números que cada cópia do modelo leva consigo"""
    def faz(m):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionPerInstanceCustomData3Vector, -1000, 900)
        x.set_editor_property('data_index', 0)
        return x
    return faz


def cena_pronta(qual):
    def faz(m):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -1000, 300 * (1 + qual.value % 5))
        x.set_editor_property('scene_texture_id', qual)
        return x
    return faz


def gelo(m):
    """cristal em volta de quem congelou"""
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    for cor, p in (('aee9ff', PROP.MP_BASE_COLOR), ('3a86b8', PROP.MP_EMISSIVE_COLOR)):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
        v = tinta(cor)
        k = 0.5 if p == PROP.MP_EMISSIVE_COLOR else 1
        c.set_editor_property('constant', unreal.LinearColor(v[0] * k, v[1] * k, v[2] * k, 1))
        MEL.connect_material_property(c, '', p)
    for v, p in ((0.12, PROP.MP_ROUGHNESS), (0.55, PROP.MP_OPACITY)):
        MEL.connect_material_property(constante(m, v), '', p)


def textura(arquivo):
    """fotos do cenário, mapas de relevo (_N), filmes de fogo e fumaça (T_Fx_) e ruídos"""
    nome = os.path.splitext(os.path.basename(arquivo))[0]
    importar([arquivo], '/Game/Arena')
    t = E.load_asset('/Game/Arena/' + nome)
    if not t:
        erros.append(f'{nome} não entrou')
        return
    filme, ruido = nome.startswith('T_Fx_'), nome.startswith('T_Ruido')
    t.set_editor_property('srgb', not (filme or ruido or nome.endswith('_N')))
    t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP if ruido else unreal.TextureCompressionSettings.TC_BC7)
    inteira = nome in ('T_Ceu', 'T_Planeta', 'T_Lua')
    if filme or inteira:  # quadros vizinhos não podem se misturar
        t.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        t.set_editor_property('address_x', unreal.TextureAddress.TA_WRAP if inteira else unreal.TextureAddress.TA_CLAMP)
        t.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    t.set_editor_property('never_stream', filme or ruido or inteira)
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
    'Solto': (unreal.MaterialExpressionWorldPosition, ''),  # onde o ponto estava antes de o material mexer nele
}


def hlsl(nome, arquivos, entradas, saidas=(), texturas=(), numeros=None, cores=None, uvs=0, antes='', extra=None, tipo=unreal.CustomMaterialOutputType.CMOT_FLOAT3, liga=PROP.MP_EMISSIVE_COLOR, **opcoes):
    """material com a conta escrita em Ferramentas/materiais; saidas: (nome, quantos números, onde liga)"""
    c = '/Game/Materiais/' + nome
    if E.does_asset_exist(c):
        E.delete_asset(c)
    m = FERR.create_asset(nome, '/Game/Materiais', unreal.Material, unreal.MaterialFactoryNew())
    for k, v in opcoes.items():
        m.set_editor_property(k, v)
    if nome in ('M_Capim', 'M_Chao', 'M_Lasca', 'M_Montanhas', 'M_Pedra'):  # vestem modelos em Nanite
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
        x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObject, -1200, len(ligas) * 120)
        o = E.load_asset('/Game/Arena/' + arquivo)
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
        ligas.append((n, x, ''))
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
    no.set_editor_property('code', ''.join(f'{TIPO[q]} {n} = 0;\n' for n, q, _ in empurra) + texto)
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
        v.set_editor_property('inputs', ini)
        v.set_editor_property('code', ''.join(f'{TIPO[k]} {a} = 0;\n' for a, k, _ in [*empurra, *saidas]) + texto[:texto.rindex('return ')] + f'return {n};')
        for a, x, s in ligas:
            if not MEL.connect_material_expressions(x, s, v, a):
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


def materiais_da_arena():
    COR = PROP.MP_BASE_COLOR
    relevo = [('Normal', 3, PROP.MP_NORMAL)]
    chapado = dict(tangent_space_normal=False)
    R = ('tR', 'T_Ruido_Chao')
    fosco = lambda m, v=0.93, brilho=0.25: [MEL.connect_material_property(constante(m, x), '', p) for x, p in ((v, PROP.MP_ROUGHNESS), (brilho, PROP.MP_SPECULAR))]
    m, _ = hlsl('M_Chao', ['chao'], ['Lugar'], relevo + [('Aspereza', 1, PROP.MP_ROUGHNESS)], [('tG', 'T_Grama'), ('tGn', 'T_Grama_N'), ('tT', 'T_Terra'), ('tTn', 'T_Terra_N'), R], liga=COR, **chapado)
    MEL.connect_material_property(constante(m, 0.1), '', PROP.MP_SPECULAR)
    mundo = 'float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy);'
    for nome, mapa, escala, topo, cor in (('M_Pedra', 'T_Paredao', 0.16, 1.0, 'ffffff'), ('M_Montanhas', 'T_Paredao', 0.022, 1.0, 'ffffff')):
        m, _ = hlsl(nome, ['pedra'], ['Lugar', 'Face'], relevo, [('tA', mapa), ('tAn', mapa + '_N'), ('tG', 'T_Grama'), R], dict(Escala=escala, Topo=topo), dict(Tinta=tinta(cor)), antes=mundo, liga=COR, **chapado)
        fosco(m)
    m, no = hlsl('M_Lasca', ['pedra'], [], [], [('tA', 'T_Rocha'), ('tAn', 'T_Rocha_N'), ('tG', 'T_Grama'), R], dict(Escala=0.42, Topo=0.0), dict(Tinta=tinta('e8d2bd')), uvs=3,
                 antes='float3 p = float3(U0, U1.x) * Quem.x + Quem.y * 0.37, n = normalize(float3(U1.y, U2)), Normal;', liga=COR, used_with_instanced_static_meshes=True, extra={'Quem': por_peca(2)})
    fosco(m)
    m, _ = hlsl('M_Mar', ['mar'], ['Lugar', 'T', 'Fundo'], relevo + [('Aspereza', 1, PROP.MP_ROUGHNESS)], [R], liga=COR, **chapado)
    m, no = hlsl('M_Capim', [], ['Lugar', 'T'], [('Vento', 3, PROP.MP_WORLD_POSITION_OFFSET)], [], uvs=1, liga=COR, two_sided=True, used_with_instanced_static_meshes=True, extra={'Cor': por_peca(3)}, tangent_space_normal=False,
                 antes='float3 p = WSDemote(Lugar) * 0.01; float v = sin(T * 1.7 + p.x * 0.35 + p.y * 0.22) * 0.5 + sin(T * 3.9 + p.x * 1.3) * 0.2, h = UV.y * 0.42; Vento = float3(v * h * h * 55, v * h * h * 30, 0); return Cor * (0.42 + 0.58 * UV.y);')
    fosco(m)
    cima = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 900)
    cima.set_editor_property('constant', unreal.LinearColor(0, 0, 1, 1))
    MEL.connect_material_property(cima, '', PROP.MP_NORMAL)
    m, _ = hlsl('M_Marca', ['marca'], [], [('Cobre', 1, PROP.MP_OPACITY)], [('tQ', 'T_Queimado'), ('tT', 'T_Terra'), R], dict(Id=0.0), dict(Cor=tinta('6e4a2c')), uvs=1, liga=COR, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
    fosco(m, 0.97, 0.1)
    hlsl('M_Ceu', ['ceu'], ['Lugar', 'Meio', 'T'], [], [('tC', 'T_Ceu')], dict(Tempestade=0.0), shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, is_sky=True)


def materiais_dos_efeitos():
    N = ('tN', 'T_Ruido')
    luz = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False)
    cobre = [('Alfa', 1, PROP.MP_OPACITY)]
    prof = ['Vc', 'Fundo', 'FundoCena']
    hlsl('M_Filme', ['filme'], prof, cobre, [('t0', 'T_Fx_Explosao'), ('t1', 'T_Fx_Estouro'), ('t2', 'T_Fx_Fogo'), ('t3', 'T_Fx_Chama'), ('t4', 'T_Fx_Fumaca'), N], uvs=8, **luz)
    hlsl('M_Luz', ['luz'], prof, cobre, [N], uvs=8, disable_depth_test=True, **luz)
    hlsl('M_Raio', ['feixe', 'raio'], prof, cobre, [N], uvs=8, disable_depth_test=True, **luz)
    hlsl('M_Aura', ['aura'], prof, cobre, [('tF', 'T_Fx_Chama'), N], uvs=8, **luz)
    hlsl('M_Bola', ['bola'], prof, cobre, [('tF', 'T_Fx_Fogo'), N], uvs=8, **luz)
    for nome, arquivos in (('M_Torto_Raio', ['feixe', 'raio_torto']), ('M_Torto_Onda', ['onda_torta'])):  # não aparecem: só entortam a imagem
        m, _ = hlsl(nome, arquivos, prof, [], [N], uvs=8, tipo=unreal.CustomMaterialOutputType.CMOT_FLOAT2, liga=PROP.MP_REFRACTION, refraction_method=unreal.RefractionMode.RM_2D_OFFSET, disable_depth_test=True, **luz)
        MEL.connect_material_property(constante(m, 0.0), '', PROP.MP_OPACITY)
    m, _ = hlsl('M_Imagem', ['imagem'], ['Pixel'], [], [], dict(Forca=1.0), material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_REPLACING_TONEMAPPER,
                 extra={'Cena': cena_pronta(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0), 'Clarao': cena_pronta(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT2)})
    material('M_Gelo', gelo)


def materiais_das_cenas():
    solido = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    recorte = dict(blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, **solido)
    luz = dict(blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True, use_translucency_vertex_fog=False, **solido)
    cobre, mascara, vai = [('Alfa', 1, PROP.MP_OPACITY)], [('Mascara', 1, PROP.MP_OPACITY_MASK)], [('Vai', 3, PROP.MP_WORLD_POSITION_OFFSET)]
    hlsl('M_Fera', ['fera'], ['Face', 'Olhar', 'Pixel'], mascara, [], dict(t=0.0, a=1.0, nasce=1.0), dict(Cor=(1, 1, 1, 1)), uvs=3, has_pixel_animation=True, **recorte)
    hlsl('M_Estrelas', ['espaco', 'estrelas'], ['Lugar', 'Centro'], [], [], dict(t=0.0, brilho=1.0), two_sided=True, **solido)
    hlsl('M_Terra', ['espaco', 'terra'], ['Solto', 'Centro'], vai, [('tF', 'T_Planeta')], dict(t=0.0, racha=0.0, ex=0.0, giro=0.96), uvs=3, two_sided=True, **solido)
    hlsl('M_Cascalho', ['espaco', 'cascalho'], ['Solto', 'Centro'], mascara + vai, [], dict(ex=0.0), uvs=2, **recorte)
    hlsl('M_Halo', ['espaco', 'halo'], [], cobre, [], dict(racha=0.0, ex=0.0), uvs=1, **luz)
    hlsl('M_Fogo_Terra', ['espaco', 'fogo_terra'], [], cobre, [], dict(t=0.0, fogo=0.0, raioF=0.0), uvs=1, disable_depth_test=True, **luz)
    hlsl('M_Anel', ['espaco', 'anel'], [], cobre, [], dict(onda=0.0), uvs=1, **luz)
    hlsl('M_Lua', ['espaco', 'lua'], ['Lugar', 'Centro'], [], [('tF', 'T_Lua')], dict(giro=0.0), **solido)
    hlsl('M_Clarao_Lua', ['espaco', 'clarao_lua'], [], cobre, [], uvs=1, **luz)
    hlsl('M_Sol', ['espaco', 'sol'], ['Lugar', 'Centro'], [], [], dict(t=0.0, furo=0.0, apaga=0.0), dict(alvo=(0, 0, 1, 1)), **solido)
    hlsl('M_Coroa', ['espaco', 'coroa'], [], cobre, [], dict(t=0.0, apaga=0.0), uvs=1, **luz)


def materiais_das_telas():
    tela = dict(material_domain=unreal.MaterialDomain.MD_UI, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    cobre = [('Alfa', 1, PROP.MP_OPACITY)]

    def foto(m):
        x = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -1200, 0)
        x.set_editor_property('parameter_name', 'Foto')
        x.set_editor_property('texture', E.load_asset('/Game/Arena/T_Ruido'))
        x.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        return x
    hlsl('M_Tinta', ['tinta'], [], cobre, uvs=2, **tela)
    hlsl('M_Riscos', ['riscos'], [], cobre, uvs=2, **tela)
    hlsl('M_Noite', ['noite'], [], cobre, [], dict(Tempo=0.0, Asp=1.78, Raio=0.0), dict(Pe=(0.47, 0.13, 1, 1), Cor=(0.1, 0.1, 0.8, 1)), uvs=2, **tela)
    hlsl('M_Palco', ['palco'], [], cobre, [], dict(Cinza=0.0), uvs=2, extra={'Foto': foto}, **tela)
    # o chefão da torre: por cima do corpo de qualquer lutador, e um pano só dele
    fogo = dict(shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    m, _ = hlsl('M_Sombra', ['sombra'], ['Face', 'Olhar'], cobre, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, used_with_skeletal_mesh=True, **fogo)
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


def cor_parametro(m, padrao):
    cor = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 0)
    cor.set_editor_property('parameter_name', 'Cor')
    cor.set_editor_property('default_value', unreal.LinearColor(*padrao))
    return cor


def rastro(m):
    """fita que a lâmina deixa no ar: a cor e o quanto já sumiu vêm de cada vértice"""
    v = vezes(m, MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 0), parametro(m, 'Forca', 7.0, 200), -400, 0)
    MEL.connect_material_property(v, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def aco(m):
    """lâmina do Boris: metal que acende com a cor do ki"""
    for nome, valor, y in ((unreal.MaterialProperty.MP_METALLIC, 0.95, 500), (unreal.MaterialProperty.MP_ROUGHNESS, 0.2, 600)):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, y)
        c.set_editor_property('r', valor)
        MEL.connect_material_property(c, '', nome)
    a = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 700)
    a.set_editor_property('constant', unreal.LinearColor(0.74, 0.79, 0.91, 1))
    MEL.connect_material_property(a, '', unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(vezes(m, cor_parametro(m, (0.2, 0.03, 1, 1)), parametro(m, 'Forca', 0.0, 200), -300, 0), '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)


partes = sys.argv[1:] or ['arena', 'materiais', 'dedos', 'marcao', 'boris', 'sons']
if 'arena' in partes:
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'T_*'))):
        textura(a)
if 'arena' in partes or 'formas' in partes:
    for a in sorted(glob.glob(os.path.join(FONTE, 'Arena', 'SM_*.glb'))):
        forma(a, os.path.basename(a) in ('SM_Terra.glb', 'SM_Cascalho.glb', 'SM_Bola.glb', 'SM_Placa.glb'))
if 'cenas' in partes and 'arena' not in partes:
    for a in ['T_Planeta.png', 'T_Lua.png']:
        textura(os.path.join(FONTE, 'Arena', a))
    for a in ['SM_Terra', 'SM_Cascalho', 'SM_Bola', 'SM_Placa']:
        forma(os.path.join(FONTE, 'Arena', a + '.glb'), True)
if 'materiais' in partes:  # depois da arena: usam as texturas dela
    material('M_Capa', liso((0.024, 0.026, 0.042, 1), 0.82), dois_lados=True)
    material('M_Rastro', rastro, dois_lados=True, energia=True)
    material('M_Aco', aco)
if 'materiais' in partes or 'efeitos' in partes:
    materiais_da_arena()
    materiais_dos_efeitos()
if 'materiais' in partes or 'cenas' in partes:
    materiais_das_cenas()
if 'materiais' in partes or 'telas' in partes:
    materiais_das_telas()
for quem in ('Dedos', 'Marcao', 'Boris'):
    if quem.lower() in partes:
        lutador(quem)
    if quem.lower() in partes or 'relevo' in partes:
        relevo(quem)
if 'sons' in partes:
    # só os que faltam: importar de novo muda o arquivo mesmo com o som igual. Para trocar um som, apague antes o de Content/Sons
    todos = sorted(glob.glob(os.path.join(FONTE, 'Sons', '*.ogg')) + glob.glob(os.path.join(FONTE, 'Vozes', '*.wav')))
    novos = [s for s in todos if not E.does_asset_exist('/Game/Sons/' + os.path.splitext(os.path.basename(s))[0])]
    if novos:
        importar(novos, '/Game/Sons')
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
E.save_directory('/Game', only_if_is_dirty=True, recursive=True)
for e in erros:
    unreal.log_error('IMPORTAR: ' + e)
unreal.log('IMPORTAR: ' + ('com problemas' if erros else 'tudo certo'))

"""Leva os lutadores, os sons e os materiais para dentro do Unreal. Pode rodar de novo: substitui o que já existe.
Uso, com o editor fechado:
  UnrealEditor-Cmd.exe Darkatos.uproject -run=pythonscript -script="<projeto>/Ferramentas/importar.py" -AllowCommandletRendering
Para refazer só uma parte, ponha materiais, dedos, marcao, boris ou sons depois do nome do script, dentro das aspas.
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


def material(nome, montar, dois_lados=False, energia=False, poeira=False):
    c = '/Game/Materiais/' + nome
    if E.does_asset_exist(c):
        E.delete_asset(c)
    m = FERR.create_asset(nome, '/Game/Materiais', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('two_sided', dois_lados)
    if energia:
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
    if poeira:
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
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


def energia(m):
    cor = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -600, 0)
    cor.set_editor_property('parameter_name', 'Cor')
    cor.set_editor_property('default_value', unreal.LinearColor(1, 0.05, 0.02, 1))
    forca = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 200)
    forca.set_editor_property('parameter_name', 'Forca')
    forca.set_editor_property('default_value', 40.0)
    vezes = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 0)
    MEL.connect_material_expressions(cor, '', vezes, 'A')
    MEL.connect_material_expressions(forca, '', vezes, 'B')
    MEL.connect_material_property(vezes, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def parametro(m, nome, padrao, y):
    p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, y)
    p.set_editor_property('parameter_name', nome)
    p.set_editor_property('default_value', padrao)
    return p


def borda(m, expoente, y):
    """0 no meio da esfera, 1 na beirada"""
    f = MEL.create_material_expression(m, unreal.MaterialExpressionFresnel, -700, y)
    f.set_editor_property('exponent', expoente)
    f.set_editor_property('base_reflect_fraction', 0.0)
    return f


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


def casca(m):
    """anel macio: brilha perto da beirada e some antes dela. Serve de onda de choque e de aura"""
    f = borda(m, 1.0, 400)
    um = MEL.create_material_expression(m, unreal.MaterialExpressionOneMinus, -500, 500)
    MEL.connect_material_expressions(f, '', um, '')
    f2 = vezes(m, f, f, -500, 400)
    anel = vezes(m, vezes(m, f2, f2, -400, 400), um, -300, 450)
    v = vezes(m, vezes(m, cor_parametro(m, (1, 1, 1, 1)), parametro(m, 'Forca', 6.0, 200), -400, 0), anel, -150, 0)
    MEL.connect_material_property(v, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def poeira(m):
    """bola macia: cheia no meio, some na beirada"""
    MEL.connect_material_property(cor_parametro(m, (0.35, 0.26, 0.17, 1)), '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    um = MEL.create_material_expression(m, unreal.MaterialExpressionOneMinus, -500, 400)
    MEL.connect_material_expressions(borda(m, 0.8, 400), '', um, '')
    MEL.connect_material_property(vezes(m, um, parametro(m, 'Forca', 0.5, 200), -250, 200), '', unreal.MaterialProperty.MP_OPACITY)


def treva(m):
    """energia preta do Marcão: miolo escuro que tapa o que está atrás, com a beirada acesa"""
    f = borda(m, 2.0, 400)
    v = vezes(m, vezes(m, cor_parametro(m, (0.2, 0.08, 0.62, 1)), parametro(m, 'Forca', 14.0, 200), -400, 0), f, -150, 0)
    MEL.connect_material_property(v, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(parametro(m, 'Tapa', 0.96, 600), '', unreal.MaterialProperty.MP_OPACITY)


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


partes = sys.argv[1:] or ['materiais', 'dedos', 'marcao', 'boris', 'sons']
if 'materiais' in partes:
    material('M_Capa', liso((0.024, 0.026, 0.042, 1), 0.82), dois_lados=True)
    material('M_Chao', liso((0.17, 0.12, 0.07, 1), 0.95))
    material('M_Rocha', liso((0.23, 0.12, 0.06, 1), 0.9))
    material('M_Energia', energia, energia=True)
    material('M_Casca', casca, energia=True)
    material('M_Poeira', poeira, poeira=True)
    material('M_Treva', treva, poeira=True)
    material('M_Rastro', rastro, dois_lados=True, energia=True)
    material('M_Aco', aco)
for quem in ('Dedos', 'Marcao', 'Boris'):
    if quem.lower() in partes:
        lutador(quem)
if 'sons' in partes:
    # só os que faltam: importar de novo muda o arquivo mesmo com o som igual. Para trocar um som, apague antes o de Content/Sons
    todos = sorted(glob.glob(os.path.join(FONTE, 'Sons', '*.ogg')) + glob.glob(os.path.join(FONTE, 'Vozes', '*.wav')))
    novos = [s for s in todos if not E.does_asset_exist('/Game/Sons/' + os.path.splitext(os.path.basename(s))[0])]
    if novos:
        importar(novos, '/Game/Sons')
E.save_directory('/Game', only_if_is_dirty=True, recursive=True)
for e in erros:
    unreal.log_error('IMPORTAR: ' + e)
unreal.log('IMPORTAR: ' + ('com problemas' if erros else 'tudo certo'))

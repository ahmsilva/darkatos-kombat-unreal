"""Leva o Dedos, os sons e os materiais para dentro do Unreal. Pode rodar de novo: substitui o que já existe.
Uso, com o editor fechado:
  UnrealEditor-Cmd.exe Darkatos.uproject -run=pythonscript -script="<projeto>/Ferramentas/importar.py" -AllowCommandletRendering
Para refazer só uma parte, ponha materiais, dedos ou sons depois do nome do script, dentro das aspas.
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


def dedos():
    glb = os.path.join(FONTE, 'Modelos', 'SK_Dedos.glb')
    with open(glb, 'rb') as f:
        n = struct.unpack('<I', f.read(20)[12:16])[0]
        nomes = [a['name'] for a in json.loads(f.read(n))['animations']]
    if E.does_directory_exist('/Game/Dedos'):
        E.delete_directory('/Game/Dedos')
    importar([glb], '/Game/Dedos/Bruto')
    achadas = {}
    for c in E.list_assets('/Game/Dedos/Bruto', recursive=True):
        c = c.split('.')[0]
        o = E.load_asset(c)
        if isinstance(o, unreal.SkeletalMesh):
            mover(c, '/Game/Dedos/SK_Dedos')
        elif isinstance(o, unreal.AnimSequence):
            curto = c.rsplit('/', 1)[1]
            # o importador cola o nome do arquivo na frente: SK_DedosAr_Jab. Tem de bater inteiro, senão Ar_Jab vira Jab
            nome = curto.removeprefix('SK_Dedos').lstrip('_')
            if nome in nomes:
                achadas[nome] = c
    for nome, c in achadas.items():
        mover(c, '/Game/Dedos/Anim/' + nome)
    faltam = sorted(set(nomes) - set(achadas))
    if faltam:
        erros.append('animações que não entraram: ' + ', '.join(faltam))
    if not E.does_asset_exist('/Game/Dedos/SK_Dedos'):
        erros.append('o modelo não entrou')
    unreal.log(f'Dedos: {len(achadas)} de {len(nomes)} animações')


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


partes = sys.argv[1:] or ['materiais', 'dedos', 'sons']
if 'materiais' in partes:
    material('M_Capa', liso((0.024, 0.026, 0.042, 1), 0.82), dois_lados=True)
    material('M_Chao', liso((0.17, 0.12, 0.07, 1), 0.95))
    material('M_Rocha', liso((0.23, 0.12, 0.06, 1), 0.9))
    material('M_Energia', energia, energia=True)
if 'dedos' in partes:
    dedos()
if 'sons' in partes:
    importar(sorted(glob.glob(os.path.join(FONTE, 'Sons', '*.ogg')) + glob.glob(os.path.join(FONTE, 'Vozes', '*.wav'))), '/Game/Sons')
E.save_directory('/Game', only_if_is_dirty=True, recursive=True)
for e in erros:
    unreal.log_error('IMPORTAR: ' + e)
unreal.log('IMPORTAR: ' + ('com problemas' if erros else 'tudo certo'))

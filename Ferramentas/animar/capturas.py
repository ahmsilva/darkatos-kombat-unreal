"""Tira das animações que vêm com o Unreal (o boneco Manny) o lugar de cada junta, quadro a quadro, para capturas.mjs (passadas) e reacoes.mjs (reações a golpe e pouso) virarem poses nossas.
Uso, com um projeto vazio que tenha em Content/Characters/Mannequins as pastas Meshes e Anims de Templates/TemplateResources/High/Characters e o plugin MoverExamples ligado:
  UnrealEditor-Cmd.exe <projeto> -run=pythonscript -script="<este arquivo> <saida.json>" -unattended
Com "gasp" depois da saída, tira só os movimentos do Game Animation Sample (Fab, grátis): copie para o mesmo projeto, nos mesmos caminhos, a pasta Characters/UEFN_Mannequin/Meshes e, de Characters/UEFN_Mannequin/Animations, as pastas Ragdoll e Run.
Com "mortos" depois da saída, tira só os corpos caídos e sentados do pacote Dead Bodies Poses, do nikoff (Fab): roda neste projeto mesmo, com a pasta Content/DeadBodies_Poses_nikoff. O resultado vai para mortos.mjs.
"""
import json
import sys
import unreal

A = '/Game/Characters/Mannequins/Anims/Unarmed/'
M = '/MoverExamples/Characters/Mannequins/Animations/Manny/'
LADOS = ['Fwd', 'Fwd_Right', 'Right', 'Bwd_Right', 'Bwd', 'Bwd_Left', 'Left', 'Fwd_Left']
QUAIS = {f'Trote_{d}': f'{A}Jog/MF_Unarmed_Jog_{d}' for d in LADOS}
QUAIS |= {f'Passo_{d}': f'{A}Walk/MF_Unarmed_Walk_{d}' for d in LADOS}
QUAIS |= {'Corrida': M + 'MM_Run_Fwd', 'Parado': A + 'MM_Idle', 'Voo': M + 'MM_Fly_Loop', 'Queda_Costas': '/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01'}
QUAIS |= {f'Arranca_{d}': f'{M}MM_Dash_{d}' for d in ('Forward', 'Backward', 'Left', 'Right')}
QUAIS |= {f'Soco_{i}': f'{A}Attack/MM_Attack_0{i}' for i in (1, 2, 3)}
QUAIS |= {'Soco_Carregado': A + 'Attack/MM_ChargedAttack', 'Aterrissa': A + 'Jump/MM_Land'}
QUAIS |= {f'Dor_{d}': f'/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_{d}' for d in ('Back_Med_01', 'Front_Hvy_01', 'Front_Lgt_01', 'Front_Lgt_02', 'Front_Lgt_03', 'Front_Lgt_04', 'Front_Med_01', 'Front_Med_02')}
GASP = '/Game/Characters/UEFN_Mannequin/Animations/'
if 'gasp' in sys.argv[2:]:
    QUAIS = {'Levanta': GASP + 'Ragdoll/M_ragdoll_getup_stand_B', 'Voa_Mole': GASP + 'Ragdoll/M_ragdoll_flail_legsFirst'}
    QUAIS |= {f'Freia_{d}_{p}': f'{GASP}Run/M_Neutral_Run_Stop_{d}_{p}foot' for d in ('F', 'B', 'LL', 'RR') for p in 'LR'}
if 'mortos' in sys.argv[2:]:
    QUAIS = {f'{j}_{i:02d}': f'/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_{j}_{i:02d}' for j, n in (('Lie', 21), ('Sit', 9)) for i in range(1, n + 1)}
OSSOS = ['root', 'pelvis', 'spine_01', 'spine_03', 'spine_05', 'neck_01', 'head'] + [f'{o}_{l}' for l in 'rl' for o in ('clavicle', 'upperarm', 'lowerarm', 'hand', 'thigh', 'calf', 'foot', 'ball')]
X = unreal.AnimPoseExtensions
MUNDO = unreal.AnimPoseSpaces.WORLD
sai = {'ossos': OSSOS, 'clipes': {}}


def pose(p):
    r = []
    for o in OSSOS:
        t = X.get_bone_pose(p, o, MUNDO)
        r.append([round(v, 4) for v in (t.translation.x, t.translation.y, t.translation.z, t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w)])
    return r


for nome, caminho in QUAIS.items():
    a = unreal.load_asset(caminho)
    if not a:
        unreal.log_error('CAPTURAS: falta ' + caminho)
        continue
    dur = a.get_play_length()
    n = max(2, round(dur * 30))
    op = unreal.AnimPoseEvaluationOptions()
    if 'repouso' not in sai:
        sai['repouso'] = pose(X.get_reference_pose(a.get_editor_property('skeleton')))
    sai['clipes'][nome] = {'dur': dur, 'quadros': [pose(X.get_anim_pose_at_time(a, dur * i / n, op)) for i in range(n + 1)]}
    unreal.log(f'CAPTURAS: {nome} {dur:.2f} s')
json.dump(sai, open(sys.argv[1], 'w'), separators=(',', ':'))

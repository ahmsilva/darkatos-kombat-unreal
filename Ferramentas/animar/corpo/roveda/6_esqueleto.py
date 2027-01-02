# põe os ossos (os de sempre e três por dedo) e calcula os pesos de pele
import bpy,sys,numpy as np,time
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo; a frente é -y
J=[('Hips',None,(0,-.075,.95)),('Spine','Hips',(0,-.085,1.05)),('Spine1','Spine',(0,-.085,1.17)),('Spine2','Spine1',(0,-.068,1.29)),('Neck','Spine2',(0,-.036,1.475)),('Head','Neck',(-.003,-.058,1.567)),('HeadTop_End','Head',(-.003,-.085,1.8))]
# dedos: medidos nas fatias da mão e nas costuras da luva, que marcam cada junta
BR=[('Shoulder','Spine2',(.040,-.030,1.450)),('Arm','Shoulder',(.182,-.018,1.412)),('ForeArm','Arm',(.314,-.040,1.163)),('Hand','ForeArm',(.407,-.130,.975)),
 ('HandThumb1','Hand',(.402,-.160,.962)),('HandThumb2','HandThumb1',(.392,-.184,.930)),('HandThumb3','HandThumb2',(.389,-.197,.903)),
 ('HandIndex1','Hand',(.437,-.197,.908)),('HandIndex2','HandIndex1',(.446,-.210,.875)),('HandIndex3','HandIndex2',(.4415,-.217,.850)),
 ('HandMiddle1','Hand',(.441,-.178,.910)),('HandMiddle2','HandMiddle1',(.456,-.1915,.868)),('HandMiddle3','HandMiddle2',(.4495,-.197,.834)),
 ('HandRing1','Hand',(.441,-.153,.908)),('HandRing2','HandRing1',(.462,-.162,.867)),('HandRing3','HandRing2',(.456,-.168,.835)),
 ('HandPinky1','Hand',(.437,-.133,.900)),('HandPinky2','HandPinky1',(.455,-.139,.863)),('HandPinky3','HandPinky2',(.451,-.1417,.845))]
PONTA={'HandThumb3':(.384,-.210,.873),'HandIndex3':(.436,-.219,.822),'HandMiddle3':(.443,-.199,.811),'HandRing3':(.4515,-.169,.811),'HandPinky3':(.446,-.143,.826)}
PE=[('UpLeg','Hips',(.096,-.070,.925)),('Leg','UpLeg',(.150,-.036,.495)),('Foot','Leg',(.204,-.002,.105)),('ToeBase','Foot',(.230,-.125,.030)),('Toe_End','ToeBase',(.242,-.195,.030))]
for L,s in(('Left',1),('Right',-1)):
    for n,p,c in BR+PE: J.append((L+n,(p if p in('Spine2','Hips') else L+p),(c[0]*s,c[1],c[2])))
SOLTOS=('HeadTop_End','LeftToe_End','RightToe_End')
pos={n:np.array(c) for n,p,c in J}; filho={'Hips':'Spine','Spine':'Spine1','Spine1':'Spine2','Spine2':'Neck','Neck':'Head','Head':'HeadTop_End'}
def cauda(n):
    if n in filho: return pos[filho[n]]
    L='Left' if n.startswith('Left') else 'Right'; b=n[len(L):]; s=1 if L=='Left' else -1
    if b in PONTA: c=PONTA[b]; return np.array((c[0]*s,c[1],c[2]))
    k={'Shoulder':'Arm','Arm':'ForeArm','ForeArm':'Hand','UpLeg':'Leg','Leg':'Foot','Foot':'ToeBase','ToeBase':'Toe_End','Hand':'HandMiddle1'}.get(b)
    if k: return pos[L+k]
    if b[:4]=='Hand' and b[-1] in '12': return pos[L+b[:-1]+str(int(b[-1])+1)]
    return pos[n]+np.array((0,-.04,0))
nv=len(m.vertices); co=np.empty(nv*3); m.vertices.foreach_get('co',co); co=co.reshape(-1,3)
ad=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',ad); bpy.context.collection.objects.link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
for n,p,_ in J:
    b=ad.edit_bones.new(n); b.head=pos[n]; b.tail=cauda(n); b.parent=ad.edit_bones[p] if p else None
    if n in SOLTOS: b.use_deform=False
bpy.ops.object.mode_set(mode='OBJECT'); o.vertex_groups.clear()
# o cálculo do Blender precisa de escala maior para não errar em dedos finos
for x in(o,arm): x.scale=(10,10,10)
bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active=arm; bpy.ops.object.parent_set(type='ARMATURE_AUTO')
o.scale=(1,1,1); arm.scale=(1,1,1); o.matrix_parent_inverse.identity()
N=[n for n,_,_ in J if ad.bones[n].use_deform]; I={n:i for i,n in enumerate(N)}; W=np.zeros((nv,len(N))); nomes=[x.name for x in o.vertex_groups]
for v in m.vertices:
    for x in v.groups: W[v.index,I[nomes[x.group]]]=x.weight
print('LOG sem peso',(W.sum(1)<.01).sum(),'ossos',len(N),round(time.time()-t0,1)); u_=np.empty(len(m.loops)*2,np.float32); m.uv_layers[0].data.foreach_get('uv',u_); np.save(S+'/uv.npy',u_); np.savez(S+'/pesos0.npz',W=W,N=np.array(N),co=co); bpy.ops.wm.save_as_mainfile(filepath=S+'/rig0.blend')

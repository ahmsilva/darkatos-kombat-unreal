# põe os ossos (os de sempre, três por dedo e um em cada olho) e calcula os pesos de pele
import bpy,sys,numpy as np,time
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo; a frente é -y
Y=.004
J=[('Hips',None,(0,Y,.95)),('Spine','Hips',(0,Y,1.05)),('Spine1','Spine',(0,Y,1.17)),('Spine2','Spine1',(0,Y,1.29)),('Neck','Spine2',(0,.010,1.472)),('Head','Neck',(0,.004,1.562)),('HeadTop_End','Head',(0,.004,1.8))]
BR=[('Shoulder','Spine2',(.04,.008,1.445)),('Arm','Shoulder',(.205,.026,1.420)),('ForeArm','Arm',(.328,.031,1.163)),('Hand','ForeArm',(.4405,-.052,.962)),
 ('HandThumb1','Hand',(.433,-.080,.930)),('HandThumb2','HandThumb1',(.424,-.108,.898)),('HandThumb3','HandThumb2',(.417,-.1315,.870)),
 ('HandIndex1','Hand',(.468,-.126,.889)),('HandIndex2','HandIndex1',(.4788,-.1432,.845)),('HandIndex3','HandIndex2',(.479,-.1475,.8165)),
 ('HandMiddle1','Hand',(.4838,-.1035,.887)),('HandMiddle2','HandMiddle1',(.496,-.1212,.839)),('HandMiddle3','HandMiddle2',(.498,-.1262,.807)),
 ('HandRing1','Hand',(.493,-.0815,.884)),('HandRing2','HandRing1',(.505,-.0945,.841)),('HandRing3','HandRing2',(.5085,-.0983,.8105)),
 ('HandPinky1','Hand',(.4965,-.060,.882)),('HandPinky2','HandPinky1',(.511,-.0696,.840)),('HandPinky3','HandPinky2',(.5128,-.072,.818))]
PONTA={'HandThumb3':(.409,-.157,.838),'HandIndex3':(.479,-.149,.787),'HandMiddle3':(.497,-.129,.772),'HandRing3':(.508,-.101,.778),'HandPinky3':(.512,-.073,.795)}
PE=[('UpLeg','Hips',(.092,.004,.92)),('Leg','UpLeg',(.126,.018,.510)),('Foot','Leg',(.164,.066,.10)),('ToeBase','Foot',(.189,-.055,.03)),('Toe_End','ToeBase',(.201,-.125,.03))]
for L,s in(('Left',1),('Right',-1)):
    for n,p,c in BR+PE: J.append((L+n,(p if p in('Spine2','Hips') else L+p),(c[0]*s,c[1],c[2])))
OLHO=(.0362,-.0875,1.6355)
for L,s in(('Left',1),('Right',-1)): J.append((L+'Eye','Head',(OLHO[0]*s,*OLHO[1:])))
SOLTOS=('HeadTop_End','LeftToe_End','RightToe_End','LeftEye','RightEye')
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
print('LOG sem peso',(W.sum(1)<.01).sum(),'ossos',len(N),round(time.time()-t0,1)); np.savez(S+'/pesos0.npz',W=W,N=np.array(N),co=co); bpy.ops.wm.save_as_mainfile(filepath=S+'/rig0.blend')

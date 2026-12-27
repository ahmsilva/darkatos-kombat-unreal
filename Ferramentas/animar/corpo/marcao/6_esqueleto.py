# põe os ossos (os de sempre, três por dedo e um em cada peça solta da armadura) e calcula os pesos de pele
import bpy,sys,numpy as np,time
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo; a frente é -y
Y=-.008; Yc=.018
J=[('Hips',None,(0,Y,.95)),('Spine','Hips',(0,Y,1.05)),('Spine1','Spine',(0,Y,1.17)),('Spine2','Spine1',(0,.004,1.29)),('Neck','Spine2',(0,Yc,1.465)),('Head','Neck',(0,.004,1.555)),('HeadTop_End','Head',(0,.004,1.8))]
# dedos: medidos nos eixos da mão (ver 2_maos), em milímetros: t para a ponta, la para o mínimo, pa para fora da palma
d=np.array([.28,-.25,-.92]); d/=np.linalg.norm(d); C=np.array([.466,-.076,.905]); la=np.array([0,1,0.]); la-=d*(la@d); la/=np.linalg.norm(la); pa=np.cross(d,la); pa*=-np.sign(pa[0])
mm=lambda t,u,v:tuple(C+(d*t+la*u+pa*v)/1000)
BR=[('Shoulder','Spine2',(.04,.016,1.435)),('Arm','Shoulder',(.170,.028,1.405)),('ForeArm','Arm',(.300,.026,1.187)),('Hand','ForeArm',(.421,-.050,.980)),
 ('HandThumb1','Hand',(.420,-.083,.966)),('HandThumb2','HandThumb1',(.413,-.104,.941)),('HandThumb3','HandThumb2',(.412,-.122,.916)),
 ('HandIndex1','Hand',mm(-23,-36,2)),('HandIndex2','HandIndex1',mm(17,-38,0)),('HandIndex3','HandIndex2',mm(44,-38,-1)),
 ('HandMiddle1','Hand',mm(-27,-12,-6)),('HandMiddle2','HandMiddle1',mm(18,-13,-7)),('HandMiddle3','HandMiddle2',mm(45,-13,-8)),
 ('HandRing1','Hand',mm(-27,11,-10)),('HandRing2','HandRing1',mm(13,11,-12)),('HandRing3','HandRing2',mm(42,11,-13)),
 ('HandPinky1','Hand',mm(-25,31,-12)),('HandPinky2','HandPinky1',mm(2,33,-13)),('HandPinky3','HandPinky2',mm(23,35,-14))]
PONTA={'HandThumb3':(.404,-.150,.887),'HandIndex3':mm(68,-38,-2),'HandMiddle3':mm(73,-13,-8),'HandRing3':mm(64,11,-14),'HandPinky3':mm(43,36,-15)}
PE=[('UpLeg','Hips',(.098,-.005,.935)),('Leg','UpLeg',(.152,.008,.575)),('Foot','Leg',(.236,.068,.10)),('ToeBase','Foot',(.255,-.045,.03)),('Toe_End','ToeBase',(.268,-.125,.03))]
for L,s in(('Left',1),('Right',-1)):
    for n,p,c in BR+PE: J.append((L+n,(p if p in('Spine2','Hips') else L+p),(c[0]*s,c[1],c[2])))
# peças soltas da armadura: a dobradiça de cada uma. Quem gira é a conta de armadura.py e DKArmadura.cpp
for L,s in(('Left',1),('Right',-1)): J+=[(L+'Ombreira',L+'Shoulder',(.130*s,.018,1.440)),(L+'Aba','Hips',(.150*s,-.012,1.055))]
J+=[('AbaFrente','Hips',(0,-.140,1.075)),('AbaTras','Hips',(0,.100,1.080))]
SOLTOS=('HeadTop_End','LeftToe_End','RightToe_End','LeftOmbreira','RightOmbreira','LeftAba','RightAba','AbaFrente','AbaTras')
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

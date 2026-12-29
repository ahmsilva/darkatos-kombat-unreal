# põe os ossos (os de sempre, três por dedo e os da saia) e calcula os pesos de pele
import bpy,sys,numpy as np,time
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo; a frente é -y
J=[('Hips',None,(0,-.005,.95)),('Spine','Hips',(0,.0,1.05)),('Spine1','Spine',(0,.018,1.16)),('Spine2','Spine1',(0,.045,1.28)),('Neck','Spine2',(0,.055,1.450)),('Head','Neck',(0,.032,1.535)),('HeadTop_End','Head',(0,.030,1.71))]
# dedos: cada junta foi medida no modelo, em metros
BR=[('Shoulder','Spine2',(.055,.050,1.430)),('Arm','Shoulder',(.235,.058,1.395)),('ForeArm','Arm',(.365,.045,1.178)),('Hand','ForeArm',(.466,-.052,1.008)),
 ('HandThumb1','Hand',(.462,-.086,.998)),('HandThumb2','HandThumb1',(.452,-.124,.974)),('HandThumb3','HandThumb2',(.449,-.152,.947)),
 ('HandIndex1','Hand',(.5030,-.1190,.9370)),('HandIndex2','HandIndex1',(.5265,-.1420,.9065)),('HandIndex3','HandIndex2',(.5384,-.1550,.8840)),
 ('HandMiddle1','Hand',(.5085,-.1000,.9280)),('HandMiddle2','HandMiddle1',(.5347,-.1110,.8987)),('HandMiddle3','HandMiddle2',(.5472,-.1175,.8730)),
 ('HandRing1','Hand',(.5095,-.0685,.9280)),('HandRing2','HandRing1',(.5334,-.0710,.8987)),('HandRing3','HandRing2',(.5456,-.0754,.8750)),
 ('HandPinky1','Hand',(.5110,-.0380,.9240)),('HandPinky2','HandPinky1',(.5296,-.0390,.9010)),('HandPinky3','HandPinky2',(.5408,-.0390,.8810))]
PONTA={'HandThumb3':(.444,-.174,.914),'HandIndex3':(.5470,-.1630,.8640),'HandMiddle3':(.5600,-.1210,.8480),'HandRing3':(.5585,-.0785,.8500),'HandPinky3':(.5490,-.0390,.8630)}
PE=[('UpLeg','Hips',(.118,.0,.915)),('Leg','UpLeg',(.212,.035,.490)),('Foot','Leg',(.285,.045,.105)),('ToeBase','Foot',(.315,-.080,.03)),('Toe_End','ToeBase',(.338,-.168,.03))]
for L,s in(('Left',1),('Right',-1)):
    for n,p,c in BR+PE: J.append((L+n,(p if p in('Spine2','Hips') else L+p),(c[0]*s,c[1],c[2])))
# a saia usa a dobradiça das abas do Marcão (armadura.py e DKArmadura.cpp). As duas ombreiras só existem porque essa conta pede: nada pende delas
for L,s in(('Left',1),('Right',-1)): J+=[(L+'Ombreira',L+'Shoulder',(.235*s,.058,1.395)),(L+'Aba','Hips',(.175*s,.0,1.030))]
J+=[('AbaFrente','Hips',(0,-.165,1.040)),('AbaTras','Hips',(0,.112,1.040))]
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

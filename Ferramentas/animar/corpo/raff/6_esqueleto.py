# põe os ossos (os de sempre, três por dedo e os da saia) e calcula os pesos de pele
import bpy,sys,numpy as np,time
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo; a frente é -y
Y=.0
J=[('Hips',None,(0,Y,.95)),('Spine','Hips',(0,Y,1.05)),('Spine1','Spine',(0,Y,1.17)),('Spine2','Spine1',(0,.010,1.29)),('Neck','Spine2',(0,.030,1.470)),('Head','Neck',(0,.008,1.560)),('HeadTop_End','Head',(0,.004,1.8))]
# dedos: medidos nos eixos da mão, em milímetros: t para a ponta, la para o mínimo, pa para fora da palma
d=np.array([.4845,-.4251,-.7645]); d/=np.linalg.norm(d); C=np.array([.4628,-.0672,.9357]); la=np.array([.5974,.7992,-.0658]); la-=d*(la@d); la/=np.linalg.norm(la); pa=np.cross(d,la); pa*=-np.sign(pa[0])
mm=lambda t,u,v:tuple(C+(d*t+la*u+pa*v)/1000)
BR=[('Shoulder','Spine2',(.045,.020,1.440)),('Arm','Shoulder',(.200,.028,1.395)),('ForeArm','Arm',(.316,.036,1.182)),('Hand','ForeArm',(.434,-.040,.994)),
 ('HandThumb1','Hand',mm(-46,-34,5)),('HandThumb2','HandThumb1',mm(-20,-55,11)),('HandThumb3','HandThumb2',mm(3,-69,18)),
 ('HandIndex1','Hand',mm(11,-23,-18)),('HandIndex2','HandIndex1',mm(54,-21,-13)),('HandIndex3','HandIndex2',mm(80,-20,-8)),
 ('HandMiddle1','Hand',mm(11,2,-12)),('HandMiddle2','HandMiddle1',mm(55,6,-5)),('HandMiddle3','HandMiddle2',mm(81,8,1)),
 ('HandRing1','Hand',mm(7,24,-4)),('HandRing2','HandRing1',mm(47,29.5,4)),('HandRing3','HandRing2',mm(70,32,9)),
 ('HandPinky1','Hand',mm(0,42,3)),('HandPinky2','HandPinky1',mm(30,48,10)),('HandPinky3','HandPinky2',mm(46,51.5,13))]
PONTA={'HandThumb3':mm(27,-79,25),'HandIndex3':mm(103,-18,-5),'HandMiddle3':mm(104,10,4),'HandRing3':mm(88,33,12),'HandPinky3':mm(61,53.5,16)}
PE=[('UpLeg','Hips',(.105,.0,.925)),('Leg','UpLeg',(.183,.028,.500)),('Foot','Leg',(.243,.058,.10)),('ToeBase','Foot',(.262,-.050,.03)),('Toe_End','ToeBase',(.285,-.135,.03))]
for L,s in(('Left',1),('Right',-1)):
    for n,p,c in BR+PE: J.append((L+n,(p if p in('Spine2','Hips') else L+p),(c[0]*s,c[1],c[2])))
# a saia usa a dobradiça das abas do Marcão (armadura.py e DKArmadura.cpp). As duas ombreiras só existem porque essa conta pede: nada pende delas
for L,s in(('Left',1),('Right',-1)): J+=[(L+'Ombreira',L+'Shoulder',(.200*s,.028,1.395)),(L+'Aba','Hips',(.165*s,.010,1.020))]
J+=[('AbaFrente','Hips',(0,-.130,1.030)),('AbaTras','Hips',(0,.110,1.030))]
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

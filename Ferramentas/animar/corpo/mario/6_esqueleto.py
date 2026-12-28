# põe os ossos (os de sempre e três por dedo) e calcula os pesos de pele
import bpy,sys,numpy as np,time
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo; a frente é -y
J=[('Hips',None,(0,-.060,.95)),('Spine','Hips',(0,-.078,1.05)),('Spine1','Spine',(0,-.075,1.17)),('Spine2','Spine1',(0,-.055,1.29)),('Neck','Spine2',(0,-.030,1.475)),('Head','Neck',(0,-.060,1.567)),('HeadTop_End','Head',(0,-.085,1.8))]
# dedos: medidos nos eixos da mão, em milímetros: t para a ponta, la para o mínimo, pa para fora da palma
C=np.array([.4860,-.2012,.8945]); d=np.array([.8484,.2577,-.4624]); la=np.array([-.1212,.9449,.3041]); pa=np.array([-.5153,.2020,-.8329])
mm=lambda t,u,v:tuple(C+(d*t+la*u+pa*v)/1000)
BR=[('Shoulder','Spine2',(.040,-.020,1.450)),('Arm','Shoulder',(.185,.0,1.420)),('ForeArm','Arm',(.309,-.031,1.172)),('Hand','ForeArm',(.424,-.136,.979)),
 ('HandThumb1','Hand',mm(-86,30,-14)),('HandThumb2','HandThumb1',mm(-78,8,3)),('HandThumb3','HandThumb2',mm(-70,-20,15)),
 ('HandIndex1','Hand',mm(-33,-9,-22)),('HandIndex2','HandIndex1',mm(0,-34,-13)),('HandIndex3','HandIndex2',mm(20,-48,-6)),
 ('HandMiddle1','Hand',mm(-17,14,-21)),('HandMiddle2','HandMiddle1',mm(17,-14,-8)),('HandMiddle3','HandMiddle2',mm(38,-30,3)),
 ('HandRing1','Hand',mm(-11,41,-17)),('HandRing2','HandRing1',mm(23,17,-2)),('HandRing3','HandRing2',mm(44,2,12)),
 ('HandPinky1','Hand',mm(-2,65,-11)),('HandPinky2','HandPinky1',mm(26,47.5,4)),('HandPinky3','HandPinky2',mm(42,37,15))]
PONTA={'HandThumb3':mm(-68,-43,26),'HandIndex3':mm(38,-62,1),'HandMiddle3':mm(58,-46,11),'HandRing3':mm(64,-12,22),'HandPinky3':mm(58,27,22)}
PE=[('UpLeg','Hips',(.100,-.055,.920)),('Leg','UpLeg',(.180,-.045,.500)),('Foot','Leg',(.236,-.010,.100)),('ToeBase','Foot',(.285,-.130,.030)),('Toe_End','ToeBase',(.310,-.200,.030))]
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

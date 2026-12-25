# põe os ossos (os antigos e três por dedo) e calcula os pesos de pele
# esqueleto com dedos e pesos de pele
import os,bpy,sys,numpy as np,heapq,time
from mathutils import Vector
S=sys.argv[-1]; t0=time.time(); bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); o=bpy.data.objects['b']; m=o.data; o.name='Body'
def log(*a): print('LOG',round(time.time()-t0,1),*a,flush=True)
# ---- ossos: (nome, pai, lugar). Lado esquerdo = x positivo
J=[('Hips',None,(0,-.0034,.95)),('Spine','Hips',(0,-.0034,1.05)),('Spine1','Spine',(0,-.0034,1.17)),('Spine2','Spine1',(0,-.0034,1.29)),('Neck','Spine2',(0,.012,1.475)),('Head','Neck',(0,.008,1.56)),('HeadTop_End','Head',(0,.008,1.8))]
BR=[('Shoulder','Spine2',(.04,-.0034,1.475)),('Arm','Shoulder',(.172,.012,1.428)),('ForeArm','Arm',(.285,.029,1.170)),('Hand','ForeArm',(.407,-.006,.952)),
 ('HandThumb1','Hand',(.405,-.034,.921)),('HandThumb2','HandThumb1',(.391,-.049,.895)),('HandThumb3','HandThumb2',(.379,-.061,.875)),
 ('HandIndex1','Hand',(.441,-.031,.873)),('HandIndex2','HandIndex1',(.445,-.043,.844)),('HandIndex3','HandIndex2',(.446,-.049,.821)),
 ('HandMiddle1','Hand',(.461,-.012,.874)),('HandMiddle2','HandMiddle1',(.479,-.013,.840)),('HandMiddle3','HandMiddle2',(.491,-.011,.820)),
 ('HandRing1','Hand',(.461,.0155,.888)),('HandRing2','HandRing1',(.476,.025,.857)),('HandRing3','HandRing2',(.485,.030,.835)),
 ('HandPinky1','Hand',(.446,.032,.893)),('HandPinky2','HandPinky1',(.452,.048,.871)),('HandPinky3','HandPinky2',(.4565,.057,.856))]
PONTA={'HandThumb3':(.3685,-.074,.861),'HandIndex3':(.452,-.052,.804),'HandMiddle3':(.500,-.008,.804),'HandRing3':(.492,.033,.818),'HandPinky3':(.463,.063,.843)}
PE=[('UpLeg','Hips',(.092,-.003,.92)),('Leg','UpLeg',(.121,.012,.5)),('Foot','Leg',(.152,.034,.10)),('ToeBase','Foot',(.170,-.062,.03)),('Toe_End','ToeBase',(.182,-.130,.03))]
for L,s in (('Left',1),('Right',-1)):
    for n,p,c in BR+PE: J.append((L+n,(p if p in('Spine2','Hips') else L+p),(c[0]*s,c[1],c[2])))
pos={n:np.array(c) for n,p,c in J}; filho={'Hips':'Spine','Spine':'Spine1','Spine1':'Spine2','Spine2':'Neck','Neck':'Head','Head':'HeadTop_End'}
def cauda(n):
    if n in filho: return pos[filho[n]]
    L='Left' if n.startswith('Left') else 'Right'; b=n[len(L):]; s=1 if L=='Left' else -1
    if b in PONTA: c=PONTA[b]; return np.array((c[0]*s,c[1],c[2]))
    k={'Shoulder':'Arm','Arm':'ForeArm','ForeArm':'Hand','UpLeg':'Leg','Leg':'Foot','Foot':'ToeBase','ToeBase':'Toe_End','Hand':'HandMiddle1'}.get(b)
    if k: return pos[L+k]
    if b[:4]=='Hand' and b[-1] in '12': return pos[L+b[:-1]+str(int(b[-1])+1)]
    return pos[n]+np.array((0,-.04,0))
# ---- os pés do modelo abrem mais que os do antigo: gira 8 graus para dentro no tornozelo
nv=len(m.vertices); co=np.empty(nv*3); m.vertices.foreach_get('co',co); co=co.reshape(-1,3)
for L,s in (('Left',1),('Right',-1)):
    q=(co[:,0]*s>0)&(co[:,2]<.3); c=pos[L+'Foot']; k=np.clip((.3-co[q,2])/.18,0,1); a=np.radians(-8)*s*k; x,y=co[q,0]-c[0],co[q,1]-c[1]; co[q,0],co[q,1]=c[0]+x*np.cos(a)-y*np.sin(a),c[1]+x*np.sin(a)+y*np.cos(a)
    for n in ('ToeBase','Toe_End'): p=pos[L+n]; a=np.radians(-8)*s; x,y=p[0]-c[0],p[1]-c[1]; p[0],p[1]=c[0]+x*np.cos(a)-y*np.sin(a),c[1]+x*np.sin(a)+y*np.cos(a)
m.vertices.foreach_set('co',co.ravel()); m.update()
ad=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',ad); bpy.context.collection.objects.link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
for n,p,_ in J:
    b=ad.edit_bones.new(n); b.head=pos[n]; b.tail=cauda(n); b.parent=ad.edit_bones[p] if p else None
    if n in('HeadTop_End','LeftToe_End','RightToe_End'): b.use_deform=False
bpy.ops.object.mode_set(mode='OBJECT')
rem=np.zeros(nv); g=o.vertex_groups['remendo'].index
for v in m.vertices:
    for x in v.groups:
        if x.group==g: rem[v.index]=x.weight
o.vertex_groups.clear()
# o calor precisa de escala maior para não errar em dedos finos
for x in (o,arm): x.scale=(10,10,10)
bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active=arm; bpy.ops.object.parent_set(type='ARMATURE_AUTO'); log('calor')
o.scale=(1,1,1); arm.scale=(1,1,1); o.matrix_parent_inverse.identity()
N=[n for n,_,_ in J if ad.bones[n].use_deform]; I={n:i for i,n in enumerate(N)}; W=np.zeros((nv,len(N))); nomes=[x.name for x in o.vertex_groups]
for v in m.vertices:
    for x in v.groups: W[v.index,I[nomes[x.group]]]=x.weight
print('LOG sem peso',(W.sum(1)<.01).sum()); np.savez(S+'/pesos0.npz',W=W,N=np.array(N),co=co,rem=rem); bpy.ops.wm.save_as_mainfile(filepath=S+'/rig0.blend')

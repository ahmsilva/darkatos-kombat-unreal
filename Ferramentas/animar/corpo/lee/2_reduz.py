# Blender: reduz o cabelo e a pele de trás da cabeça; o rosto de frente fica como está, que é onde as expressões mexem
#   blender -b -P 2_reduz.py -- pasta
import bpy,sys,numpy as np
T=sys.argv[-1]; Z=np.load(T+'/cabeca.npz'); P,I,U,pele,W=Z['P'],Z['I'],Z['U'],Z['pele'],Z['W']
m=bpy.data.meshes.new('c'); m.from_pydata(P.tolist(),[],I.tolist()); u=m.uv_layers.new(name='u'); u.data.foreach_set('uv',U.astype(np.float32).ravel())
m.materials.append(bpy.data.materials.new('cabelo')); m.materials.append(bpy.data.materials.new('pele')); m.polygons.foreach_set('material_index',pele.astype(np.int32)); m.update()
o=bpy.data.objects.new('c',m); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True)
for k in range(W.shape[1]):
    if W[:,k].max()>0:
        g=o.vertex_groups.new(name=f'w{k}')
        for i in np.where(W[:,k]>0)[0]: g.add([int(i)],float(W[i,k]),'REPLACE')
def solto(livre,alvo): # livre: triângulos que podem ser reduzidos; alvo: quantos devem sobrar deles
    me=o.data; n=len(me.polygons); vi=np.empty(n*3,int); me.polygons.foreach_get('vertices',vi); vi=vi.reshape(-1,3); l=livre(me,vi); preso=np.zeros(len(me.vertices),bool); preso[np.unique(vi[~l])]=True; g=o.vertex_groups.get('solto') or o.vertex_groups.new(name='solto'); g.add(np.where(~preso)[0].tolist(),1.,'REPLACE'); g.add(np.where(preso)[0].tolist(),0.,'REPLACE')
    d=o.modifiers.new('d','DECIMATE'); d.ratio=(n-l.sum()+alvo)/n; d.vertex_group='solto'; d.vertex_group_factor=1000.; d.use_collapse_triangulate=True; bpy.ops.object.modifier_apply(modifier='d'); print('LOG',n,'->',len(o.data.polygons),'livres',int(l.sum()),'alvo',alvo)
def mats(me): x=np.empty(len(me.polygons),np.int32); me.polygons.foreach_get('material_index',x); return x
def centros(me): x=np.empty(len(me.polygons)*3); me.polygons.foreach_get('center',x); return x.reshape(-1,3)
solto(lambda me,vi:mats(me)==0,118000)
solto(lambda me,vi:(mats(me)==1)&(centros(me)[:,1]>-.005),22000)
me=o.data; me.calc_loop_triangles(); L=np.array([x.loops[:] for x in me.loop_triangles]); lv=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',lv); uv=np.empty(len(me.loops)*2,np.float32); me.uv_layers[0].data.foreach_get('uv',uv); X=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',X); X=X.reshape(-1,3)
w=np.zeros((len(X),W.shape[1])); nm=[g.name for g in o.vertex_groups]
for v in me.vertices:
    for g in v.groups:
        if nm[g.group]!='solto': w[v.index,int(nm[g.group][1:])]=g.weight
w/=np.maximum(w.sum(1),1e-9)[:,None]; mt=mats(me)[[x.polygon_index for x in me.loop_triangles]]
np.savez(T+'/reduzida.npz',P=X,I=lv[L],U=uv.reshape(-1,2)[L].reshape(-1,2),W=w,pele=mt); print('LOG fica pele',int(mt.sum()),'cabelo',int((mt==0).sum()),'soma ruim',int((w.sum(1)<.5).sum()))
# quanto a luz atravessa (orelha e asa do nariz são finas) e o quanto cada ponto da pele fica no escuro: raios lançados na própria cabeça
from mathutils.bvhtree import BVHTree; from mathutils import Vector
X_=X; TI=lv[L]; bvh=BVHTree.FromPolygons(X_.tolist(),TI.tolist()); f=np.cross(X_[TI[:,1]]-X_[TI[:,0]],X_[TI[:,2]]-X_[TI[:,0]]); no=np.zeros_like(X_); [np.add.at(no,TI[:,k],f) for k in range(3)]; no/=np.maximum(np.linalg.norm(no,axis=1),1e-12)[:,None]
r=np.random.default_rng(3).normal(size=(14,3)); r/=np.linalg.norm(r,axis=1)[:,None]; fino=np.zeros(len(X_)); luz=np.ones(len(X_))
for i in np.unique(TI[mt==1]):
    n=no[i]; p=X_[i]; d=[]; s=0
    for q in r[:6]:
        v=-n*1.5+q*.5; h=bvh.ray_cast(Vector(p-n*.0008),Vector(v/np.linalg.norm(v)),.06); d.append(h[3] if h[0] is not None else .06)
    for q in r:
        v=n*1.05+q; h=bvh.ray_cast(Vector(p+n*.0012),Vector(v/np.linalg.norm(v)),.04); s+=1 if h[0] is None else h[3]/.04
    fino[i]=np.exp(-max(np.median(d)-.002,0)/.0075); luz[i]=s/len(r)
np.savez(T+'/reduzida.npz',P=X,I=TI,U=uv.reshape(-1,2)[L].reshape(-1,2),W=w,pele=mt,fino=fino,luz=luz); print('LOG pontos finos',int((fino>.5).sum()),'no escuro',int((luz<.5).sum()))

# lê o .glb original, solda os pontos repetidos, reduz para 450 mil triângulos e tira as texturas dele
import os,bpy,sys,json,struct,numpy as np,time
S=sys.argv[-1]; glb=os.environ['DK_GLB']; t0=time.time()
def log(*a): print('LOG',round(time.time()-t0,1),*a,flush=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
f=open(glb,'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n)); base=28+n
def ac(i,t,c):
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; f.seek(base+v['byteOffset']); return np.fromfile(f,t,a['count']*c)
p=ac(0,'<f4',3).reshape(-1,3); ix=ac(4,'<u4',1).astype(np.int32)
E=1.8; co=np.empty_like(p); co[:,0]=p[:,0]*E; co[:,1]=-p[:,2]*E; co[:,2]=p[:,1]*E; del p
# solda pontos no mesmo lugar (as emendas da textura)
_,pri,inv=np.unique(co.view([('',co.dtype)]*3).ravel(),return_index=True,return_inverse=True); inv=inv.ravel().astype(np.int32)
t=inv[ix].reshape(-1,3); ok=(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2]); t=t[ok]; co=co[pri]; log('pontos',len(co),'tri',len(t))
m=bpy.data.meshes.new('b'); m.vertices.add(len(co)); m.vertices.foreach_set('co',co.ravel()); m.loops.add(t.size); m.loops.foreach_set('vertex_index',t.ravel()); m.polygons.add(len(t)); m.polygons.foreach_set('loop_start',np.arange(0,t.size,3,dtype=np.int32)); del t,ix,inv,pri
m.update(calc_edges=True); m.validate(); o=bpy.data.objects.new('b',m); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active=o; log('malha')
d=o.modifiers.new('d','DECIMATE'); d.ratio=450000/len(m.polygons); bpy.ops.object.modifier_apply(modifier='d'); log('reduzida',len(o.data.vertices),len(o.data.polygons))
bpy.ops.wm.save_as_mainfile(filepath=S+'/m450.blend'); log('salvo')

os.makedirs(S+'/tex',exist_ok=True); os.makedirs(S+'/bake',exist_ok=True)
for im in G['images']: # as texturas do original
    v=G['bufferViews'][im['bufferView']]; f.seek(base+v['byteOffset']); q=im.get('name','').lower(); n='novo_cor.jpg' if 'basecolor' in q else 'novo_normal.png' if 'normal' in q else 'novo_rm.jpg'; open(S+'/tex/'+n,'wb').write(f.read(v['byteLength']))

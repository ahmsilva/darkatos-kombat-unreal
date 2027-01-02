# assa cor, metal/aspereza, relevo e sombra das dobras da malha cheia na reduzida
import os,bpy,sys,json,struct,numpy as np,time
S=sys.argv[sys.argv.index('--')+1]; so=sys.argv[sys.argv.index('--')+2:]; glb=os.environ['DK_GLB']; t0=time.time()
def log(*a): print('LOG',round(time.time()-t0,1),*a,flush=True)
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); B=bpy.data.objects['b']; SC=bpy.context.scene
f=open(glb,'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n)); base=28+n
def ac(i,t,c):
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; f.seek(base+v['byteOffset']); return np.fromfile(f,t,a['count']*c)
p=ac(0,'<f4',3).reshape(-1,3); co=np.empty_like(p); co[:,0]=p[:,0]*1.8; co[:,1]=-p[:,2]*1.8; co[:,2]=p[:,1]*1.8; del p
_,pri,inv=np.unique(co.view([('',co.dtype)]*3).ravel(),return_index=True,return_inverse=True); inv=inv.ravel().astype(np.int32); co=co[pri]
pr=G['meshes'][0]['primitives'][0]; ix=ac(pr['indices'],'<u4',1).astype(np.int32).reshape(-1,3); t=inv[ix]; ok=(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2]); t=t[ok]; uv=ac(pr['attributes']['TEXCOORD_0'],'<f4',2).reshape(-1,2)[ix[ok].ravel()]; uv[:,1]=1-uv[:,1]; del ix,inv,_
if os.path.exists(S+'/fica.npy'): k=np.load(S+'/fica.npy'); assert len(k)==len(t); t=t[k]; uv=uv.reshape(-1,3,2)[k].reshape(-1,2) # peça separada do modelo (mario/1_separa.py): o raio só enxerga o que é dela
m=bpy.data.meshes.new('cheia'); m.vertices.add(len(co)); m.vertices.foreach_set('co',co.ravel()); m.loops.add(t.size); m.loops.foreach_set('vertex_index',t.ravel()); m.polygons.add(len(t)); m.polygons.foreach_set('loop_start',np.arange(0,t.size,3,dtype=np.int32)); m.uv_layers.new(name='UV').data.foreach_set('uv',uv.ravel()); m.polygons.foreach_set('use_smooth',np.ones(len(t),bool)); del t,uv,co
m.update(calc_edges=True); H=bpy.data.objects.new('cheia',m); SC.collection.objects.link(H); log('cheia pronta')
def imagem(a,cor): i=bpy.data.images.load(S+'/tex/'+a); i.colorspace_settings.name='sRGB' if cor else 'Non-Color'; return i
mt=bpy.data.materials.new('H'); mt.use_nodes=True; nt=mt.node_tree; nt.nodes.clear(); out=nt.nodes.new('ShaderNodeOutputMaterial'); em=nt.nodes.new('ShaderNodeEmission'); pb=nt.nodes.new('ShaderNodeBsdfPrincipled'); nm=nt.nodes.new('ShaderNodeNormalMap'); tx={}
for k,a,c in (('cor','novo_cor.jpg',1),('rm','novo_rm.jpg',0),('nor','novo_normal.png',0)): tx[k]=nt.nodes.new('ShaderNodeTexImage'); tx[k].image=imagem(a,c)
nt.links.new(tx['nor'].outputs[0],nm.inputs['Color']); nt.links.new(nm.outputs[0],pb.inputs['Normal']); m.materials.append(mt)
bm=bpy.data.materials.new('B'); bm.use_nodes=True; alvo=bm.node_tree.nodes.new('ShaderNodeTexImage'); bm.node_tree.nodes.active=alvo; B.data.materials.clear(); B.data.materials.append(bm)
SC.render.engine='CYCLES'; SC.cycles.device='CPU'; SC.cycles.use_denoising=False; SC.render.bake.use_selected_to_active=True; SC.render.bake.cage_extrusion=.004; SC.render.bake.max_ray_distance=.012; SC.render.bake.margin=10; SC.render.bake.margin_type='EXTEND'; SC.render.bake.normal_g='NEG_Y'; SC.view_settings.view_transform='Standard'
w=bpy.data.worlds.new('w'); SC.world=w; w.light_settings.distance=.12
for o in SC.objects: o.select_set(o in (B,H))
bpy.context.view_layer.objects.active=B
def assa(nome,tipo,res,am,cor):
    if so and nome not in so: return
    i=bpy.data.images.new(nome,res,res,alpha=True,float_buffer=nome!='cor'); i.colorspace_settings.name='sRGB' if cor else 'Non-Color'; i.generated_color=(0,0,0,0); alvo.image=i; SC.cycles.samples=am
    if tipo=='EMIT': nt.links.new(tx[nome].outputs[0],em.inputs[0]); nt.links.new(em.outputs[0],out.inputs[0])
    else: nt.links.new(pb.outputs[0],out.inputs[0])
    if tipo=='NORMAL': bpy.ops.object.bake(type='NORMAL',normal_space='TANGENT')
    else: bpy.ops.object.bake(type=tipo)
    a=np.empty(res*res*4,np.float32); i.pixels.foreach_get(a); np.save(f'{S}/bake/{nome}.npy',a.reshape(res,res,4).astype(np.float16)); bpy.data.images.remove(i); log('assou',nome)
assa('nor','NORMAL',4096,4,0); assa('cor','EMIT',4096,4,1); assa('rm','EMIT',2048,4,0); assa('ao','AO',2048,24,0)

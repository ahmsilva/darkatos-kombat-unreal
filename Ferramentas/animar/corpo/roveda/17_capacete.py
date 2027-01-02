# o capacete do Roveda: parte do "Magneto Helmet" de XXVW (Sketchfab, CC BY 4.0), alisado, encaixado na cabeça dele e cortado em chapas, que voam e se juntam na transformação.
# O formato é o do modelo, sem entortar nada: ele só aumenta, inclina e muda de lugar até a cabeça caber dentro. Se um dia a cabeça mudar, mexa em ESCALA, INCLINA e ONDE, nunca no formato.
# As cores são do 17_cores.py. Escreve SM_Capacete_Roveda_<n>.glb, na posição do corpo em repouso
#   blender -b --factory-startup -P 17_capacete.py -- <pasta do modelo> <SK_Roveda.glb> <pasta de saída>
import bpy,bmesh,sys,math,numpy as np
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
DE,CORPO,PARA=sys.argv[-3:]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=DE+'/scene.gltf'); o=next(x for x in bpy.data.objects if x.type=='MESH'); m=o.data; m.transform(o.matrix_world); o.parent=None; o.matrix_world.identity()
for x in list(bpy.data.objects):
    if x is not o: bpy.data.objects.remove(x)
ESCALA=(1.43e-3,1.43e-3,1.43e-3); INCLINA=17 # ESCALA: metros por unidade do modelo, em x, y e z. INCLINA: graus em volta de X, a testa para a frente e a nuca para cima
BICO=Vector((0,-83.3,46)); ONDE=Vector((0,-.169,1.662)) # BICO: a ponta do V da testa, no modelo; ONDE: onde ela cai no corpo
xs=[v.co.x for v in m.vertices]; m.transform(Matrix.Translation((-(min(xs)+max(xs))/2,0,0)))
# ---- solda, quinas vivas e alisado, ainda nas medidas do modelo
im=bpy.data.images.load(DE+'/textures/initialShadingGroup_baseColor.png'); L,A=im.size; T=np.array(im.pixels[:],dtype=np.float32).reshape(A,L,4)[:,:,:3]
bm=bmesh.new(); bm.from_mesh(m); bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.013); cru=BVHTree.FromBMesh(bm); cantos=[v.co.copy() for v in bm.verts]; cr=bm.edges.layers.float.get('crease_edge') or bm.edges.layers.float.new('crease_edge')
for e in bm.edges: e[cr]=1. if len(e.link_faces)!=2 or e.calc_face_angle(0)>math.radians(33) else 0.
bmesh.ops.join_triangles(bm,faces=bm.faces,angle_face_threshold=.6,angle_shape_threshold=.8,cmp_uvs=True); lay=bm.faces.layers.int.new('chapa'); uv=bm.loops.layers.uv.active
for f in bm.faces: # quem diz o que é friso é a cor da foto
    u=sum((Vector(x[uv].uv) for x in f.loops),Vector((0,0)))/len(f.loops); r,g,b=T[int(u.y%1*A)%A,int(u.x%1*L)%L]; f[lay]=int(b>r*1.05 and b>.06)
bm.to_mesh(m); bm.free()
s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=2; s.uv_smooth='PRESERVE_BOUNDARIES'; alvo=np.array([v.co for v in m.vertices]); base=alvo.copy()
for _ in range(3): # alisar encolhe o domo: a grade incha um pouco antes, para a casca lisa passar pelos pontos do modelo
    m.vertices.foreach_set('co',base.astype(np.float32).ravel()); m.update(); g=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); base+=.8*(alvo-np.array([v.co for v in g.data.vertices[:len(alvo)]]))
m.vertices.foreach_set('co',base.astype(np.float32).ravel()); m.update(); bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.modifier_apply(modifier='s')
# ---- as chapas: a casca se corta em gomos e os frisos roxos viram peças à parte. Os cortes são nas medidas do modelo e não dependem do encaixe
def casca(c): # testa, alto, nuca, e os dois lados em cima e embaixo
    l=0 if c.x>0 else 1
    if c.z<8: return 2+l if c.y<-5 else 4+l
    if c.y<-28: return 0 if abs(c.x)<36 and c.z>40 else 6+l
    return 1 if abs(c.x)<33 and c.z>72 else 8+l if c.y<32 else 10+l
def friso(c):
    l=0 if c.x>0 else 1
    if c.z>30 and not(c.z<44 and abs(c.x)>40 and c.y>-60): return 15 # a sobrancelha
    return 16+l if c.z>-40 and c.y<10 else 18+l # em volta dos olhos e das faces; a barra de baixo
bm=bmesh.new(); bm.from_mesh(m); lay=bm.faces.layers.int['chapa']; bm.faces.ensure_lookup_table(); visto=set(); ilhas=[]
for f in bm.faces: # os frisos são duas ilhas de cor: a menor é o emblema da testa, a outra corre pela sobrancelha, pelas faces e pela barra
    if f.index in visto or not f[lay]: continue
    visto.add(f.index); ilha=[f]; ilhas.append(ilha)
    for g in ilha:
        for h in (h for e in g.edges for h in e.link_faces if h[lay] and h.index not in visto): visto.add(h.index); ilha.append(h)
assert len(ilhas)==2; emblema={f.index for f in min(ilhas,key=len)}
for f in bm.faces: c=f.calc_center_median(); f[lay]=(12 if abs(c.x)<19 else 13 if c.x>0 else 14) if f.index in emblema else friso(c) if f[lay] else casca(c) # o losango da testa e os chifres
lisa=BVHTree.FromBMesh(bm); print('LOG alisar mudou o formato em até',round(max(lisa.find_nearest(c)[3] for c in cantos)*ESCALA[2]*1000,2),'mm')
# ---- o encaixe: escala, inclinação e lugar, e mais nada
E=Matrix.Translation(ONDE)@Matrix.Rotation(math.radians(INCLINA),4,'X')@Matrix.Diagonal((*ESCALA,1))@Matrix.Translation(-BICO); bm.transform(E); bm.normal_update()
# ---- confere: pele do rosto para fora da casca, e a folga em cada altura
antes=set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=CORPO); novos=set(bpy.data.objects)-antes
for r in novos:
    if r.type=='ARMATURE': r.data.pose_position='REST'
bpy.context.view_layer.update(); casco=BVHTree.FromBMesh(bm); P={}
for r in novos:
    if r.type!='MESH': continue
    nomes=[t.material.name.split('.')[0] if t.material else '' for t in r.material_slots]; w=[r.matrix_world@v.co for v in r.data.vertices]
    if nomes: # onde o aço atravessa o que continua à mostra com ele posto
        T=[f.vertices[:] for f in r.data.polygons if nomes[f.material_index] not in('M_Couro','M_Cabelo_Boris')]; b=[sum((w[i] for i in T[j]),Vector())/len(T[j]) for _,j in casco.overlap(BVHTree.FromPolygons(w,T))]; print('LOG',r.name,'cruzamentos com a pele e o traje:',len(b),(np.min(b,0).round(3),np.max(b,0).round(3)) if b else '')
    for f in r.data.polygons:
        if nomes: P.setdefault(nomes[f.material_index],{}).update({i:w[i] for i in f.vertices})
def mede(nome,a,b): # quantos pontos ficam do lado de fora, quanto saem, e a menor folga dos que estão dentro, até a face de fora do aço
    n=fora=0; sai=0; folga=9; ruim=[]
    for p in P.get(nome,{}).values():
        if not a<=p.z<b or abs(p.x)>.14: continue
        n+=1; c=Vector((0,-.03,p.z)); d=p-c; r=d.length; d.normalize(); q=casco.ray_cast(p+d*1e-5,d)[0]; i=casco.ray_cast(c,d,r)[0]; j=casco.ray_cast(p+d*.3,-d,.3)[0]
        if i is not None and q is None: fora+=1; k=casco.find_nearest(p)[3]; sai=max(sai,k); ruim.append(p) # passou das duas paredes
        elif q is not None: folga=min(folga,(j-p).length)
    if n: print('LOG',nome,f'z {a:.2f}-{b:.2f}: {n} pontos, {fora} fora (até {sai*1000:.1f} mm), folga {folga*1000:.1f} mm',(np.min(ruim,0).round(3),np.max(ruim,0).round(3)) if ruim else '')
for z in np.arange(1.50,1.72,.03): mede('M_Roveda',z,z+.03)
mede('M_Couro',1.55,1.70); mede('M_Couro',1.70,1.82)
for r in novos: bpy.data.objects.remove(r)
# ---- escreve
usadas=sorted({f[lay] for f in bm.faces}); bm.to_mesh(m); print('LOG faces',len(bm.faces),'chapas',usadas,{k:sum(f[lay]==k for f in bm.faces) for k in usadas}); assert usadas==list(range(20))
for k in usadas:
    b=bm.copy(); l2=b.faces.layers.int['chapa']; bmesh.ops.delete(b,geom=[f for f in b.faces if f[l2]!=k],context='FACES')
    q=bpy.data.meshes.new(f'SM_Capacete_Roveda_{k:02d}'); b.to_mesh(q); b.free(); x=bpy.data.objects.new(q.name,q); bpy.context.scene.collection.objects.link(x)
    for p in q.polygons: p.use_smooth=True
    q.set_sharp_from_angle(angle=math.radians(38)) if hasattr(q,'set_sharp_from_angle') else None
    mt=bpy.data.materials.get('M_Capacete_Roveda') or bpy.data.materials.new('M_Capacete_Roveda'); q.materials.clear(); q.materials.append(mt)
    bpy.ops.object.select_all(action='DESELECT'); x.select_set(True); bpy.context.view_layer.objects.active=x; bpy.ops.export_scene.gltf(filepath=f'{PARA}/{q.name}.glb',use_selection=True,export_format='GLB',export_tangents=False,export_materials='PLACEHOLDER',export_yup=True)
c=np.array([v.co for v in m.vertices]); print('LOG caixa',c.min(0).round(3),c.max(0).round(3))

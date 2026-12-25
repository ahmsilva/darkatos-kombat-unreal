# reduz por região (mãos e rosto com mais detalhe) até uns 71 mil triângulos
import os,bpy,bmesh,sys,numpy as np
from mathutils import Vector
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/m450b.blend'); o=bpy.data.objects['b']; m=o.data
b=bmesh.new(); b.from_mesh(m); dl=b.verts.layers.deform.verify(); g=o.vertex_groups['remendo'].index
for s in (1,-1):
    M=lambda x,y,z:Vector((x*s,y,z)); p1,p2,p3=M(.4785,-.015,.868),M(.474,.02,.886),M(.437,0,.945); n=(p2-p1).cross(p3-p1).normalized(); n=n if n.x*s>0 else -n; C=M(.484,.006,.889)
    peso={}
    for v in b.verts:
        r=(v.co-C).length
        if r<.038 and (v.co-p1).dot(n)>-.009:
            k=min(1,max(0,(.038-r)/.018)); k=k*k*(3-2*k); h=(v.co-p1).dot(n); peso[v]=k
            if h>0: v.co-=n*h*k*.75
    for _ in range(25):
        novo={v:v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges),Vector())/len(v.link_edges),k*.6) for v,k in peso.items()}
        for v,c in novo.items(): v.co=c
    print('LOG',len(peso))
b.normal_update()
# redução por região, sem abrir emendas: só o que está selecionado encolhe
def regiao(v):
    c=v.co
    if abs(c.x)>.36 and c.z<.955: return 'mao'
    if c.z>1.56 and abs(c.x)<.12 and v.co.y<.02 and c.z<1.72 and abs(c.x)<.085: return 'rosto'
    if c.z>1.56 and abs(c.x)<.12: return 'cabelo'
    if c.z<.045 and c.y<-.02: return 'dedospe'
    return 'corpo'
R={}
for v in b.verts: R.setdefault(regiao(v),[]).append(v.index)
b.to_mesh(m); b.free()
ALVO={'mao':13000,'rosto':9000,'cabelo':15000,'dedospe':4000,'corpo':31000}
bpy.context.view_layer.objects.active=o; o.select_set(True)
gs={k:o.vertex_groups.new(name='r_'+k) for k in R}
for k,l in R.items(): gs[k].add(l,1,'REPLACE')
bpy.context.scene.tool_settings.mesh_select_mode=(True,False,False)
for k in ALVO:
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); o.vertex_groups.active_index=gs[k].index; bpy.ops.object.vertex_group_select()
    bpy.ops.object.mode_set(mode='OBJECT'); n=sum(p.select for p in m.polygons); bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.decimate(ratio=ALVO[k]/n); bpy.ops.object.mode_set(mode='OBJECT'); print('LOG',k,n,'->',sum(p.select for p in m.polygons),'total',len(m.polygons))
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.dissolve_degenerate(threshold=1e-5); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT')
for k in R: o.vertex_groups.remove(o.vertex_groups['r_'+k])
for p in m.polygons: p.use_smooth=True
print('LOG final',len(m.vertices),len(m.polygons)); bpy.ops.wm.save_as_mainfile(filepath=S+'/baixa.blend')

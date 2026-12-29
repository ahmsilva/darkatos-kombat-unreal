# reduz por região o corpo já sem óculos (1_separa.py) até uns 92 mil triângulos; o cabelo é grande e fica com mais
import bpy,sys,numpy as np
S=sys.argv[-1]; bpy.ops.wm.read_factory_settings(use_empty=True); Z=np.load(S+'/corpo.npz'); m=bpy.data.meshes.new('b'); m.from_pydata(Z['co'].tolist(),[],Z['tri'].tolist()); m.validate(); o=bpy.data.objects.new('b',m); bpy.context.scene.collection.objects.link(o)
def regiao(c):
    x=abs(c.x)
    if x>.44 and c.z<1.02: return 'mao'
    if 1.562<c.z<1.612 and x<.068 and c.y<-.012: return 'olhos'
    if 1.485<c.z<1.635 and x<.080 and c.y<.015: return 'rosto'
    if c.z>1.40 and (c.z>1.62 or c.y>.03 or x>.075) and (c.z>1.47 or c.y>.09) and x<.19: return 'cabelo'
    if c.z<.045: return 'sola'
    return 'corpo'
ALVO={'mao':11000,'olhos':8000,'rosto':9000,'cabelo':22000,'sola':1500,'corpo':42000}; R={k:[] for k in ALVO}
for v in m.vertices: R[regiao(v.co)].append(v.index)
bpy.context.view_layer.objects.active=o; o.select_set(True); gs={k:o.vertex_groups.new(name='r_'+k) for k in R}
for k,l in R.items(): gs[k].add(l,1,'REPLACE')
bpy.context.scene.tool_settings.mesh_select_mode=(True,False,False)
for k in ALVO:
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); o.vertex_groups.active_index=gs[k].index; bpy.ops.object.vertex_group_select()
    bpy.ops.object.mode_set(mode='OBJECT'); n=sum(p.select for p in m.polygons); bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.decimate(ratio=min(1,ALVO[k]/n)); bpy.ops.object.mode_set(mode='OBJECT'); print('LOG',k,n,'->',sum(p.select for p in m.polygons),'total',len(m.polygons))
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.dissolve_degenerate(threshold=1e-5); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT')
o.vertex_groups.clear()
for p in m.polygons: p.use_smooth=True
print('LOG final',len(m.vertices),len(m.polygons)); bpy.ops.wm.save_as_mainfile(filepath=S+'/baixa.blend')

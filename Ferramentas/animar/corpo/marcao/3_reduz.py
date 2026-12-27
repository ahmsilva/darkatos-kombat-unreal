# reduz por região (olhos, rosto, mãos e cachos com mais detalhe) até uns 80 mil triângulos
import bpy,sys
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/m450b.blend'); o=bpy.data.objects['b']; m=o.data; m.materials.clear()
def regiao(c):
    x=abs(c.x)
    if x>.385 and c.z<.985: return 'mao'
    if 1.595<c.z<1.645 and x<.065 and c.y<-.08: return 'olhos'
    if 1.50<c.z<1.665 and x<.085 and c.y<.0: return 'rosto'
    if c.z>1.55 and x<.13: return 'cabelo'
    if c.z<.045: return 'sola'
    return 'corpo'
ALVO={'mao':13000,'olhos':6000,'rosto':8000,'cabelo':17000,'sola':2000,'corpo':35000}; R={k:[] for k in ALVO}
for v in m.vertices: R[regiao(v.co)].append(v.index)
o.vertex_groups.clear(); bpy.context.view_layer.objects.active=o; o.select_set(True); gs={k:o.vertex_groups.new(name='r_'+k) for k in R}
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

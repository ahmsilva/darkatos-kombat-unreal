# reduz a capa do Soberano até uns 15 mil triângulos (o pano é refeito a cada quadro, no processador)
import bpy,sys
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/m450b.blend'); o=bpy.data.objects['b']; m=o.data; m.materials.clear(); bpy.context.view_layer.objects.active=o; o.select_set(True)
d=o.modifiers.new('d','DECIMATE'); d.ratio=15000/len(m.polygons); bpy.ops.object.modifier_apply(modifier='d')
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.dissolve_degenerate(threshold=1e-5); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT')
for p in m.polygons: p.use_smooth=True
print('LOG capa',len(m.vertices),len(m.polygons)); bpy.ops.wm.save_as_mainfile(filepath=S+'/baixa.blend')

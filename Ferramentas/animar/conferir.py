# Desenha quadros das animações para conferir. Uso: blender -b --factory-startup -P conferir.py -- <modelo.glb> <pasta> Nome:segundos ...
import bpy, sys, math
from mathutils import Vector
glb, pasta, *ped = sys.argv[sys.argv.index('--') + 1:]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = 60; bpy.ops.import_scene.gltf(filepath=glb); S = bpy.context.scene
arm = next(o for o in S.objects if o.type == 'ARMATURE'); print('ACOES', len(bpy.data.actions), 'ossos', len(arm.data.bones))
for o in list(S.objects):
    if o.type == 'MESH' and not o.vertex_groups: bpy.data.objects.remove(o)
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .62, .72, 1)
sol = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN')); sol.data.energy = 3.5; sol.rotation_euler = (math.radians(50), 0, math.radians(35)); S.collection.objects.link(sol)
bpy.ops.mesh.primitive_plane_add(size=20)
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); S.collection.objects.link(cam); S.camera = cam; cam.data.type = 'ORTHO'; cam.data.ortho_scale = 2.5; cam.location = (4.2, -3.2, 1.7); cam.rotation_euler = (Vector((0, 0, .95)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
S.render.engine = next(e for e in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT') if e in {i.identifier for i in S.render.bl_rna.properties['engine'].enum_items}); S.render.resolution_x = S.render.resolution_y = 360; ad = arm.animation_data or arm.animation_data_create()
for t in list(ad.nla_tracks): ad.nla_tracks.remove(t)
for i, p in enumerate(ped):
    n, s = p.split(':'); a = next(x for x in bpy.data.actions if x.name == n or x.name.startswith(n + '_Arm') or x.name.split('.')[0] == n); ad.action = a
    if hasattr(ad, 'action_slot') and a.slots: ad.action_slot = a.slots[0]
    f = float(s) * 60; S.frame_set(int(f), subframe=f % 1); S.render.filepath = f'{pasta}/{i:02d}_{n}.png'; bpy.ops.render.render(write_still=True)

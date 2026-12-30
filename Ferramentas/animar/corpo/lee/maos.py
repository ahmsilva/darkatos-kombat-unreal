# Blender: tira as mãos com dedos do Marcao_Master.blend e guarda em numpy
#   blender -b --factory-startup -P maos.py -- Marcao_Character/Blender/Marcao_Master.blend saida.npz
import bpy,sys,numpy as np
a=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.open_mainfile(filepath=a[0]); o=bpy.data.objects['Hands_Mesh']; m=o.data; M=np.array(o.matrix_world)
arm=[x for x in bpy.data.objects if x.type=='ARMATURE' and 'LeftHand' in x.data.bones][0]; AM=np.array(arm.matrix_world)
v=np.zeros(len(m.vertices)*3); m.vertices.foreach_get('co',v); v=v.reshape(-1,3)@M[:3,:3].T+M[:3,3]
m.calc_loop_triangles(); t=np.array([x.loops[:] for x in m.loop_triangles]); lv=np.array([l.vertex_index for l in m.loops]); uv=np.zeros(len(m.loops)*2); m.uv_layers.active.data.foreach_get('uv',uv); uv=uv.reshape(-1,2)
n=np.array([x.vector[:] for x in m.corner_normals])@M[:3,:3].T
gs=[g.name for g in o.vertex_groups]; W=np.zeros((len(v),len(gs)))
for x in m.vertices:
    for g in x.groups: W[x.index,g.group]=g.weight
B={b.name:((AM[:3,:3]@np.array(b.head_local)+AM[:3,3]).tolist(),(AM[:3,:3]@np.array(b.tail_local)+AM[:3,3]).tolist()) for b in arm.data.bones if b.name.startswith(('LeftHand','RightHand','LeftForeArm','RightForeArm'))}
np.savez(a[1],v=v,t=t,lv=lv,uv=uv,n=n,W=W,gs=np.array(gs),bn=np.array(list(B)),bh=np.array([B[k][0] for k in B]),bt=np.array([B[k][1] for k in B]))

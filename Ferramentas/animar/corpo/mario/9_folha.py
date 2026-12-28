# tira do Blender a capa reduzida com as tangentes do relevo assado, para 9_capa.py
import bpy,sys,numpy as np
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); m=bpy.data.objects['b'].data; nv=len(m.vertices); nl=len(m.loops); assert all(p.loop_total==3 for p in m.polygons)
def pega(c,n,k,t=np.float32): a=np.empty(n*k,t); c[0].foreach_get(c[1],a); return a.reshape(-1,k) if k>1 else a
m.calc_tangents(); np.savez(S+'/folha_uv.npz',co=pega((m.vertices,'co'),nv,3),n=pega((m.vertices,'normal'),nv,3),vi=pega((m.loops,'vertex_index'),nl,1,np.int32),uv=pega((m.uv_layers.active.data,'uv'),nl,2),t=pega((m.loops,'tangent'),nl,3),s=pega((m.loops,'bitangent_sign'),nl,1)); print('LOG folha',nv,nl)

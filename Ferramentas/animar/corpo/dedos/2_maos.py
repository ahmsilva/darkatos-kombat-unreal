# separa os dedos, que no modelo original vêm colados até o meio da primeira falange
import bpy,bmesh,sys,numpy as np
from mathutils import Vector as V
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/m450.blend'); o=bpy.data.objects['b']; m=o.data
# cada vão: os dois cantos da emenda (palma e costas da mão) em três alturas, no lado esquerdo
VAOS=[[((.5065,-.0809,.838),(.5097,-.0821,.838)),((.5038,-.0785,.846),(.5079,-.0803,.846)),((.4991,-.0759,.854),(.5074,-.0791,.854))],
      [((.4985,-.1062,.838),(.5050,-.1097,.838)),((.4950,-.1038,.846),(.5038,-.1082,.846)),((.4906,-.1006,.854),(.5024,-.1065,.854))],
      [((.4850,-.1312,.838),(.4903,-.1359,.838)),((.4824,-.1291,.846),(.4891,-.1341,.846)),((.4791,-.1256,.854),(.4871,-.1312,.854))]]
FUNDO,TOPO,FOLGA=(.8325,.8275,.8315),.8595,.004; planos=[]
b=bmesh.new()
for s in(1,-1):
    for L,baixo in zip(VAOS,FUNDO):
        P=np.array(L).reshape(-1,3); c=P.mean(0); n=np.linalg.svd(P-c)[2][2]; n*=np.sign(n[1])
        # cantos do corte acompanham a emenda, com folga para fora; mais largo embaixo, fino em cima
        lado=[np.polyfit([l[0][2] for l in L],[l[k][0] for l in L],1) for k in(0,1)]; v=[]
        for z,e in((baixo,.0004),(TOPO,.00015)):
            for k,f in((0,-FOLGA),(1,FOLGA)):
                x=np.polyval(lado[k],z)+f; y=c[1]-(n[0]*(x-c[0])+n[2]*(z-c[2]))/n[1]
                for q in(-1,1): p=np.array((x,y,z))+n*e*q; v.append(b.verts.new(V((p[0]*s,p[1],p[2]))))
        planos.append((s,c,n,baixo,lado))
        # v: baixo-palma -,+ | baixo-costas -,+ | cima-palma -,+ | cima-costas -,+
        for f in((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)): b.faces.new([v[i] for i in f])
bmesh.ops.recalc_face_normals(b,faces=b.faces); mc=bpy.data.meshes.new('corte'); b.to_mesh(mc); b.free(); c=bpy.data.objects.new('corte',mc); bpy.context.collection.objects.link(c)
antes=len(m.vertices); bpy.context.view_layer.objects.active=o; d=o.modifiers.new('c','BOOLEAN'); d.operation='DIFFERENCE'; d.solver='EXACT'; d.object=c; bpy.ops.object.modifier_apply(modifier='c'); bpy.data.objects.remove(c); m=o.data
b=bmesh.new(); b.from_mesh(m); bmesh.ops.triangulate(b,faces=[f for f in b.faces if len(f.verts)>3]); b.verts.ensure_lookup_table()
bmesh.ops.dissolve_degenerate(b,dist=1e-6,edges=b.edges)
vis=set(); pecas=[]
for v in b.verts: # sobra só o corpo: lasca solta do corte sai
    if v in vis: continue
    p=[v]; vis.add(v)
    for x in p:
        for e in x.link_edges:
            w=e.other_vert(x)
            if w not in vis: vis.add(w); p.append(w)
    pecas.append(p)
pecas.sort(key=len); print('LOG peças',[len(p) for p in pecas][-6:]); bmesh.ops.delete(b,geom=[v for p in pecas[:-1] for v in p],context='VERTS')
# arredonda a quina do corte
pes={}
for v in b.verts:
    for s,c,n,baixo,lado in planos:
        if v.co.x*s<.4 or not baixo-.003<v.co.z<TOPO+.002: continue
        q=np.array((v.co.x*s,v.co.y,v.co.z)); h=abs((q-c)@n); x0,x1=(np.polyval(l,q[2]) for l in lado)
        if h<.0022 and x0-.003<q[0]<x1+.003: pes[v]=1-h/.0022
for _ in range(14):
    novo={v:v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges),V())/len(v.link_edges),k*.6) for v,k in pes.items()}
    for v,x in novo.items(): v.co=x
print('LOG alisados',len(pes)); print('LOG pontos',antes,'->',len(b.verts),'aresta aberta',sum(e.is_boundary for e in b.edges)); b.to_mesh(m); b.free(); bpy.ops.wm.save_as_mainfile(filepath=S+'/m450b.blend')

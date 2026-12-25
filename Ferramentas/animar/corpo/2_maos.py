# conserta as mãos: tira os dois dedos a mais de cada uma e fecha o buraco
import os,bpy,bmesh,sys,numpy as np
from mathutils import Vector
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/m450.blend'); o=bpy.data.objects['b']; m=o.data
# dois dedos a mais nas costas de cada mão: ponta, ponto da base onde cortar
EXTRA=[((.528,.005,.833),(.4805,-.003,.878)),((.526,.026,.872),(.479,.0135,.8945))]
b=bmesh.new(); b.from_mesh(m); dl=b.verts.layers.deform.verify(); g=o.vertex_groups.new(name='remendo').index
def suaviza(pesos,vezes):
    for _ in range(vezes):
        novo={v:v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges),Vector())/len(v.link_edges),k) for v,k in pesos.items() if v.link_edges}
        for v,c in novo.items(): v.co=c
for s in (1,-1):
    buraco=set(); fora=set()
    for tip,base in EXTRA:
        T=Vector((tip[0]*s,tip[1],tip[2])); C=Vector((base[0]*s,base[1],base[2])); d=(T-C).normalized(); L=(T-C).length
        ini=min(b.verts,key=lambda v:(v.co-T).length_squared); pilha=[ini]; vis={ini}
        while pilha:
            v=pilha.pop()
            for e in v.link_edges:
                w=e.other_vert(v)
                if w in vis: continue
                r=w.co-C; t=r.dot(d)
                if t<=0 or (r-d*t).length>.0165+(.004 if t<.012 else 0): continue
                vis.add(w); pilha.append(w)
        fora|=vis
    print('LOG tirando',len(fora)); bmesh.ops.delete(b,geom=list(fora),context='VERTS')
    # sobras soltas e pontas penduradas
    perto=[v for v in b.verts if v.co.x*s>.43 and .85<v.co.z<.93]
    bmesh.ops.delete(b,geom=[v for v in perto if len(v.link_faces)<=1],context='VERTS')
    antes=set(b.faces); bordas=[e for e in b.edges if e.is_boundary and e.verts[0].co.x*s>.43 and .85<e.verts[0].co.z<.93]; print('LOG borda',len(bordas))
    bmesh.ops.holes_fill(b,edges=bordas,sides=0); novas=[f for f in b.faces if f not in antes]; print('LOG tampas',[len(f.verts) for f in novas])
    r=bmesh.ops.triangulate(b,faces=novas,quad_method='BEAUTY',ngon_method='BEAUTY'); novas=r['faces']
    for _ in range(6):
        longas=[e for e in {e for f in novas for e in f.edges} if e.calc_length()>.0022 and not any(f not in set(novas) for f in e.link_faces)]
        if not longas: break
        r=bmesh.ops.subdivide_edges(b,edges=longas,cuts=1); vel={f for f in b.faces if f not in antes}; bmesh.ops.triangulate(b,faces=[f for f in vel if len(f.verts)>3]); novas=[f for f in b.faces if f not in antes]
        bmesh.ops.beautify_fill(b,faces=novas,edges=[e for e in {e for f in novas for e in f.edges} if all(f not in antes for f in e.link_faces)])
        novas=[f for f in b.faces if f not in antes]
    miolo={v for f in novas for v in f.verts}; dist={v:0 for v in miolo}; fr=list(miolo)
    for k in range(1,9):
        nx=[]
        for v in fr:
            for e in v.link_edges:
                w=e.other_vert(v)
                if w not in dist: dist[w]=k; nx.append(w)
        fr=nx
    pes={v:(1. if d==0 else .75*(1-d/9)) for v,d in dist.items()}
    suaviza({v:1. for v,d in dist.items() if d==0 and not any(e.other_vert(v) not in miolo for e in v.link_edges)},120); suaviza(pes,45)
    for v,d in dist.items(): 
        if d<=3: v[dl][g]=1. if d<=1 else 1-(d-1)/3
    print('LOG remendo',len(miolo),'aresta aberta',sum(e.is_boundary for e in b.edges))
bmesh.ops.recalc_face_normals(b,faces=b.faces); b.to_mesh(m); b.free(); bpy.ops.wm.save_as_mainfile(filepath=S+'/m450b.blend')

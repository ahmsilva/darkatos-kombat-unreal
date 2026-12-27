# separa os dedos da luva, que no modelo original vêm colados até o meio da primeira falange (e o médio no anelar da mão esquerda, até mais adiante)
import bpy,bmesh,sys,numpy as np
from mathutils import Vector as V
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/m450.blend'); o=bpy.data.objects['b']; m=o.data
# eixos da mão esquerda aberta: d para a ponta dos dedos, la para o mínimo, pa para fora da palma; C é um ponto na raiz dos dedos
d=np.array([.28,-.25,-.92]); d/=np.linalg.norm(d); C=np.array([.466,-.076,.905]); la=np.array([0,1,0.]); la-=d*(la@d); la/=np.linalg.norm(la); pa=np.cross(d,la); pa*=-np.sign(pa[0])
# cada vão, em milímetros: (t, palma (la,pa), costas (la,pa)) onde o corte começa e onde acaba
VAOS=[((1,(-21.5,7),(-25.5,-4)),(27,(-26,1),(-26,-5))),((1,(.5,0),(-2,-15.5)),(40,(-1,-8),(-1,-12))),((1,(22,-7),(21.5,-14.5)),(21,(24.2,-10),(24.2,-15)))]
FOLGA=3.; planos=[]; b=bmesh.new()
for s in(1,-1):
    for vao in VAOS:
        v=[]; q=[]
        for (t,p,c),e in zip(vao,(.45,.16)):
            p,c=np.array(p,float),np.array(c,float); r=(p-c)/np.linalg.norm(p-c); n=np.array([r[1],-r[0]]); q.append((t,p,c))
            for x in(p+r*FOLGA,c-r*FOLGA):
                for k in(-1,1): a=x+n*e*k; w=C+(d*t+la*a[0]+pa*a[1])/1000; v.append(b.verts.new(V((w[0]*s,w[1],w[2]))))
        planos.append((s,q))
        for f in((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)): b.faces.new([v[i] for i in f])
bmesh.ops.triangulate(b,faces=b.faces[:]); bmesh.ops.recalc_face_normals(b,faces=b.faces); mc=bpy.data.meshes.new('corte'); b.to_mesh(mc); b.free(); c=bpy.data.objects.new('corte',mc); bpy.context.collection.objects.link(c)
antes=len(m.vertices); bpy.context.view_layer.objects.active=o; k=o.modifiers.new('c','BOOLEAN'); k.operation='DIFFERENCE'; k.solver='EXACT'; k.object=c; bpy.ops.object.modifier_apply(modifier='c'); bpy.data.objects.remove(c); m=o.data
b=bmesh.new(); b.from_mesh(m); bmesh.ops.triangulate(b,faces=[f for f in b.faces if len(f.verts)>3]); bmesh.ops.dissolve_degenerate(b,dist=1e-6,edges=b.edges); b.verts.ensure_lookup_table()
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
    if abs(v.co.x)<.4 or v.co.z>.95: continue
    for s,((t0,p0,c0),(t1,p1,c1)) in planos:
        if v.co.x*s<.4: continue
        r=(np.array((v.co.x*s,v.co.y,v.co.z))-C)*1000; t=r@d
        if not t0-3<t<t1+2: continue
        k=(t-t0)/(t1-t0); p,c=p0+(p1-p0)*k,c0+(c1-c0)*k; L=np.linalg.norm(p-c); u=(p-c)/L; a=np.array([r@la,r@pa])-c; h=abs(a@np.array([u[1],-u[0]]))
        if h<2.2 and -3<a@u<L+3: pes[v]=max(pes.get(v,0),1-h/2.2)
for _ in range(14):
    novo={v:v.co.lerp(sum((e.other_vert(v).co for e in v.link_edges),V())/len(v.link_edges),k*.6) for v,k in pes.items()}
    for v,x in novo.items(): v.co=x
print('LOG alisados',len(pes),'pontos',antes,'->',len(b.verts),'aresta aberta',sum(e.is_boundary for e in b.edges)); b.to_mesh(m); b.free(); bpy.ops.wm.save_as_mainfile(filepath=S+'/m450b.blend')

# as peças de ferro do Roveda: com elas ADKMetal monta lanças, espinhos, blocos, argolas e a casca do Sepulcro. Cada uma tem perto de 1 m, o comprimento no Z do Blender (o Z do Unreal) e a foto em metros na UV
#   blender -b --factory-startup -P ferro.py -- Fonte/Arena
import bpy,bmesh,sys,math,random
from mathutils import Vector,noise,Matrix
PARA=sys.argv[-1]; bpy.ops.wm.read_factory_settings(use_empty=True)
def casca(pts): b=bmesh.new(); [b.verts.new(p) for p in pts]; r=bmesh.ops.convex_hull(b,input=b.verts); bmesh.ops.delete(b,geom=[g for g in set(r['geom_interior']+r['geom_unused']) if isinstance(g,bmesh.types.BMVert)],context='VERTS'); return b
def prisma(perfil,z0,z1,cortes=1): # um contorno puxado no comprimento
    b=bmesh.new(); aneis=[[b.verts.new((x,y,z0+(z1-z0)*k/cortes)) for x,y in perfil] for k in range(cortes+1)]; n=len(perfil)
    for a,c in zip(aneis,aneis[1:]):
        for i in range(n): b.faces.new((a[i],a[(i+1)%n],c[(i+1)%n],c[i]))
    b.faces.new(aneis[0][::-1]); b.faces.new(aneis[-1]); return b
def amassa(b,f,q,s): # quina torta de ferro rasgado
    for v in b.verts: v.co+=noise.noise_vector(v.co*q+Vector((s,s*1.7,0)))*f
def quina(b,t,seg=2): bmesh.ops.bevel(b,geom=[e for e in b.edges if e.calc_face_angle(0)>.45],offset=t,segments=seg,profile=.6,affect='EDGES',clamp_overlap=True)
def grava(nome,b):
    bmesh.ops.remove_doubles(b,verts=b.verts,dist=1e-5); bmesh.ops.recalc_face_normals(b,faces=b.faces); bmesh.ops.triangulate(b,faces=b.faces); uv=b.loops.layers.uv.new('UVMap')
    for f in b.faces:
        n=f.normal; k=max(range(3),key=lambda i:abs(n[i])); a,c=[(1,2),(0,2),(0,1)][k]
        for l in f.loops: l[uv].uv=(l.vert.co[a],l.vert.co[c])
    m=bpy.data.meshes.new(nome); b.to_mesh(m); b.free(); o=bpy.data.objects.new(nome,m); bpy.context.scene.collection.objects.link(o)
    for p in m.polygons: p.use_smooth=True
    m.set_sharp_from_angle(angle=math.radians(32)); m.materials.append(bpy.data.materials.get('M_Ferro') or bpy.data.materials.new('M_Ferro'))
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.export_scene.gltf(filepath=f'{PARA}/{nome}.glb',use_selection=True,export_format='GLB',export_materials='PLACEHOLDER',export_yup=True); print('LOG',nome,len(m.polygons),[round(x,2) for x in o.dimensions])
r=random.Random(7)
# lâmina: um caco comprido, de gume dos dois lados e ponta torta
b=casca([(0,0,.5),(.085,.008,.16),(-.07,-.006,.22),(.10,0,-.12),(-.09,0,-.06),(.0,.030,-.02),(.01,-.030,.02),(.045,.018,-.40),(-.055,-.012,-.36),(.0,.014,-.5),(-.02,-.02,-.44),(.0,.024,.24),(.0,-.024,.26)]); quina(b,.004,1); grava('SM_Ferro_Lamina',b)
# placa: chapa grossa rasgada, um pouco curva
q=[]; n=13
for i in range(n): a=6.2832*i/n; k=.5*(1+.16*r.uniform(-1,1))/max(abs(math.cos(a)),abs(math.sin(a)))**.8; q.append((k*math.cos(a),k*math.sin(a)))
b=bmesh.new(); f=b.faces.new([b.verts.new((x,y,0)) for x,y in q]); bmesh.ops.triangulate(b,faces=[f]); bmesh.ops.subdivide_edges(b,edges=b.edges,cuts=2,use_grid_fill=True); amassa(b,.03,2.2,3)
for v in b.verts: v.co.z=-.16*(v.co.x**2)+noise.noise(v.co*2.5)*.035
g=bmesh.ops.extrude_face_region(b,geom=b.faces[:]); bmesh.ops.translate(b,verts=[x for x in g['geom'] if isinstance(x,bmesh.types.BMVert)],vec=(0,0,.07)); quina(b,.010); grava('SM_Ferro_Placa',b)
# viga: o perfil em I, torcido e com as pontas rasgadas
b=prisma([(-.13,-.15),(.13,-.15),(.13,-.115),(.02,-.105),(.02,.105),(.13,.115),(.13,.15),(-.13,.15),(-.13,.115),(-.02,.105),(-.02,-.105),(-.13,-.115)],-.5,.5,7)
for v in b.verts:
    v.co=Matrix.Rotation(.35*v.co.z,3,'Z')@v.co
    if abs(v.co.z)>.45: v.co.z+=noise.noise(Vector((v.co.x*9,v.co.y*9,v.co.z)))*.14
amassa(b,.014,3,9); quina(b,.005,1); grava('SM_Ferro_Viga',b)
# ponta: a da lança, de quatro gumes com cava
pf=[]; 
for i in range(8): a=6.2832*i/8; k=1 if i%2==0 else .52; pf.append((k*math.cos(a),k*math.sin(a)))
b=bmesh.new(); an=[]
for z,k in((-.5,.045),(-.40,.075),(-.34,.125),(-.20,.118),(.05,.085),(.28,.046),(.44,.014)): an.append([b.verts.new((x*k,y*k,z)) for x,y in pf])
t=b.verts.new((0,0,.5))
for a,c in zip(an,an[1:]):
    for i in range(8): b.faces.new((a[i],a[(i+1)%8],c[(i+1)%8],c[i]))
for i in range(8): b.faces.new((an[-1][i],an[-1][(i+1)%8],t))
b.faces.new(an[0][::-1]); quina(b,.003,1); grava('SM_Ferro_Ponta',b)
# torrão: minério arrancado da terra, com faces de quebra
b=casca([Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized()*r.uniform(.40,.54) for _ in range(34)]); quina(b,.02); bmesh.ops.subdivide_edges(b,edges=[e for e in b.edges if e.calc_length()>.2],cuts=1,use_grid_fill=True); amassa(b,.03,3.4,5); grava('SM_Ferro_Torrao',b)
# elo: um sexto de argola, raio de 1 m, com a borda dobrada
b=bmesh.new(); an=[]; sec=[(-.035,-.17),(.035,-.17),(.055,-.13),(.030,-.10),(.030,.10),(.055,.13),(.035,.17),(-.035,.17)]
for k in range(9): a=math.radians(-29+58*k/8); an.append([b.verts.new(((1+x)*math.cos(a),(1+x)*math.sin(a),z)) for x,z in sec])
for a,c in zip(an,an[1:]):
    for i in range(8): b.faces.new((a[i],a[(i+1)%8],c[(i+1)%8],c[i]))
b.faces.new(an[0][::-1]); b.faces.new(an[-1]); amassa(b,.008,5,2); quina(b,.006,1); grava('SM_Ferro_Elo',b)
# verga: vergalhão torcido, com as nervuras
b=bmesh.new(); an=[]
for k in range(33): z=-.5+k/32; k_=.030*(1.22 if k%4<2 else 1)*(1-.5*max(0,abs(z)-.44)/.06); dx,dy=.03*math.sin(z*5),.02*math.cos(z*4); an.append([b.verts.new((dx+k_*math.cos(6.2832*i/8+z*2),dy+k_*math.sin(6.2832*i/8+z*2),z)) for i in range(8)])
for a,c in zip(an,an[1:]):
    for i in range(8): b.faces.new((a[i],a[(i+1)%8],c[(i+1)%8],c[i]))
b.faces.new(an[0][::-1]); b.faces.new(an[-1]); grava('SM_Ferro_Verga',b)

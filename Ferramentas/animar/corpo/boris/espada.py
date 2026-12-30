# modela a espada reta e a bainha do Boris. Desenho nosso: cabo sem guarda, sulco violeta, metais de prata e lâmina com canal
# blender -b --factory-startup -P espada.py -- pasta_da_textura pasta_de_saida
import bpy,sys,os,math,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from espada_molde import *
T,sai=sys.argv[-2:]; V=[];F=[];UV=[];M=[]; mats=['M_Espada_Boris','M_Espada_Aco']; uv=lambda x,y:(x/L,1-y/A)
def face(vs,us,m=0): F.append(vs); UV.append(us); M.append(m)
def ponto(*p): V.append(tuple(map(float,p))); return len(V)-1
FIO=[]
def tubo(aneis,uvs,m=0,t0=None,t1=None,vivas=(),corte=None): # uvs: uma coluna a mais que os pontos
    ids=[[ponto(*p) for p in a] for a in aneis]; n=len(ids[0])
    for i in range(len(ids)-1):
        for k in range(n): j=(k+1)%n; face([ids[i][k],ids[i][j],ids[i+1][j],ids[i+1][k]],[uvs[i][k],uvs[i][k+1],uvs[i+1][k+1],uvs[i+1][k]],m)
    for i in range(len(ids)-1): FIO.extend((ids[i][k],ids[i+1][k]) for k in vivas) # arestas vivas: a luz quebra nelas
    if corte is not None: FIO.extend((ids[corte][k],ids[corte][(k+1)%n]) for k in range(n))
    if t0: face(ids[0][::-1],[t0]*n,m)
    if t1: face(ids[-1],[t1]*n,m)
def chapa(k,p=(0,0)): return uv(1500+CHAPAS.index(k)*250+122+p[0]*2600%100-50,620+p[1]*2600%200-100)
def secao(rx,ry,rc,lg=0.,fd=0.): # meia volta, do gume (+Y) ao dorso, com o sulco no meio da face larga
    arco=lambda a0,a1,cy:[(rx-rc+rc*math.cos(a),cy+rc*math.sin(a)) for a in np.linspace(a0,a1,7)]
    ys=[.0062,.0040,.0023,1.,.62,0.,-.62,-1.,-.0023,-.0040,-.0062]; pts=[]
    for i,y in enumerate(ys): pts.append((rx,y) if i<3 or i>7 else (rx-(fd if 4<=i<=6 else 0.),y*max(lg,1e-5)))
    return [(0.,ry)]+arco(math.pi/2,0,ry-rc)+pts+arco(0,-math.pi/2,-(ry-rc))+[(0.,-ry)]
def volta(m): return m+[(-x,y) for x,y in m[-2:0:-1]]
def corpo(p,zs):
    base=secao(p['rx'],p['ry'],p['rc'],LARGO,0.); c=np.r_[0,np.cumsum([math.dist(base[i],base[i+1]) for i in range(len(base)-1)])]; v=c/c[-1]; y0,h=p['lin']; an=[];us=[]; a,b=p['sulco']
    for z in zs:
        q=min(z-a,b-z); lg=0. if q<=0 else LARGO*math.sqrt(1-(1-min(1.,q/LARGO))**2); f=min(1.,(z-p['z0'])/.0012+.93,(p['z1']-z)/.0012+.93)
        m=secao(p['rx']*f,p['ry']*f,p['rc']*f,lg,FUNDO*min(1.,lg/LARGO*1.3)); an.append([(x,y,z) for x,y in volta(m)]); k=[uv(coluna(p,z),y0+h*t) for t in v]; us.append(k+k[-2::-1])
    tubo(an,us,0,chapa('escuro'),chapa('escuro'))
def zs_de(p,n):
    a,b=p['sulco']; e=np.array([0.,.08,.25,.5,.75,1.])*LARGO; return np.unique(np.round(np.r_[p['z0'],p['z0']+.0012,np.linspace(p['z0']+.003,p['z1']-.003,n),p['z1']-.0012,p['z1'],a+e,b-e],6))
def anel(perfil,k,t0=True,t1=True,rc=.0055): # peça lisa em volta: (z, rx, ry)
    an=[[(x,y,z) for x,y in volta(secao(rx,ry,min(rc,rx*.8)))] for z,rx,ry in perfil]; tubo(an,[[chapa(k,(q[0]+q[2],q[1])) for q in a+[a[0]]] for a in an],0,chapa(k) if t0 else None,chapa(k) if t1 else None)
def cinta(z0,z1,p,k,sobe=.0011,ch=.0007): r,s=p['rx'],p['ry']; anel([(z0,r-.0004,s-.0004),(z0,r+sobe-ch,s+sobe-ch),(z0+ch,r+sobe,s+sobe),(z1-ch,r+sobe,s+sobe),(z1,r+sobe-ch,s+sobe-ch),(z1,r-.0004,s-.0004)],k)
# ---- cabo
corpo(CABO,zs_de(CABO,40)); r,s=CABO['rx'],CABO['ry']
anel([(-.1225,r-.0035,s-.0035),(-.1222,r-.0010,s-.0010),(-.1208,r+.0008,s+.0008),(-.1060,r+.0012,s+.0012),(-.1050,r+.0005,s+.0005),(-.1050,r-.0004,s-.0004)],'prata'); cinta(-.1035,-.1010,CABO,'escuro',.0008,.0004)
cinta(.0955,.0975,CABO,'escuro',.0008,.0004); cinta(.0985,.1125,CABO,'prata',.0012,.0008)
# ---- colar da lâmina, com o degrau
anel([(.1120,.0052,.0186),(.1126,.0060,.0194),(.1320,.0056,.0191),(.1340,.0050,.0186),(.1345,.0044,.0180)],'latao',rc=.0022)
# ---- lâmina reta: gume, chanfro, crista, canal e dorso
z0,z1,zp=.1335,.8570,.8080; canal=(.150,.560); e=np.array([0,.15,.5,1.])*.004; Z=np.unique(np.round(np.r_[np.linspace(z0,zp,44),np.linspace(zp,z1-.0004,22),z1,canal[0]+e,canal[1]-e*3],6)); an=[];ua=[]
for z in Z:
    t=(z-z0)/(z1-z0); w=.0178-.0014*t; esp=.0039-.0007*t; q=max(0.,(z-zp)/(z1-zp)); g=w-(2*w-.0003)*(.86*q+.14*q**3.2) if q else w; d=-w; k=max(0.,(g-d)/(2*w)); esp*=1 if not q else .12+.88*k**.55
    y=lambda u:g+(d-g)*u; c=min(z-canal[0],canal[1]-z); c=0. if c<=0 else math.sqrt(1-(1-min(1.,c/.004))**2); fd=.0014*c
    lado=[(0.,y(0)),(esp*.30,y(.085)),(esp,y(.50)),(esp*.985,y(.62)),(esp*.98-fd,y(.655)),(esp*.95-fd,y(.775)),(esp*.94,y(.81)),(esp*.86,y(.965)),(esp*.52,y(1.)),(0.,y(1.)-.0004*k)]
    an.append([(x,yy,z) for x,yy in volta(lado)]); u=[(t,1-(w-yy)/(2*w)) for _,yy in lado]; ua.append(u+u[-2::-1])
n=len(an[0]); ar=[0,1,2,3,4,5,6,7,8,9]; tubo(an,ua,1,(0.,1.),(1.,0.),sorted({*ar,*[(n-k)%n for k in ar]}),int(np.argmin(abs(Z-zp))))
def grava(nome,quebra):
    global V,F,UV,M
    me=bpy.data.meshes.new(nome); me.from_pydata(V,[],F); lu=me.uv_layers.new(name='UV'); lu.data.foreach_set('uv',np.array([c for u in UV for c in u],np.float32).ravel()); o=bpy.data.objects.new(nome,me); bpy.context.scene.collection.objects.link(o)
    usados=sorted(set(M)); [me.materials.append(MAT[k]) for k in usados]; me.polygons.foreach_set('material_index',[usados.index(k) for k in M]); me.update()
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(quebra))
    viva=me.attributes.get('sharp_edge') or me.attributes.new('sharp_edge','BOOLEAN','EDGE'); fio={tuple(sorted(x)) for x in FIO}
    for ed in me.edges:
        if tuple(sorted(ed.vertices)) in fio: viva.data[ed.index].value=True
    FIO.clear()
    while len(o.modifiers): bpy.ops.object.modifier_apply(modifier=o.modifiers[0].name)
    bpy.ops.export_scene.gltf(filepath=sai+'/'+nome+'.glb',use_selection=True,export_yup=False,export_animations=False,export_tangents=False,export_image_format='NONE'); co=np.array([v.co[:] for v in me.vertices]); print('LOG',nome,len(me.polygons),co.min(0).round(4),co.max(0).round(4)); V,F,UV,M=[],[],[],[]
bpy.ops.wm.read_factory_settings(use_empty=True)
def material(nome):
    m=bpy.data.materials.new(nome); m.use_nodes=True; nt=m.node_tree; p=next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED')
    if nome=='M_Espada_Aco': p.inputs['Base Color'].default_value=(.74,.77,.83,1); p.inputs['Metallic'].default_value=.95; p.inputs['Roughness'].default_value=.22; return m
    im={}
    for k,fim in(('Cor',''),('N','_N'),('ORM','_ARM')): n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(f'{T}/T_Espada_Boris{fim}.png',check_existing=True); n.image.colorspace_settings.name='sRGB' if k=='Cor' else 'Non-Color'; im[k]=n
    nt.links.new(im['Cor'].outputs[0],p.inputs['Base Color']); s=nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(im['ORM'].outputs[0],s.inputs[0]); nt.links.new(s.outputs[1],p.inputs['Roughness']); nt.links.new(s.outputs[2],p.inputs['Metallic'])
    x=nt.nodes.new('ShaderNodeSeparateColor'); i=nt.nodes.new('ShaderNodeInvert'); j=nt.nodes.new('ShaderNodeCombineColor'); b=nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(im['N'].outputs[0],x.inputs[0]); nt.links.new(x.outputs[1],i.inputs[1]); nt.links.new(x.outputs[0],j.inputs[0]); nt.links.new(i.outputs[0],j.inputs[1]); nt.links.new(x.outputs[2],j.inputs[2]); nt.links.new(j.outputs[0],b.inputs[1]); nt.links.new(b.outputs[0],p.inputs['Normal']); return m
MAT=[material(k) for k in mats]
grava('SM_Espada',30)
# ---- bainha: boca e ponta de prata, e a corda enrolada onde ela se prende ao cinto
corpo(BAINHA,zs_de(BAINHA,70)); r,s=BAINHA['rx'],BAINHA['ry']
cinta(.1150,.1345,BAINHA,'prata',.0014,.0009); cinta(.1355,.1375,BAINHA,'escuro',.0009,.0004)
for k in range(6): z=.2420+k*.0052; anel([(z-.0026,r-.0002,s-.0002),(z-.0019,r+.0011,s+.0011),(z,r+.0017,s+.0017),(z+.0019,r+.0011,s+.0011),(z+.0026,r-.0002,s-.0002)],'corda')
cinta(.2350,.2385,BAINHA,'prata',.0014,.0006); cinta(.2715,.2750,BAINHA,'prata',.0014,.0006)
cinta(.8360,.8380,BAINHA,'escuro',.0009,.0004); anel([(.8395,r-.0004,s-.0004),(.8395,r+.0006,s+.0006),(.8405,r+.0014,s+.0014),(.8790,r+.0010,s+.0010),(.8835,r-.0014,s-.0014),(.8850,r-.0050,s-.0050)],'prata')
grava('SM_Bainha',34)
if os.environ.get('DK_FOTO'): exec(open(os.environ['DK_FOTO'],encoding='utf-8').read())

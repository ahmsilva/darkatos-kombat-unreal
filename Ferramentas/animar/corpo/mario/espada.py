# modela a espada e a bainha do Mario. Eixos do glTF, como nas do Boris: a lâmina sai do cabo para +Z e o gume olha para +Y; a origem é o meio do cabo
# blender -b --factory-startup -P espada.py -- pasta_da_textura pasta_de_saida
import bpy,sys,math,numpy as np
T,sai=sys.argv[-2:]; L,A=4096.,1024.; uv=lambda x,y:(x/L,1-y/A) # em pontos da textura
sori=lambda z:.011*math.sin(math.pi*min(1.,max(0.,(z-.115)/.745))) # a curva da katana: o meio avança para o gume e a ponta volta à linha
V=[];F=[];UV=[];M=[]; mats=['M_Espada_Mario','M_Espada_Aco']
def face(vs,us,m=0): F.append(vs); UV.append(us); M.append(m)
def ponto(*p): V.append(p); return len(V)-1
def tubo(aneis,uvs,m=0,tampa0=None,tampa1=None):
    """aneis: listas de pontos com o mesmo número; uvs: o mesmo, com uma coluna a mais"""
    ids=[[ponto(*p) for p in a] for a in aneis]; n=len(ids[0])
    for i in range(len(ids)-1):
        for k in range(n): k2=(k+1)%n; face([ids[i][k],ids[i][k2],ids[i+1][k2],ids[i+1][k]],[uvs[i][k],uvs[i][k+1],uvs[i+1][k+1],uvs[i+1][k]],m)
    for q,t,r in((ids[0],tampa0,True),(ids[-1],tampa1,False)):
        if t: q=q[::-1] if r else q; face(q,[t]*n,m)
oval=lambda rx,ry,z,n=28,cy=0,e=2.0:[(rx*np.sign(math.cos(a))*abs(math.cos(a))**(2/e),cy+ry*np.sign(math.sin(a))*abs(math.sin(a))**(2/e),z) for a in(2*math.pi*k/n for k in range(n))]
CHAPA=lambda k:(uv(1400+k*250+122,904)); LARANJA,PRETO,AMARELO,OURO=(CHAPA(k) for k in range(4))
def chapado(k,p,esc=2600): return uv(1400+k*250+122+p[0]*esc%110,904+p[1]*esc%110)
def anel_uv(n,x,y0,h): return [uv(x,y0+h*(1-abs(1-2*k/n))) for k in range(n+1)] # meia volta, espelhada
# ---- cabo
zs=np.linspace(-.118,.098,30); tubo([oval(.0128-.0012*math.sin(math.pi*(z+.118)/.216),.0172-.0014*math.sin(math.pi*(z+.118)/.216),z,28,0,2.3) for z in zs],[anel_uv(28,20+(z+.118)*5535,790,228) for z in zs])
def peca(perfil,k,n=28,e=2.3): # peça de metal lisa: (z, rx, ry)
    an=[oval(rx,ry,z,n,0,e) for z,rx,ry in perfil]; tubo(an,[[chapado(k,(p[0]+p[2],p[1])) for p in a+[a[0]]] for a in an],0,CHAPA(k),CHAPA(k))
peca([(-.133,.0085,.0125),(-.1315,.0125,.0170),(-.128,.0143,.0189),(-.116,.0146,.0192),(-.1145,.0138,.0182)],0) # pomo laranja
peca([(-.1150,.0142,.0186),(-.1125,.0142,.0186)],3); peca([(.0960,.0136,.0182),(.0975,.0146,.0192),(.1085,.0146,.0192),(.1098,.0138,.0184)],0); peca([(.0935,.0140,.0186),(.0962,.0140,.0186)],3)
# ---- guarda: três chamas uma dentro da outra; laranja por fora, preta e amarela
def chama(R,giro=0.,n=6,pas=26):
    P=[]
    for k in range(n):
        a0=2*math.pi*k/n+giro; g=R*(1+.10*math.cos(2*(a0)))
        # contorno de uma língua: vão, barriga, ponta virada, volta côncava
        for t in np.linspace(0,1,pas,endpoint=False):
            if t<.62: u=t/.62; an=a0+(u**.85)*.80*2*math.pi/n+.10*math.sin(math.pi*u); r=g*(.66+.34*(math.sin(u*math.pi/2)**1.5)+.05*math.sin(math.pi*u))
            else: u=(t-.62)/.38; an=a0+(.80+.20*u-.07*math.sin(math.pi*u))*2*math.pi/n; r=g*(1-.34*(1-(1-u)**2.2))
            P.append((r*math.cos(an),r*math.sin(an)))
    return P
def placa(P,z0,z1,k,bis=.0008):
    n=len(P); an=[]
    for z,e in((z0,1-bis*28),(z0+bis,1),(z1-bis,1),(z1,1-bis*28)): an.append([(x*e,y*e,z) for x,y in P])
    ids=[[ponto(*p) for p in a] for a in an]; us=[chapado(k,p) for p in P]
    for i in range(3):
        for j in range(n): j2=(j+1)%n; face([ids[i][j],ids[i][j2],ids[i+1][j2],ids[i+1][j]],[us[j],us[j2],us[j2],us[j]])
    for q,z,fr in((ids[0],z0,False),(ids[3],z1,True)):
        c=ponto(0,0,z)
        for j in range(n): j2=(j+1)%n; face([q[j],q[j2],c] if fr else [q[j2],q[j],c],[us[j],us[j2],CHAPA(k)] if fr else [us[j2],us[j],CHAPA(k)])
placa(chama(.0475),.1102,.1168,0); placa(chama(.0385),.1094,.1176,1); placa(chama(.0225,.10),.1087,.1183,2)
# ---- colar da lâmina
peca([(.1180,.0050,.0172),(.1185,.0056,.0180),(.1390,.0048,.0174),(.1395,.0042,.0168)],3,20,3.2)
# ---- lâmina: gume, chanfro, crista e dorso; os dois lados têm o seu desenho
Z=np.r_[np.linspace(.136,.800,60),np.linspace(.805,.857,16)]; an=[];ua=[]
for z in Z:
    t=(z-.136)/.724; w=.0172-.0036*t; e=.0036-.0009*t; q=max(0.,(z-.800)/.058); g=w*(1-2*q**2.1) if q else w; g=max(g,-w+.0004); c=sori(z); d=-w; r=g+(d-g)*.60; f=(1-.55*q**2)
    P=[(0,g+c,z),(-e*.62*f,g+(r-g)*.55+c,z),(-e*f,r+c,z),(-e*.55*f,d+c,z),(e*.55*f,d+c,z),(e*f,r+c,z),(e*.62*f,g+(r-g)*.55+c,z)]; an.append(P); x=(z-.136)/.724*4080+6; yy=lambda y:(w-(y-c))/(2*w)
    ua.append(([uv(x,4+200*yy(p[1])) for p in P[:4]],[uv(x,212+200*yy(P[k][1])) for k in(4,5,6,0)]))
ids=[[ponto(*p) for p in a] for a in an]
for i in range(len(Z)-1):
    for k in range(3): face([ids[i][k],ids[i][k+1],ids[i+1][k+1],ids[i+1][k]],[ua[i][0][k],ua[i][0][k+1],ua[i+1][0][k+1],ua[i+1][0][k]],1)
    face([ids[i][3],ids[i][4],ids[i+1][4],ids[i+1][3]],[ua[i][0][3],ua[i][0][3],ua[i+1][0][3],ua[i+1][0][3]],1)
    for k,a in enumerate((4,5,6)): b=(a+1)%7; face([ids[i][a],ids[i][b],ids[i+1][b],ids[i+1][a]],[ua[i][1][k],ua[i][1][k+1],ua[i+1][1][k+1],ua[i+1][1][k]],1)
face(ids[-1][::1],[ua[-1][0][0]]*7,1); face(ids[0][::-1],[ua[0][0][0]]*7,1)
def grava(nome,quebra):
    global V,F,UV,M
    me=bpy.data.meshes.new(nome); me.from_pydata(V,[],F); lu=me.uv_layers.new(name='UV'); lu.data.foreach_set('uv',np.array([c for u in UV for c in u],np.float32).ravel()); o=bpy.data.objects.new(nome,me); bpy.context.scene.collection.objects.link(o)
    usados=sorted(set(M)); [me.materials.append(MAT[k]) for k in usados]; me.polygons.foreach_set('material_index',[usados.index(k) for k in M]); me.update()
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(quebra)); 
    while len(o.modifiers): bpy.ops.object.modifier_apply(modifier=o.modifiers[0].name)
    bpy.ops.export_scene.gltf(filepath=sai+'/'+nome+'.glb',use_selection=True,export_yup=False,export_animations=False,export_tangents=False,export_image_format='NONE'); co=np.array([v.co[:] for v in me.vertices]); print('LOG',nome,len(me.polygons),co.min(0).round(3),co.max(0).round(3)); V,F,UV,M=[],[],[],[]
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.world=None
def material(nome):
    m=bpy.data.materials.new(nome); m.use_nodes=True; nt=m.node_tree; p=next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'); im={}
    for k,fim in(('Cor',''),('Normal','_N'),('ORM','_ARM')): n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(f'{T}/T_Espada_Mario{fim}.png',check_existing=True); n.image.colorspace_settings.name='sRGB' if k=='Cor' else 'Non-Color'; im[k]=n
    nt.links.new(im['Cor'].outputs[0],p.inputs['Base Color']); s=nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(im['ORM'].outputs[0],s.inputs[0]); nt.links.new(s.outputs[1],p.inputs['Roughness']); nt.links.new(s.outputs[2],p.inputs['Metallic']); return m
MAT=[material(k) for k in mats]
grava('SM_Espada',32)
# ---- bainha: da boca (.115) à ponta (.885), na mesma curva
n=36; zs=np.r_[.1160,.1172,np.linspace(.120,.872,56),.880,.8845]; an=[];ua=[]
for z in zs:
    f=1.; f=.93 if z<.1165 else f; f=math.sqrt(max(0.,1-((z-.872)/.0135)**2)) if z>.872 else f; g=1.07 if z<.171 or z>.830 else 1.; an.append(oval(.0142*f*g,.0252*f*g,z,n,sori(z),2.5)); ua.append([uv(8+(z-.115)/.770*4080,424+352*(1-abs(1-2*k/n))) for k in range(n+1)])
tubo(an,ua,0,PRETO,LARANJA)
for z in(.205,.232): a=[oval(.0168,.0278,z+q,n,sori(z),2.5) for q in(-.005,-.0035,.0035,.005)]; a[0]=oval(.0150,.0260,z-.005,n,sori(z),2.5); a[3]=oval(.0150,.0260,z+.005,n,sori(z),2.5); tubo(a,[[chapado(0,(p[0],p[1])) for p in b+[b[0]]] for b in a],0,LARANJA,LARANJA) # os dois anéis do cordão
grava('SM_Bainha',40)

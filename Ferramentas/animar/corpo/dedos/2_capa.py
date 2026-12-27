# tira do corpo a capa que veio modelada junto, porque o pano é do jogo. No Dedos ela é só um pedaço e vai fora; no Soberano ela é inteira e vira uma malha à parte, em <pasta>/capa
import bpy,bmesh,sys,os,heapq,json,struct,numpy as np
from collections import deque
from mathutils import Vector as V
from mathutils.kdtree import KDTree
S=sys.argv[-1]; REI=os.environ.get('DK_QUEM')=='Soberano'; ZC=1.305 if REI else 1.45
bpy.ops.wm.open_mainfile(filepath=S+'/m450.blend'); o=bpy.data.objects['b']; m=o.data; b=bmesh.new(); b.from_mesh(m)
def corta(z):
    g=[f for f in b.faces if min(v.co.z for v in f.verts)<z<max(v.co.z for v in f.verts)]; es={e for f in g for e in f.edges}; vs={v for f in g for v in f.verts}
    bmesh.ops.bisect_plane(b,geom=g+list(es)+list(vs),dist=1e-6,plane_co=V((0,0,z)),plane_no=V((0,0,1))); bmesh.ops.triangulate(b,faces=[f for f in b.faces if len(f.verts)>3])
corta(ZC)
b.normal_update(); alto=lambda f:sum(v.co.z for v in f.verts)/3
def enche(sementes,ok):
    s=set(sementes); q=list(s)
    while q:
        for e in q.pop().edges:
            for g in e.link_faces:
                if g not in s and ok(g): s.add(g); q.append(g)
    return s
if REI:
    # no original a capa encosta nas botas e nas costas e lá as duas viram uma pele só: o menor corte entre o que é capa com certeza e o que é corpo com certeza separa as duas
    vs=[v for v in b.verts if v.co.z<ZC+1e-6]; iv={v:i for i,v in enumerate(vs)}; n=len(vs); viz=[[] for _ in vs]
    for e in b.edges:
        i,j=(iv.get(v) for v in e.verts)
        if i is not None and j is not None: viz[i].append([j,1,len(viz[j])]); viz[j].append([i,1,len(viz[i])-1])
    c=[tuple(v.co) for v in vs]; pano=[i for i,(x,y,z) in enumerate(c) if (z<1.1 and y>.145) or (abs(x)>.31 and y>.03 and z<.7) or (z>1.1 and y>.146)]; gente=[y<0 and (abs(x)<.24 or y<-.03 or z>.75) for x,y,z in c]; cortes=0
    while True: # de cada vez: a distância de todos até o pano e, por ela, todos os caminhos que ainda cabem
        niv=[-1]*n; q=deque(pano); achou=False
        for i in pano: niv[i]=0
        while q:
            i=q.popleft()
            if gente[i]: achou=True; continue
            for j,k,_ in viz[i]:
                if k>0 and niv[j]<0: niv[j]=niv[i]+1; q.append(j)
        if not achou: break
        prox=[0]*n
        for s0 in pano:
            while True:
                cam=[]; i=s0
                while not gente[i]:
                    L=viz[i]
                    while prox[i]<len(L) and not (L[prox[i]][1]>0 and niv[L[prox[i]][0]]==niv[i]+1): prox[i]+=1
                    if prox[i]<len(L): cam.append((i,prox[i])); i=L[prox[i]][0]
                    elif cam: i,_=cam.pop(); prox[i]+=1
                    else: break
                if not cam: break
                cortes+=1
                for i,k in cam: L=viz[i][k]; L[1]-=1; viz[L[0]][L[2]][1]+=1
    e_pano={v for v,i in iv.items() if niv[i]>=0}; capa={f for f in b.faces if alto(f)<ZC and sum(v in e_pano for v in f.verts)>1}; print('LOG corte de',cortes,'arestas')
else: capa=enche([max((f for f in b.faces if 1.22<alto(f)<1.4),key=lambda f:f.calc_center_median().y)],lambda g:alto(g)<ZC)
p=np.array([v.co[:] for f in capa for v in f.verts]); print('LOG capa',len(capa),'faces de',len(b.faces),'caixa',p.min(0).round(3),p.max(0).round(3))
def tapa(x,es):
    if es: r=bmesh.ops.holes_fill(x,edges=es,sides=0); bmesh.ops.triangulate(x,faces=r['faces'],quad_method='BEAUTY',ngon_method='BEAUTY'); print('LOG buracos tapados',len(r['faces']))
ss=lambda a,c,x:(lambda t:t*t*(3-2*t))(min(1,max(0,(x-a)/(c-a))))
def vermelho(faces): # quais destas faces são do pano vermelho, pela textura do original
    f=open(os.environ['DK_GLB'],'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n))
    def ac(i,c): a=G['accessors'][i]; f.seek(28+n+G['bufferViews'][a['bufferView']]['byteOffset']); return np.fromfile(f,'<f4',a['count']*c).reshape(-1,c)
    q=ac(0,3)*1.8; u=ac(3,2); q=np.stack([q[:,0],-q[:,2],q[:,1]],1); s=np.where((q[:,2]>ZC-.02)&(q[:,2]<1.58)&(q[:,1]>-.14)&(abs(q[:,0])<.3))[0]; k=KDTree(len(s))
    for i,j in enumerate(s): k.insert(q[j],i)
    k.balance(); im=bpy.data.images.load(S+'/tex/novo_cor.jpg'); L,A=im.size; px=np.empty(L*A*4,np.float32); im.pixels.foreach_get(px); px=px.reshape(A,L,4); r=set()
    for g in faces:
        w=u[s[k.find(g.calc_center_median())[1]]]; c=px[min(A-1,int((1-w[1]%1)*A)),min(L-1,int(w[0]%1*L))]
        if c[0]>2.2*c[2]: r.add(g)
    return r
if REI:
    # dali para cima a capa é uma folha só, por cima dos ombros até a gola: vira pano também, e o corpo embaixo dela afunda e é o traje
    meio=lambda f:f.calc_center_median(); bor=[g for f in capa for e in f.edges for g in e.link_faces if g not in capa and f.normal.y>.2 and g.normal.y>.1]
    verm=vermelho([g for g in b.faces if ZC<alto(g)<1.56 and meio(g).y>-.12 and abs(meio(g).x)<.28 and not (meio(g).y<-.055 and meio(g).z<1.452)]); folha=enche([g for g in bor if g in verm],lambda g:g in verm)
    for _ in range(14): # sombra e brilho da textura que não passaram por vermelho
        n={g for f in folha for e in f.edges for g in e.link_faces if g not in folha and g not in capa}; n={g for g in n if sum(h in folha for e in g.edges for h in e.link_faces)>=2}
        if not n: break
        folha|=n
    p=np.array([v.co[:] for f in folha for v in f.verts]); print('LOG folha',len(folha),'caixa',p.min(0).round(3),p.max(0).round(3))
    usa=list(capa)+list(folha); vs={v:i for i,v in enumerate({v for f in usa for v in f.verts})}; naFolha={v for f in folha for v in f.verts}
    co=[v.co+v.normal*.0015*(1 if v in naFolha else ss(1.26,ZC,v.co.z)) for v in vs]
    mm=bpy.data.meshes.new('b'); mm.from_pydata([c[:] for c in co],[],[[vs[v] for v in f.verts] for f in usa]); mm.update(); bc=bmesh.new(); bc.from_mesh(mm); tapa(bc,[e for e in bc.edges if len(e.link_faces)==1 and max(v.co.z for v in e.verts)<ZC-.0005]); bmesh.ops.recalc_face_normals(bc,faces=bc.faces); f=max(bc.faces,key=lambda f:f.calc_center_median().y)
    if f.normal.y<0: bmesh.ops.reverse_faces(bc,faces=bc.faces)
    bc.to_mesh(mm); bc.free(); print('LOG capa pronta',len(mm.polygons))
    # o corpo embaixo: distância até a beirada do manto, andando por ele
    miolo=lambda p:p.y>.05 and abs(p.x)<.215 and p.z<1.46+5*min(abs(p.x),.12)**2 # no meio das costas não há beirada, só abas internas coladas
    D={v:0. for v in naFolha if not miolo(v.co) and any(g not in folha and g not in capa for g in v.link_faces)}; q=[(0.,i,v) for i,v in enumerate(D)]; k=len(q)
    while q:
        d,_,v=heapq.heappop(q)
        if d>D[v]: continue
        for e in v.link_edges:
            w=e.other_vert(v); n=d+e.calc_length()
            if w in naFolha and n<D.get(w,9): D[w]=n; k+=1; heapq.heappush(q,(n,k,w))
    onde=lambda V_:{tuple(v.co) for v in V_}; sob,manto=onde(v for v in naFolha if D.get(v,9)>.003),onde(naFolha) # pelo lugar: as operações do bmesh trocam os pontos por dentro
bmesh.ops.delete(b,geom=list(capa),context='FACES'); bei=[e for e in b.edges if len(e.link_faces)==1]; anel=[e for e in bei if min(v.co.z for v in e.verts)>ZC-1e-5]; print('LOG beirada',len(bei),'no corte',len(anel))
r=bmesh.ops.triangle_fill(b,use_beauty=True,use_dissolve=False,edges=anel,normal=V((0,0,-1)))
if REI: fundo=onde(v for f in r['geom'] if isinstance(f,bmesh.types.BMFace) for v in f.verts)
novos=set()
def lisa(livres,voltas): # a pele mais lisa que emenda com a de fora, por gradiente conjugado
    s_=set(livres); perto=set(livres)
    for _ in range(3): perto|={e.other_vert(v) for v in list(perto) for e in v.link_edges}
    L=list(perto); I={v:i for i,v in enumerate(L)}; n=len(L); X=np.array([v.co[:] for v in L]); s=np.array([v in s_ for v in L]); de=[]; pa=[]; inteiro=np.zeros(n,bool)
    for v in L:
        z=[e.other_vert(v) for e in v.link_edges]
        if all(w in I for w in z): inteiro[I[v]]=True; de+=[I[v]]*len(z); pa+=[I[w] for w in z]
    g=np.maximum(np.bincount(de,minlength=n),1); de,pa=np.array(de),np.array(pa); soma=lambda i,j,x:np.stack([np.bincount(i,x[j,k],n) for k in range(3)],1)
    reta=lambda x:x*inteiro[:,None]-soma(de,pa,x)/g[:,None]; volta_=lambda y:y*inteiro[:,None]-soma(pa,de,y/g[:,None]); f=lambda x:volta_(reta(x))*s[:,None]
    x=X.copy(); r=-f(x); d=r.copy(); rr=(r*r).sum(0)
    for _ in range(voltas):
        q=f(d); k=rr/np.maximum((d*q).sum(0),1e-30); x+=d*k; r-=q*k; era=rr; rr=(r*r).sum(0)
        if rr.max()<1e-16: break
        d=r+d*(rr/np.maximum(era,1e-30))
    for i in np.where(s)[0]: L[i].co=V(x[i])
def costas(): # embaixo do manto: a curva das costas de verdade, que aparecem do corte para baixo, até a gola e os ombros
    livres={v for v in b.verts if tuple(v.co) in sob or tuple(v.co) in novos}; perto={v for v in b.verts if tuple(v.co) in fundo or tuple(v.co) in novos}
    for _ in range(7): perto|={e.other_vert(v) for v in list(perto) for e in v.link_edges if e.other_vert(v).co.y>-.02}
    livres|={v for v in perto if tuple(v.co) not in manto}; lisa(livres,14000)
    # no meio, onde há abas coladas, uma curva só: y pela largura e pela altura, tirada da pele boa em volta
    teto=lambda p:1.46+5*min(abs(p.x),.12)**2; dentro=lambda p:p.y>.04 and abs(p.x)<.215 and 1.25<p.z<teto(p); b.normal_update()
    P=np.array([v.co[:] for v in b.verts if v.co.y>.05 and abs(v.co.x)<.235 and 1.16<v.co.z<1.50 and v.normal.y>.35 and (not dentro(v.co) or (v.co.z<1.275 and v not in livres))])
    B_=lambda x,z:np.stack([(x/.2)**i*((z-1.33)/.15)**j for i in range(5) for j in range(4) if i+j<6],-1); A=B_(P[:,0],P[:,2]); w=np.ones(len(P))
    for _ in range(12): cf=np.linalg.solve((A*w[:,None]).T@A+np.eye(A.shape[1])*.5,(A*w[:,None]).T@P[:,1]); e=P[:,1]-A@cf; w=1/(1+(e/.006)**2)
    M=[v for v in b.verts if dentro(v.co)]; antes=max(v.co.y for v in M)
    for v in M: q=v.co; k=ss(.215,.175,abs(q.x))*ss(teto(q),teto(q)-.035,q.z)*ss(1.25,1.285,q.z); q.y+=(float(B_(q.x,q.z)@cf)-q.y)*k
    livres|=set(M); print('LOG curva das costas',len(P),'erro',np.abs(e).mean().round(4),'fundo antes',round(antes,3),'depois',round(max(v.co.y for v in M),3)); X=np.array([v.co[:] for v in livres]); np.save(S+'/manto.npy',X); print('LOG costas com',len(livres),'pontos, caixa',X.min(0).round(3),X.max(0).round(3))
def remenda(): # as botas, onde a capa encostava: tira a rebarba, fecha e curva o remendo como a pele em volta
    D={v:0. for e in b.edges if len(e.link_faces)==1 for v in e.verts}; q=[(0.,i,v) for i,v in enumerate(D)]; k=len(q)
    while q: # tudo a menos de 2,2 cm do furo, andando pela pele
        d,_,v=heapq.heappop(q)
        for e in v.link_edges:
            w=e.other_vert(v); n=d+e.calc_length()
            if n<.022 and n<D.get(w,9): D[w]=n; k+=1; heapq.heappush(q,(n,k,w))
    bmesh.ops.delete(b,geom=list(D),context='VERTS')
    for volta in range(60): # só contornos simples
        bei={e for e in b.edges if len(e.link_faces)==1}; mau=[v for v in {v for e in bei for v in e.verts} if sum(e in bei for e in v.link_edges)!=2]
        if not mau: break
        bmesh.ops.delete(b,geom=mau,context='VERTS')
    vis=set(); ped=[] # migalhas soltas
    for f in b.faces:
        if f not in vis: q=enche([f],lambda g:True); vis|=q; ped.append(q)
    ped.sort(key=len); print('LOG pedaços',[len(q) for q in ped][-6:]); bmesh.ops.delete(b,geom=[f for q in ped[:-1] for f in q],context='FACES'); bmesh.ops.delete(b,geom=[v for v in b.verts if not v.link_faces],context='VERTS')
    bei=[e for e in b.edges if len(e.link_faces)==1]
    if not bei: return
    velhos={tuple(v.co) for v in b.verts}; novo=lambda v:tuple(v.co) not in velhos; F=[]; resta=set(bei)
    while resta: # cada contorno vira uma face só, repartida depois
        e=resta.pop(); c=[e.verts[0],e.verts[1]]
        while (e:=next((x for x in c[-1].link_edges if x in resta),None)): resta.discard(e); w=e.other_vert(c[-1]); c.append(w)
        if c[-1]==c[0]: c.pop()
        F.append(b.faces.new(c)); F[-1].normal_update(); print('LOG remendo de',len(c),'lados')
    F=list(bmesh.ops.triangulate(b,faces=F)['faces'])
    for _ in range(7): # reparte o remendo em triângulos pequenos
        F={f for f in F if f.is_valid}; longas=[e for e in {e for f in F for e in f.edges} if all(g in F for g in e.link_faces) and e.calc_length()>.007]
        if not longas: break
        r=bmesh.ops.subdivide_edges(b,edges=longas,cuts=1); F|={f for v in r['geom_inner'] if isinstance(v,bmesh.types.BMVert) for f in v.link_faces}; F={f for f in F if f.is_valid}
        F=({f for f in F if len(f.verts)==3}|set(bmesh.ops.triangulate(b,faces=[f for f in F if len(f.verts)>3])['faces'])); bmesh.ops.beautify_fill(b,faces=list(F),edges=[e for e in {e for f in F for e in f.edges} if all(g in F for g in e.link_faces)])
        F={f for v in {v for f in F if f.is_valid for v in f.verts} for f in v.link_faces if f in F or any(novo(w) for w in f.verts)}
    livres=[v for v in b.verts if novo(v)]; assert len(livres)<30000,len(livres); lisa(livres,4000)
    novos.update(tuple(v.co) for v in livres if v.co.z>1.15)
    print('LOG remendo com',len(livres),'pontos')
if REI: remenda(); costas()
bmesh.ops.recalc_face_normals(b,faces=b.faces); print('LOG aberto',sum(len(e.link_faces)==1 for e in b.edges))
b.to_mesh(m); b.free(); m.update(); print('LOG corpo',len(m.polygons)); bpy.ops.wm.save_as_mainfile(filepath=S+'/m450b.blend')
if REI:
    os.makedirs(S+'/capa/bake',exist_ok=True); o.data=mm; o.vertex_groups.clear(); bpy.ops.wm.save_as_mainfile(filepath=S+'/capa/m450b.blend')

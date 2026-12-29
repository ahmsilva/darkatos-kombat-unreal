# abre os olhos e a boca do Dedos no próprio modelo e cria as expressões. Usa só o numpy, com o python que vem no Blender:
#   python.exe 13_rosto.py SK_Dedos.glb saida.glb
#   python.exe 13_rosto.py SK_Soberano.glb SK_Dedos.glb saida.glb      a mesma cabeça; os fios nascem pela foto do Dedos
# O que entra: globo do olho, pálpebra com espessura, cílios, sobrancelha e bigode de fios, lábio por dentro, dentes, gengiva e língua. As expressões (EXPR) vão como formas do modelo e quem as mexe é ADKLutador::Expressao.
# Tudo em metros, no modelo parado: X para a esquerda dele, Y para trás, Z para cima. Os contornos (OLHO, vinco) foram medidos no modelo: se ele mudar, meça de novo.
import json,struct,sys,numpy as np
ENTRA=sys.argv[1]; SAI=sys.argv[-1]; rng=np.random.default_rng(7)
EXPR=['Abre','Dentes','Franze','Ergue','Pisca','Aperta','Sorri','Bico']
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); g2=lambda dx,dz,rx,rz:np.exp(-(dx/rx)**2-(dz/rz)**2); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
b=open(ENTRA,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=b[28+n:]
assert 'rosto' not in G['asset'].get('extras',{}),'este modelo já tem o rosto novo'
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(B,TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1).astype('<f4')
prims=G['meshes'][0]['primitives']; qual=next(i for i,p in enumerate(prims) if G['materials'][p['material']]['name'] in('M_Dedos','M_Rosto_Soberano')); at=prims[qual]['attributes']
D={k:ler(v).astype(float) for k,v in at.items()}; I=ler(prims[qual]['indices']).reshape(-1,3).astype(int)
D['POSITION'],D['NORMAL']=vira(D['POSITION']),vira(D['NORMAL']); NJ=len(G['skins'][0]['joints']); J,W=D.pop('JOINTS_0').astype(int),D.pop('WEIGHTS_0'); w_=np.zeros((len(J),NJ)); np.add.at(w_,(np.arange(len(J))[:,None],J),W); D['w']=w_
CABECA=[G['nodes'][i]['name'] for i in G['skins'][0]['joints']].index('Head')
ponta=D['POSITION'][abs(D['POSITION'][:,2]-1.612)<.012][:,1].min(); DY=ponta+.1258 if qual else 0.; NARIZ=ponta; D['POSITION'][:,1]-=DY # o Soberano leva a mesma cabeça mais à frente
print('LOG nariz em',round(ponta,4),'desloca',round(DY,4))
# ---- medidas
OLHO=[(-.0470,-.0184,1.6463,.0053,.0023),(.0194,.0476,1.6463,.0052,.0025)]; IRIS=[(-.0330,1.6480),(.0344,1.6480)] # cantos, altura dos cantos, quanto sobe e quanto desce a abertura
arco=lambda x,o:np.clip(1-((x-o[0])/(o[1]-o[0])*2-1)**2,0,None)**.72
alto=lambda x,o:o[2]+o[3]*arco(x,o); baixo=lambda x,o:o[2]-o[4]*arco(x,o)
LARGO=.0285; vinco=lambda x:1.5770-3.4*np.minimum(abs(x),.036)**2-2600*np.minimum(abs(x),.036)**4
P=D['POSITION']; D['PLANO']=np.stack([(P[:,0]+.11)/.22,(1.74-P[:,2])/.22],1); GLOBO=[]
for o,ir in zip(OLHO,IRIS): # o globo é uma calota lisa que segue a frente do olho do modelo
    m=(P[:,2]<alto(P[:,0],o)-.0008)&(P[:,2]>baixo(P[:,0],o)+.0008)&(P[:,1]<-.066); X=P[m]; dx,dz=X[:,0]-ir[0],X[:,2]-ir[1]
    A=np.c_[np.ones(len(X)),dx]; c=np.linalg.lstsq(A,X[:,1]-26*dx**2-34*dz**2,rcond=None)[0]; GLOBO.append((c[0]+.0004,np.clip(c[1],-.12,.12))); print('LOG globo',len(X),'pontos, frente',c.round(4),'sobra mm',(np.std(X[:,1]-26*dx**2-34*dz**2-A@c)*1000).round(2))
def globo(x,z,e): dx,dz=x-IRIS[e][0],z-IRIS[e][1]; return GLOBO[e][0]+GLOBO[e][1]*dx+26*dx**2+34*dz**2+.45*np.maximum(abs(dx)-.0115,0)
# ---- malha: partir arestas
def parte(corta): # corta(a,b) -> (quais arestas partem, onde); a mesma aresta dá o mesmo resultado dos dois lados da costura
    global I
    E=np.sort(np.concatenate([I[:,[0,1]],I[:,[1,2]],I[:,[2,0]]]),1); E,inv=np.unique(E,axis=0,return_inverse=True); inv=inv.ravel().reshape(3,-1).T; Pq=D['POSITION']
    s,t=corta(Pq[E[:,0]],Pq[E[:,1]]); idx=np.full(len(E),-1); n0=len(Pq); idx[s]=n0+np.arange(s.sum()); e,t=E[s],t[s][:,None]
    for k in D: D[k]=np.concatenate([D[k],D[k][e[:,0]]*(1-t)+D[k][e[:,1]]*t])
    m=idx[inv]; toca=(m>=0).any(1); novos=[]
    for (i,j,k),(p,q,r) in zip(I[toca],m[toca]):
        while not(p>=0 and (q>=0 or r<0)): i,j,k,p,q,r=j,k,i,q,r,p
        novos+=[(i,p,k),(p,j,k)] if q<0 else [(p,j,q),(i,p,q),(i,q,k)] if r<0 else [(i,p,r),(p,j,q),(r,q,k),(p,q,r)]
    I=np.concatenate([I[~toca],np.array(novos,int).reshape(-1,3)]); return s.sum()
def fina(a,b):
    c=(a+b)/2; L=np.linalg.norm(a-b,axis=1); lim=np.full(len(c),9.); f=c[:,1]<-.045
    for o,ir in zip(OLHO,IRIS): r=np.hypot((c[:,0]-ir[0])/.025,(c[:,2]-1.649)/.016); lim=np.where(f&(r<1),np.minimum(lim,.0013+.0017*r),lim)
    r=np.hypot(c[:,0]/.038,(c[:,2]-1.577)/.019); lim=np.where(f&(r<1),np.minimum(lim,.0013+.0018*r),lim); r=np.hypot(c[:,0]/.060,(c[:,2]-1.61)/.082); lim=np.where(f&(r<1),np.minimum(lim,.0054),lim); return L>lim,np.full(len(c),.5)
for _ in range(4): print('LOG arestas partidas',parte(fina))
frente=lambda p:p[:,1]<-.062
def zero(campo,onde):
    def f(a,b):
        x,y=campo(a),campo(b); s=((x<0)!=(y<0)); t=np.where(s,x/np.where(s,x-y,1),.5); t=np.clip(t,.03,.97); m=a*(1-t)[:,None]+b*t[:,None]; return s&onde(m)&frente(m),t
    return f
for e,o in enumerate(OLHO):
    c=lambda p,o=o:np.minimum(alto(p[:,0],o)-p[:,2],p[:,2]-baixo(p[:,0],o)); dentro=lambda p,o=o:(p[:,0]>o[0]-.004)&(p[:,0]<o[1]+.004)&(abs(p[:,2]-1.648)<.012)
    parte(zero(c,dentro)); q=D['POSITION'][I]; m=q.mean(1); I=I[~((c(m)>0)&(m[:,1]<-.055)&dentro(m))]
parte(zero(lambda p:p[:,2]-vinco(p[:,0]),lambda p:abs(p[:,0])<=LARGO+.0004))
# as pálpebras do modelo são um degrau: vira uma rampa, para existir uma pálpebra de verdade entre o olho e a sobrancelha
P=D['POSITION']; F_=frente(P)
for e,o in enumerate(OLHO):
    for borda,sinal,teto,rampa in((alto,1,.0085,2.0),(baixo,-1,.007,1.5)):
        x=np.clip(P[:,0],o[0],o[1]); fora=np.maximum(abs(P[:,0]-(o[0]+o[1])/2)-(o[1]-o[0])/2,0); d=(P[:,2]-borda(x,o))*sinal; m=F_&(d>-.0002)&(d<teto)&(fora<.004); y=globo(x,P[:,2],e)-.0017-rampa*np.maximum(d,0)-1.6*fora
        peso=(1-ss(.5,1,d/teto))*(1-ss(0,.004,fora)); P[m,1]+=((np.maximum(P[:,1],y)-P[:,1])*peso)[m]; perto=m&(d<.0012); P[perto,1]+=((np.minimum(P[:,1],y)-P[:,1])*peso)[perto]
# ---- lábio de cima e lábio de baixo se separam: o que está no vinco ganha uma cópia
P=D['POSITION']; no=abs(P[:,2]-vinco(P[:,0]))<1.5e-4; no&=(abs(P[:,0])<LARGO+.0004)&F_[:len(P)]; c=P[I].mean(1); desce=(c[:,2]<vinco(c[:,0]))&frente(c)&(abs(c[:,0])<LARGO+.004); troca=np.arange(len(P)); q=np.unique(I[desce][no[I[desce]]]); troca[q]=len(P)+np.arange(len(q))
for k in D: D[k]=np.concatenate([D[k],D[k][q]])
t=I[desce]; I[desce]=np.where(no[t],troca[t],t); LADO=np.where(D['POSITION'][:,2]>=vinco(D['POSITION'][:,0]),1,-1); LADO[no.nonzero()[0]]=1; LADO[len(P):]=-1
print('LOG vinco',int(no.sum()),'pontos')
# ---- as expressões: para cada ponto parado, quanto ele anda
QUEIXO=np.array([.012,1.598]) # o eixo da mandíbula, (y,z)
def mandibula(p,ang):
    y,z=p[:,1]-QUEIXO[0],p[:,2]-QUEIXO[1]; c,s=np.cos(ang),np.sin(ang); return np.stack([p[:,0]*0,y*c-z*s-y,y*s+z*c-z],1) # y é negativo na frente: s>0 desce
def move(p,lado,J_=None,palp=None): # lado: 1 acima do vinco, -1 abaixo; J_: peças de dentro, que andam só com a mandíbula
    x,y,z=p.T; ax,sx=abs(x),np.sign(x); r={k:np.zeros_like(p) for k in EXPR}; d=z-vinco(x); fr=1-ss(-.075,-.035,y)
    ab=np.sqrt(np.clip(1-(ax/LARGO)**2,0,1)) # quanto a boca abre em cada x
    if J_ is None:
        j=np.where(lado>0,.42*(1-ab)*(1-ss(0,.032,np.maximum(d,0))),1-(1-(.42+.58*ab))*(1-ss(0,.024,np.maximum(-d,0)))); j=np.where((ax>.055),j*(1-ss(.055,.085,ax)*.5),j)
        h=z-(1.560+.376*y); j=j*ss(-.050,-.006,h)*(1-ss(-.045,.020,y))*(1-ss(1.60,1.625,z))
    else: j=J_
    r['Abre']=mandibula(p,np.radians(15.)*j); r['Abre'][:,1]+=.0025*j # além de girar, a mandíbula anda um pouco para trás
    if J_ is not None: return r
    lab=np.exp(-(d/.011)**2)*fr; larg=np.clip(1-(ax/.040)**2,0,1); canto=g2(ax-.030,d,.013,.014)*fr; mac=g2(ax-.046,z-1.612,.018,.018)*fr
    cima,bx=lado>0,lado<0
    q=r['Dentes']; q[:,2]+=np.where(cima,.0062*lab*ab*(.55+.45*ss(.0,.014,ax)),-.0058*lab*ab); q[:,0]+=sx*.0042*canto; q[:,1]+=.0022*canto+.0012*lab*ab; q[:,2]+=.0024*canto+.0026*mac; q[:,1]-=.0014*mac; nz=g2(ax-.017,z-1.606,.008,.009)*fr; q[:,2]+=.0018*nz; q[:,0]+=sx*.0012*nz
    s1=g2(ax-.016,z-1.6625,.013,.010)*fr; s2=g2(ax-.042,z-1.6655,.017,.010)*fr; s3=g2(ax-.022,z-1.682,.030,.016)*fr
    q=r['Franze']; q[:,2]+=-.0050*s1-.0024*s2-.0012*s3; q[:,0]+=-sx*(.0034*s1*ss(.002,.010,ax)+.0014*s2); q[:,1]+=-.0014*s1
    q=r['Ergue']; q[:,2]+=.0062*s1+.0030*s2+.0030*s3; q[:,0]+=-sx*.0012*s1*ss(.002,.010,ax)
    q=r['Sorri']; q[:,2]+=.0052*canto+.0034*mac; q[:,0]+=sx*(.0046*canto+.0010*mac); q[:,1]+=.0024*canto-.0022*mac
    q=r['Bico']; q[:,0]+=-sx*.0075*np.minimum(ax/.026,1)*np.exp(-(d/.014)**2)*(1-ss(.034,.052,ax))*fr; q[:,1]+=-.0050*lab*larg; q[:,2]+=np.where(cima,.0016,-.0022)*lab*ab
    for e,o in enumerate(OLHO):
        xx=np.clip(x,o[0],o[1]); t_,b_=alto(xx,o),baixo(xx,o); ab_=t_-b_; m=(x>o[0]-.001)&(x<o[1]+.001)&(y<-.058); du=z-t_; dl=b_-z; u=np.where(m&(du>-.0004),1-ss(0,.0105,du),0.); l=np.where(m&(dl>-.0004)&(du<0),1-ss(0,.009,dl),0.)
        if palp is not None: u,l=(palp>0)*m*1.,(palp<0)*m*1.
        for nome,fu,fl in(('Pisca',.90,.12),('Aperta',.24,.26)): # a pálpebra escorrega por cima do globo
            dz=-ab_*fu*u+ab_*fl*l; r[nome][:,2]+=dz; r[nome][:,1]+=np.where(u+l>0,globo(xx,z+dz,e)-globo(xx,z,e),0)*np.maximum(u,l)
    q=r['Aperta']; q[:,2]+=.0022*mac+.0010*g2(ax-.036,z-1.632,.018,.010)*fr; r['Franze'][:,2]*=1; return r
# ---- peças novas
PECAS={}
def poe(mat,pos,tri,uv,desl,uv1=None,nor=None):
    d=PECAS.setdefault(mat,dict(p=[],i=[],u=[],v=[],n=[],m={k:[] for k in EXPR},t=0)); d['p'].append(pos); d['i'].append(np.asarray(tri,int)+d['t']); d['u'].append(uv); d['v'].append(np.zeros_like(uv) if uv1 is None else uv1); d['n'].append(np.full((len(pos),3),np.nan) if nor is None else nor); d['t']+=len(pos)
    for k in EXPR: d['m'][k].append(desl[k])
def grade(a,b,vira=False): # triângulos de uma grade de a linhas por b colunas
    i=np.arange(a*b).reshape(a,b); q=np.stack([i[:-1,:-1],i[:-1,1:],i[1:,1:],i[1:,:-1]],-1).reshape(-1,4); t=np.concatenate([q[:,[0,1,2]],q[:,[0,2,3]]]); return t[:,::-1] if vira else t
nada=lambda n:{k:np.zeros((n,3)) for k in EXPR}
plano=lambda x,z:np.stack([(x+.11)/.22,(1.74-z)/.22],1)
def junta(pos,tri,copia,le,lado): # le: o ponto do desenho do rosto que pinta cada um # mais pontos na pele, copiando de quem está perto tudo o que não é lugar
    global I
    n0=len(D['POSITION']); 
    for k in D: D[k]=np.concatenate([D[k],pos if k=='POSITION' else le if k=='PLANO' else D[k][copia]])
    I=np.concatenate([I,np.asarray(tri,int)+n0]); return n0
base=len(D['POSITION']); EXTRA=[] # (de, até, deslocamentos)
def perto(xz,quem): q=D['POSITION'][quem]; return quem[np.argmin((q[None,:,0]-xz[:,None,0])**2+(q[None,:,2]-xz[:,None,1])**2,1)]
pele0=np.where(frente(D['POSITION']))[0]; ONDE=D['POSITION'].copy()
def beira(sel): # os pontos de uma borda, um por x, em ordem
    i=np.where(sel)[0]; o=i[np.argsort(ONDE[i,0])]; x=ONDE[o,0]; return o[np.r_[True,np.diff(x)>2e-5]]
usa=np.zeros(len(ONDE),bool); usa[np.unique(I)]=True
# pálpebras com espessura, cílios e globo
for e,o in enumerate(OLHO):
    xs=np.linspace(o[0]+.0002,o[1]-.0002,33)
    for borda,sinal in((alto,1),(baixo,-1)):
        b_=beira(usa&(abs(ONDE[:,2]-borda(ONDE[:,0],o))<2e-4)&(ONDE[:,0]>o[0])&(ONDE[:,0]<o[1])&(ONDE[:,1]<-.055)); z=borda(xs,o); yb=np.interp(xs,ONDE[b_,0],ONDE[b_,1]); yg=globo(xs,z,e)
        L=[np.stack([xs,yb*(1-k)+(yg+.0012)*k-.00025*np.sin(np.pi*k),z+sinal*(-.0001+.0009*k*k)],1) for k in(0,.33,.67,1)]; pos=np.concatenate(L); cp=perto(np.stack([xs,z+sinal*.0016],1),pele0); n0=junta(pos,grade(4,33,sinal<0),np.tile(cp,4),np.tile(plano(xs,z+sinal*.0004),(4,1)),0)
        borda0=np.tile(L[0],(4,1)); EXTRA.append((n0,move(borda0,np.ones(len(pos)),palp=np.full(len(pos),float(sinal)))))
        # cílios (2 segmentos por fio: mesma curva em close-up, menos vértices sob morph)
        nc=72 if sinal>0 else 40; x=np.sort(rng.uniform(o[0]+.0012,o[1]-.0014,nc)); r0=np.stack([x,np.interp(x,xs,yb)+.0003,borda(x,o)],1); fora=(x-(o[0]+o[1])/2)/(o[1]-o[0])*2; comp=(.0062 if sinal>0 else .0036)*rng.uniform(.7,1.1,nc)*(.65+.35*np.sqrt(np.clip(1-fora**2,0,1))+.12*fora*np.sign(o[0]))
        rumo=un(np.stack([fora*.55+rng.normal(0,.12,nc),-np.ones(nc),sinal*np.full(nc,.10 if sinal>0 else .35)],1)); sobe=np.array([0,0,1.])*sinal; k=np.array([0.,.5,1.]); eixo=r0[:,None]+rumo[:,None]*(comp[:,None]*k)[...,None]+sobe*((comp[:,None]*.55*k**2.2)[...,None]); lg=np.array([1.,.7,.08])*.00014
        lat=un(np.cross(rumo,sobe)); v=np.concatenate([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],1).reshape(-1,3); f=np.concatenate([np.array([[a,a+1,a+4],[a,a+4,a+3]]) for a in range(2)]); tri=(f[None]+np.arange(nc)[:,None,None]*6).reshape(-1,3)
        m=move(np.repeat(r0,6,0),np.ones(nc*6),palp=np.full(nc*6,float(sinal))); des={kk:m[kk].copy() for kk in EXPR}
        rel=v-np.repeat(r0,6,0)
        for nome,ang in(('Pisca',52 if sinal>0 else 4),('Aperta',12 if sinal>0 else -6)): a=np.radians(ang); des[nome]+=np.stack([rel[:,0]*0,rel[:,1]*np.cos(a)-rel[:,2]*np.sin(a)-rel[:,1],rel[:,1]*np.sin(a)+rel[:,2]*np.cos(a)-rel[:,2]],1)
        poe('M_Pelo',v,tri,np.stack([np.repeat(rng.random(nc),6),np.tile(k,2*nc)],1),des,np.zeros((nc*6,2)),np.repeat(un(np.array([[0,-1,.35]])),nc*6,0))
    gx,gz=np.meshgrid(np.linspace(o[0]-.004,o[1]+.004,19),np.linspace(o[2]-o[4]-.005,o[2]+o[3]+.004,13)); x,z=gx.ravel(),gz.ravel(); y=globo(x,z,e); nn=un(np.stack([GLOBO[e][1]+52*(x-IRIS[e][0]),-np.ones(len(x)),68*(z-IRIS[e][1])],1)); xx=np.clip(x,o[0],o[1])
    poe('M_Olho',np.stack([x,y,z],1),grade(13,19),np.stack([(x-IRIS[e][0])/.0058,(z-IRIS[e][1])/.0058],1),nada(len(x)),np.stack([(alto(xx,o)-z)*100,(z-baixo(xx,o))*100],1),nn)
# o lábio dobra para dentro e a boca tem fundo
xs=np.linspace(-LARGO-.0002,LARGO+.0002,37); fim={}
for lado in(1,-1):
    b_=beira(usa&(abs(ONDE[:,2]-vinco(ONDE[:,0]))<1.6e-4)&(abs(ONDE[:,0])<LARGO)&(LADO[:len(ONDE)]==lado)&(ONDE[:,1]<-.06)); yb=np.interp(xs,ONDE[b_,0],ONDE[b_,1]); z=vinco(xs); cheio=np.sqrt(np.clip(1-(xs/LARGO)**2,0,1))
    L=[np.stack([xs*(1-.02*k),yb+dy*(.35+.65*cheio),z+lado*dz*cheio],1) for k,(dy,dz) in enumerate(((0,0),(.0020,.0005),(.0046,.0024),(.0062,.0095)))]; pos=np.concatenate(L); cp=perto(np.stack([xs*.93,z+lado*.0032*cheio],1),pele0[LADO[pele0]==lado]); n0=junta(pos,grade(4,37,lado<0),np.tile(cp,4),np.concatenate([plano(xs*.985,z+lado*(.0013+.0018*k/3)*cheio) for k in range(4)]),lado)
    EXTRA.append((n0,move(np.tile(L[0],(4,1)),np.full(len(pos),lado)))); fim[lado]=(L[-1],np.tile(L[0],(1,1)))
    forro=pos+np.array([0,.0004,lado*.0003]); poe('M_Boca',forro,grade(4,37,lado<0),np.stack([np.zeros(len(forro)),np.full(len(forro),.12)],1),move(np.tile(L[0],(4,1)),np.full(len(pos),lado))) # a pele só se desenha de um lado: sem este forro via-se o cenário pelo canto da boca
fundo=[]; jj=[]
for lado,ks in((1,(0,1,2)),(-1,(2,1,0))):
    a=fim[lado][0]
    for k in ks: s=(0,.45,1)[k]; fundo.append(np.stack([a[:,0]*(1+.10*np.sin(np.pi*s)),a[:,1]*(1-s)+(-.050)*s,a[:,2]*(1-s)+(1.5745+(.0025+lado*.004)*cheio)*s+lado*.007*cheio*np.sin(np.pi*s)],1)); jj.append(.42+.58*cheio if lado<0 else .42*(1-cheio))
pos=np.concatenate(fundo); m=move(pos,np.ones(len(pos)),J_=np.concatenate(jj)); 
for lado,k in((1,0),(-1,5)): mm=move(fim[lado][1],np.full(37,lado)); [m[q].__setitem__(slice(k*37,k*37+37),mm[q]) for q in EXPR]
poe('M_Boca',pos,grade(6,37,True),np.stack([np.zeros(len(pos)),np.clip((pos[:,1]+.100)/.05,0,1)],1),m)
arcada=lambda x,y0:np.stack([x,y0+36*x**2],1); LARG=[.0086,.0068,.0076,.0070,.0068,.0098]
def dentes(cima):
    lado,y0=(1,-.0985) if cima else(-1,-.0968); zb=1.5757 if cima else 1.5752; t=np.linspace(0,.031,900); c=arcada(t,y0); S=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]; f=1 if cima else .78; jw=0. if cima else 1.
    for sg in(1,-1):
        s0=0
        for k,l in enumerate(LARG):
            l*=f; alt=(.0098,.0086,.0102,.0080,.0074,.0066)[k]*(1 if cima else .85); u,v=np.meshgrid(np.linspace(-1,1,5),np.linspace(0,1,4)); u,v=u.ravel(),v.ravel(); estreito=(.985-.10*v) if k!=2 else(.985-.10*v-.16*(1-v)**4); s=s0+l/2+u*l/2*estreito; x=np.interp(s,S,t); q=arcada(x,y0); tg=un(np.stack([np.ones(len(x)),72*x],1)); nx=np.stack([tg[:,1],-tg[:,0]],1)
            bojo=.0012*(1-abs(u)**3.2)*(1-.75*(1-v)**6)-.0018*(1-v)**9-.0006*abs(u)**8; q=q+nx*(bojo+rng.normal(0,.00005))[:,None]; pta=(.0007*abs(u)**4+(.0006 if k==1 else -.0007*(1-abs(u)) if k==2 else 0))*(1-v)**2; pos=np.stack([q[:,0]*sg,q[:,1],zb+lado*(pta+alt*v)],1); s0+=l
            poe('M_Boca',pos,grade(4,5,(sg>0)==cima),np.stack([np.ones(20),np.clip((pos[:,1]+.099)/.05,0,1)],1),move(pos,np.ones(20),J_=np.full(20,jw)),np.stack([v,np.full(20,rng.random())],1))
    x=np.linspace(-.029,.029,31); v=np.linspace(0,1,4); X,V=np.meshgrid(x,v); X,V=X.ravel(),V.ravel(); q=arcada(X,y0); q[:,1]-=.0010*np.sin(np.pi*np.clip(V*1.1+.12,0,1)); den=abs(np.sin(np.cumsum(np.ones(31))*.62)); alt=.0078 if cima else .0064; pos=np.stack([q[:,0],q[:,1],zb+lado*(alt+.0010*np.tile(den,4)*(1-V)+.010*V)],1)
    poe('M_Boca',pos,grade(4,31,not cima),np.stack([np.full(len(X),2.),np.clip((pos[:,1]+.099)/.05,0,1)],1),move(pos,np.ones(len(X)),J_=np.full(len(X),jw)))
dentes(True); dentes(False)
a,h=np.meshgrid(np.linspace(0,2*np.pi,17),np.linspace(0,np.pi/2,6)); a,h=a.ravel(),h.ravel(); pos=np.stack([.0165*np.cos(a)*np.sin(h),-.071+.0225*np.sin(a)*np.sin(h),1.5650+.0065*np.cos(h)-.0016*np.exp(-(np.cos(a)*np.sin(h)/.16)**2)*np.cos(h)],1)
poe('M_Boca',pos,grade(6,17),np.stack([np.full(len(a),3.),np.clip((pos[:,1]+.099)/.05,0,1)],1),move(pos,np.ones(len(a)),J_=np.ones(len(a))))
# ---- bigode e sobrancelha: os fios nascem onde a foto do modelo é escura
import zlib
def png(q):
    p=8; dad=b''; 
    while p<len(q):
        n,t=struct.unpack('>I4s',q[p:p+8]); 
        if t==b'IHDR': L,A,bits,cor=struct.unpack('>IIBB',q[p+8:p+18])
        if t==b'IDAT': dad+=q[p+8:p+8+n]
        p+=12+n
    c={2:3,6:4}[cor]; r=np.frombuffer(zlib.decompress(dad),np.uint8).reshape(A,1+L*c); s=np.zeros((A,L*c),np.uint8); ant=np.zeros(L*c,np.uint8)
    for y in range(A):
        f=r[y,0]; x=r[y,1:]
        if f==1: x=np.cumsum(x.reshape(L,c).astype(np.uint32),0).astype(np.uint8).ravel()
        elif f==2: x=x+ant
        elif f in(3,4):
            x=x.reshape(L,c).tolist(); up=ant.reshape(L,c).tolist(); e=[0]*c; ue=[0]*c; o=[]
            for i in range(L):
                n=[]
                for k in range(c):
                    aa,bb,cc=e[k],up[i][k],ue[k]
                    if f==3: pr=(aa+bb)>>1
                    else: pp=aa+bb-cc; pa,pb,pc=abs(pp-aa),abs(pp-bb),abs(pp-cc); pr=aa if pa<=pb and pa<=pc else bb if pb<=pc else cc
                    n.append((x[i][k]+pr)&255)
                o.append(n); e=n; ue=up[i]
            x=np.array(o,np.uint8).ravel()
        s[y]=x; ant=s[y]
    return s.reshape(A,L,c)[...,:3]
FOTO=sys.argv[2] if len(sys.argv)>3 else None
if FOTO and FOTO.endswith('.npy'): F=np.load(FOTO)
else:
    Gf,Bf=G,B
    if FOTO: b=open(FOTO,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; Gf=json.loads(b[20:20+n]); Bf=b[28+n:]
    v=Gf['bufferViews'][Gf['images'][0]['bufferView']]; F=png(Bf[v['byteOffset']:v['byteOffset']+v['byteLength']])
R=F.shape[0]; luz=lambda uv:(lambda q:(F[np.clip(q[:,1],0,R-1),np.clip(q[:,0],0,R-1)]/255.)@np.array([.3,.59,.11]))((uv*R).astype(int))
P=D['POSITION'][:base]; T0=I[(I<base).all(1)]; c=P[T0].mean(1); fn=np.cross(P[T0[:,1]]-P[T0[:,0]],P[T0[:,2]]-P[T0[:,0]]); area=np.linalg.norm(fn,axis=1)/2; fn=un(fn)
def fios(onde,densidade,escuro,comp,rumo,tipo,grosso,ergue):
    z=onde(c)&(c[:,1]<-.05)&(fn[:,1]<-.12); t=np.where(z)[0]; n=int(area[t].sum()*1e6*densidade); q=rng.choice(t,n,p=area[t]/area[t].sum()); u=rng.random((n,2)); u=np.where((u.sum(1)>1)[:,None],1-u,u); bw=np.c_[1-u.sum(1),u]; p=np.einsum('ni,nij->nj',bw,P[T0[q]]); uv=np.einsum('ni,nij->nj',bw,D['TEXCOORD_0'][T0[q]]); ok=onde(p)&(rng.random(n)<1-ss(escuro*.82,escuro*1.12,luz(uv))); p,no_=p[ok],fn[q[ok]]; n=len(p)
    r=rumo(p)+rng.normal(0,.16,(n,3)); r=un(r-no_*(r*no_).sum(1)[:,None]); L=comp(p)*rng.uniform(.65,1.12,n); k=np.array([0.,.5,1.]); cai=np.array([0,0,-1.])*(tipo>0)
    eixo=p[:,None]+r[:,None]*(L[:,None]*k)[...,None]+no_[:,None]*((L[:,None]*ergue*np.sin(k*2.2))[...,None]+.00015)+cai*((L[:,None]*.16*k**2)[...,None]); lat=un(np.cross(r,no_)); lg=np.array([1.,.80,.06])*grosso
    v=np.stack([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],2).reshape(-1,3); f=np.array([[0,1,3],[0,3,2],[2,3,5],[2,5,4]]); tri=(f[None]+np.arange(n)[:,None,None]*6).reshape(-1,3); raiz=np.repeat(p,6,0)
    poe('M_Pelo',v,tri,np.stack([np.repeat(rng.random(n),6),np.tile(np.repeat(k,2),n)],1),move(raiz,np.where(raiz[:,2]>=vinco(raiz[:,0]),1,-1)),np.stack([np.full(n*6,float(tipo)),np.zeros(n*6)],1),un(np.repeat(no_,6,0)+np.tile(np.array([-.45,.45]*3),n)[:,None]*np.repeat(lat,6,0))); print('LOG fios',n)
big=lambda p:(abs(p[:,0])<.047)&(p[:,2]>vinco(p[:,0])+.0035-.012*ss(.026,.036,abs(p[:,0])))&(p[:,2]<1.6005-.18*abs(p[:,0]))
fios(big,1.85,.40,lambda p:.0052+.0045*ss(.004,.030,abs(p[:,0])),lambda p:np.stack([np.sign(p[:,0])*(.25+1.0*ss(.002,.026,abs(p[:,0]))),p[:,0]*0,-1.0+.35*ss(.01,.03,abs(p[:,0]))],1),1,.00012,.16)
sob=lambda p:(abs(p[:,0])>.007)&(abs(p[:,0])<.062)&(p[:,2]>1.6555)&(p[:,2]<1.677)
fios(sob,1.25,.34,lambda p:.0056+.0016*ss(.012,.030,abs(p[:,0])),lambda p:np.stack([np.sign(p[:,0])*(.25+.9*ss(.010,.026,abs(p[:,0]))),p[:,0]*0,.95-1.25*ss(.012,.050,abs(p[:,0]))],1),0,.000105,.10)
# ---- o cabelo: o esculpido vira o fundo, alisado, e por cima vão as mechas (cabelo.py)
import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import cabelo
Tc=I[(I<base).all(1)]; fundo,CAB,MEXEU,FITAS=cabelo.faz(D['POSITION'][:base],Tc,luz(D['TEXCOORD_0'][:base]),np.random.default_rng(21)); D['POSITION'][:base]=fundo
# ---- formas da pele e as normais
limpa_m=lambda a:np.where(np.linalg.norm(a,axis=1,keepdims=True)<5e-5,0.,a) # corta caudas gaussianas abaixo de 0,05 mm: invisíveis e pesavam 2/3 dos deltas de morph
P=D['POSITION']; LADO=np.r_[LADO[:base],np.zeros(len(P)-base)]; des=move(P[:base],LADO[:base]); des={k:np.concatenate([v,np.zeros((len(P)-base,3))]) for k,v in des.items()}
for n0,m in EXTRA:
    for k in EXPR: des[k][n0:n0+len(m[k])]=m[k]
for k in EXPR: des[k]=limpa_m(des[k])
_,sol=np.unique(np.c_[np.round(P*2e5),LADO*(abs(P[:,2]-vinco(P[:,0]))<3e-4)*(abs(P[:,0])<LARGO+.001)*(P[:,1]<-.06),np.arange(len(P))>=base],axis=0,return_inverse=True); sol=sol.ravel()
# o Unreal junta num ponto só o que está no mesmo lugar, e aí o lábio de cima leva o de baixo: quem anda diferente começa 0,04 mm para o lado em que vai
_,mesmo=np.unique(np.round(P*2e5),axis=0,return_inverse=True); mesmo=mesmo.ravel(); anda=np.concatenate([des[k] for k in EXPR],1); media=np.zeros((mesmo.max()+1,anda.shape[1])); np.add.at(media,mesmo,anda); media/=np.bincount(mesmo)[:,None]; solta=np.linalg.norm(anda-media[mesmo],axis=1)>2e-5
AFASTA=np.zeros((len(P),3)); AFASTA[solta]=un(((anda-media[mesmo])[solta].reshape(-1,len(EXPR),3)*np.array([1,.83,.71,.62,.53,.44,.37,.31])[:,None]).sum(1)+1e-12)*4e-5; print('LOG descolados',int(solta.sum()))
def normais(p,tri,g):
    f=np.cross(p[tri[:,1]]-p[tri[:,0]],p[tri[:,2]]-p[tri[:,0]]); a=np.zeros((g.max()+1,3))
    for k in range(3): np.add.at(a,g[tri[:,k]],f)
    return un(a)[g]
n0=normais(P,I,sol); zona=np.zeros(len(P)); 
for o,ir in zip(OLHO,IRIS): zona=np.maximum(zona,(P[:,1]<-.05)*(1-ss(.75,1.05,np.hypot((P[:,0]-ir[0])/.021,(P[:,2]-1.649)/.013))))
zona[base:]=1; zona[:base][MEXEU]=1; D['NORMAL']=un(D['NORMAL']*(1-zona)[:,None]+n0*zona[:,None]) # onde a pálpebra mudou, a normal antiga não vale
dn={k:np.where(np.linalg.norm(des[k],axis=1,keepdims=True)>0,normais(P+des[k],I,sol)-n0,0.) for k in EXPR}
fc=un(np.stack([n0[:,0],n0[:,1],n0[:,2]*.6],1)); D['TEXCOORD_2'][:,1]=ss(.22,.55,-fc[:,1])*(P[:,1]<-.02)*ss(1.522,1.536,P[:,2]); D['TEXCOORD_2'][base:,1]=1; D['TEXCOORD_2'][:base,1][CAB]=-1 # -1: o fundo do cabelo; quanto o desenho do rosto, visto de frente, vale em cada ponto
# ---- grava
vistas=[]; dados=[]; tam=0; ACC=[]
def grava(x,tipo,comp=5126,alvo=34962,mm=False):
    global tam
    q=np.asarray(x).astype(TIPO[comp]).tobytes(); q+=b'\0'*(-len(q)%4); vistas.append({'buffer':0,'byteOffset':tam,'byteLength':len(q),**({'target':alvo} if alvo else {})}); dados.append(q); tam+=len(q); a={'bufferView':len(vistas)-1,'componentType':comp,'count':len(x),'type':tipo}
    if mm: a['min'],a['max']=np.asarray(x).astype('<f4').min(0).tolist(),np.asarray(x).astype('<f4').max(0).tolist()
    ACC.append(a); return len(ACC)-1
def velho(i): x=ler(i); a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; r=grava(x if x.shape[1]>1 else x[:,:1],a['type'],a['componentType'],v.get('target')); ACC[r].update({k:a[k] for k in('min','max') if k in a}); return r
def prim(p,n,u0,u1,u2,u3,w,tri,m,mn,mat):
    p=p+[0,DY,0]; j=np.argsort(-w,1)[:,:4]; q=np.take_along_axis(w,j,1); q=q/q.sum(1)[:,None]; j=np.where(q>0,j,0)
    z0=None
    if m is None: z0=grava(np.zeros((len(p),3)),'VEC3',mm=True)
    return {'attributes':{'POSITION':grava(volta(p),'VEC3',mm=True),'NORMAL':grava(volta(n),'VEC3'),'TEXCOORD_0':grava(u0,'VEC2'),'TEXCOORD_1':grava(u1,'VEC2'),'TEXCOORD_2':grava(u2,'VEC2'),'TEXCOORD_3':grava(u3,'VEC2'),'JOINTS_0':grava(j,'VEC4',5123),'WEIGHTS_0':grava(q,'VEC4')},'mode':4,'material':mat,'indices':grava(tri.reshape(-1,1),'SCALAR',5125,34963),'targets':[{'POSITION':z0,'NORMAL':z0} for _ in EXPR] if m is None else [{'POSITION':grava(volta(m[k]),'VEC3',mm=True),'NORMAL':grava(volta(mn[k]),'VEC3')} for k in EXPR]}
us=np.unique(I); mapa=np.full(len(P),-1); mapa[us]=np.arange(len(us)); nova=[]
for k,p in enumerate(prims):
    if k!=qual: # o corpo do Soberano: todas as peças precisam ter as mesmas formas, aqui paradas
        q={'attributes':{a:velho(i) for a,i in p['attributes'].items()},'mode':4,'material':p['material'],'indices':velho(p['indices'])}; z=np.zeros((G['accessors'][p['attributes']['POSITION']]['count'],3)); q['attributes']['TEXCOORD_3']=grava(z[:,:2],'VEC2'); i=grava(z,'VEC3',mm=True); q['targets']=[{'POSITION':i,'NORMAL':i} for _ in EXPR]; nova.append(q); continue
    nova.append(prim(P[us]+AFASTA[us],D['NORMAL'][us],D['TEXCOORD_0'][us],D['TEXCOORD_1'][us],D['TEXCOORD_2'][us],D['PLANO'][us],D['w'][us],mapa[I],{k_:v[us] for k_,v in des.items()},{k_:v[us] for k_,v in dn.items()},p['material']))
for mat in('M_Olho','M_Boca','M_Pelo'):
    d=PECAS[mat]; p=np.concatenate(d['p']); tri=np.concatenate(d['i']); m={k:limpa_m(np.concatenate(v)) for k,v in d['m'].items()}; gg=np.arange(len(p)); a=normais(p,tri,gg); n=np.concatenate(d['n']); dada=~np.isnan(n[:,0]); n=np.where(dada[:,None],n,a); w=np.zeros((len(p),NJ)); w[:,CABECA]=1; mn={k:np.where(np.linalg.norm(m[k],axis=1,keepdims=True)>0,(normais(p+m[k],tri,gg)-a)*(~dada)[:,None],0.) for k in EXPR}
    G['materials'].append({'name':mat+('_Soberano' if qual and mat=='M_Pelo' else ''),'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.5,.4,.35,1],'metallicFactor':0,'roughnessFactor':.5}}); nova.append(prim(p,n,np.concatenate(d['u']),np.concatenate(d['v']),np.zeros((len(p),2)),np.zeros((len(p),2)),w,tri,None if mat=='M_Olho' else m,None if mat=='M_Olho' else mn,len(G['materials'])-1)); print('LOG',mat,len(p),'pontos',len(tri),'triângulos')
# o cabelo não mexe com as expressões: todas as formas dele apontam para o mesmo zero
q=FITAS; m=len(q['p']); w=np.zeros((m,NJ)); w[:,CABECA]=1; G['materials'].append({'name':'M_Cabelo'+('_Soberano' if qual else ''),'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.05,.03,.02,1],'metallicFactor':0,'roughnessFactor':.5}})
cab=prim(q['p'],q['n'],q['u'],q['v'],np.zeros((m,2)),np.zeros((m,2)),w,q['i'],None,None,len(G['materials'])-1); nova.append(cab); print('LOG cabelo',m,'pontos',len(q['i']),'triângulos')
G['meshes'][0]['primitives']=nova; G['meshes'][0]['extras']={'targetNames':EXPR}; G['meshes'][0]['weights']=[0]*len(EXPR)
for s in G['skins']:
    if 'inverseBindMatrices' in s: s['inverseBindMatrices']=velho(s['inverseBindMatrices'])
ja={}
for a in G.get('animations',[]):
    for s in a['samplers']:
        for k in('input','output'):
            if s[k] not in ja: ja[s[k]]=velho(s[k])
            s[k]=ja[s[k]]
for im in G['images']: v=G['bufferViews'][im['bufferView']]; q=B[v['byteOffset']:v['byteOffset']+v['byteLength']]; im['bufferView']=len(vistas); q+=b'\0'*(-len(q)%4); vistas.append({'buffer':0,'byteOffset':tam,'byteLength':v['byteLength']}); dados.append(q); tam+=len(q)
G['accessors'],G['bufferViews']=ACC,vistas; G['buffers']=[{'byteLength':tam}]; G['asset'].setdefault('extras',{})['rosto']=1
j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(SAI,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+tam,len(j),0x4E4F534A)+j+struct.pack('<II',tam,0x4E4942)+b''.join(dados)); print('LOG pele',len(us),'pontos',len(I),'triângulos;',round((28+len(j)+tam)/1e6,1),'MB')

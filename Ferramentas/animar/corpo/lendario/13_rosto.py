# abre os olhos e a boca do Raff Lendário no próprio modelo e cria as expressões. Usa só o numpy, com o python que vem no Blender:
#   python.exe 13_rosto.py SK_Lendario.glb saida.glb [foto.npy]
# O que entra: globo do olho branco, que pulsa em verde (M_Olho_Lendario), pálpebra com espessura, cílios, sobrancelha, bigode e barba em fios (M_Pelo), lábio por dentro, dentes, gengiva e língua (M_Boca). O cabelo é o esculpido no modelo.
# As expressões (EXPR) vão como formas do modelo e quem as mexe é ADKLutador::Expressao. É o 13_rosto.py do Boris com as medidas do Raff, que estão em medidas.py.
# Tudo em metros, no modelo parado: X para a esquerda dele, Y para trás, Z para cima.
import json,struct,sys,os,zlib,numpy as np
ENTRA=sys.argv[1]; SAI=sys.argv[2]; FOTO=sys.argv[3] if len(sys.argv)>3 else None; rng=np.random.default_rng(43)
OLHO_MAT=os.environ.get('DK_OLHO','M_Olho_Lendario') # raff/13_rosto.py leva o rosto do Raff sem transformação às medidas do Lendário e usa este mesmo arquivo
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from medidas import *
EXPR=['Abre','Dentes','Franze','Ergue','Pisca','Aperta','Sorri','Bico']; CILIO=(('Pisca',52,4),('Aperta',12,-6)); FORMAS=None # quantos graus o cílio de cima e o de baixo viram em cada uma
if os.environ.get('DK_QUEM_ROSTO') in('Raff','Mario','Roveda'): sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','raff')); import formas as FORMAS; EXPR,CILIO=FORMAS.EXPR,FORMAS.CILIO # o Raff e o Mario têm as 38 do ARKit, como o Marcão do Mal
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); g2=lambda dx,dz,rx,rz:np.exp(-(dx/rx)**2-(dz/rz)**2); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
b=open(ENTRA,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=b[28+n:]
assert 'rosto' not in G['asset'].get('extras',{}),'este modelo já tem o rosto novo'
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(B,TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1).astype('<f4')
prims=G['meshes'][0]['primitives']; qual=next(i for i,p in enumerate(prims) if G['materials'][p['material']]['name']==G['materials'][prims[0]['material']]['name']); at=prims[qual]['attributes']
D={k:ler(v).astype(float) for k,v in at.items()}; I=ler(prims[qual]['indices']).reshape(-1,3).astype(int)
D['POSITION'],D['NORMAL']=vira(D['POSITION']),vira(D['NORMAL']); NJ=len(G['skins'][0]['joints']); J,W=D.pop('JOINTS_0').astype(int),D.pop('WEIGHTS_0'); w_=np.zeros((len(J),NJ)); np.add.at(w_,(np.arange(len(J))[:,None],J),W); D['w']=w_
if 'TEXCOORD_1' not in D: D['TEXCOORD_1']=np.zeros((len(D['POSITION']),2))
if 'TEXCOORD_2' not in D: D['TEXCOORD_2']=np.zeros((len(D['POSITION']),2))
CABECA=[G['nodes'][i]['name'] for i in G['skins'][0]['joints']].index('Head')
# ---- medidas: OLHO, alto, baixo, vinco e LARGO vêm de medidas.py
IRIS=[((o[0]+o[1])/2,o[2]) for o in OLHO]; R_IRIS=.0056
if FOTO: F=np.load(FOTO)
else: import foto; F=foto.abre(G,B)
R=F.shape[0]
def cor_uv(uv): q=(uv*R).astype(int); return F[np.clip(q[:,1],0,R-1),np.clip(q[:,0],0,R-1)]/255.
c_=cor_uv(D['TEXCOORD_0']); D['VERDE']=((c_[:,1]>c_[:,0]*1.12)&(D['POSITION'][:,2]>1.40)).astype(float)[:,None] if 'DK_CABELO' not in os.environ else np.load(os.environ['DK_CABELO']).astype(float)[:,None] # o cabelo não acompanha a pele
P=D['POSITION']; D['PLANO']=np.stack([(P[:,0]-X0+LADO_JAN/2)/LADO_JAN,(ZT-P[:,2])/LADO_JAN],1); GLOBO=[]
for o,ir in zip(OLHO,IRIS): # o globo é uma calota lisa que segue a frente do olho do modelo
    m=(P[:,2]<alto(P[:,0],o)-.0006)&(P[:,2]>baixo(P[:,0],o)+.0006)&(P[:,0]>o[0])&(P[:,0]<o[1])&(P[:,1]<-.026)&(P[:,1]>-.0465); X=P[m]; dx,dz=X[:,0]-ir[0],X[:,2]-ir[1]
    A=np.c_[np.ones(len(X)),dx]; c=np.linalg.lstsq(A,X[:,1]-14*dx**2-34*dz**2,rcond=None)[0]; GLOBO.append((max(c[0],-.0412)+.0005,np.clip(c[1],-.36,.36))); print('LOG globo',len(X),'pontos, frente',c.round(4),'sobra mm',(np.std(X[:,1]-14*dx**2-34*dz**2-A@c)*1000).round(2))
def globo(x,z,e): dx,dz=x-IRIS[e][0],z-IRIS[e][1]; return GLOBO[e][0]+GLOBO[e][1]*dx+14*dx**2+34*dz**2+1.4*np.maximum(np.maximum(OLHO[e][0]-x,x-OLHO[e][1]),0) # passando do canto ele mergulha para dentro
# ---- malha: partir arestas
def parte(corta):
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
    c=(a+b)/2; L=np.linalg.norm(a-b,axis=1); lim=np.full(len(c),9.); f=(c[:,1]<-.012)&(c[:,1]>-.071)
    for o,ir in zip(OLHO,IRIS): r=np.hypot((c[:,0]-ir[0])/.026,(c[:,2]-ir[1])/.014); lim=np.where(f&(r<1),np.minimum(lim,.0013+.0017*r),lim)
    r=np.hypot((c[:,0]-X0)/.030,(c[:,2]-1.5345)/.016); lim=np.where(f&(r<1),np.minimum(lim,.0013+.0018*r),lim)
    r=np.hypot((c[:,0]-X0)/.056,(c[:,2]-1.56)/.075); lim=np.where(f&(r<1),np.minimum(lim,.0050),lim)
    return L>lim,np.full(len(c),.5)
for _ in range(4): print('LOG arestas partidas',parte(fina))
frente=lambda p:p[:,1]<-.022
def zero(campo,onde):
    def f(a,b):
        x,y=campo(a),campo(b); s=((x<0)!=(y<0)); t=np.where(s,x/np.where(s,x-y,1),.5); t=np.clip(t,.03,.97); m=a*(1-t)[:,None]+b*t[:,None]; return s&onde(m)&frente(m),t
    return f
for e,o in enumerate(OLHO):
    c=lambda p,o=o:np.minimum(alto(p[:,0],o)-p[:,2],p[:,2]-baixo(p[:,0],o)); dentro=lambda p,o=o:(p[:,0]>o[0]-.004)&(p[:,0]<o[1]+.004)&(abs(p[:,2]-o[2])<.010)&(p[:,1]>-.056)
    parte(zero(c,dentro)); q=D['POSITION'][I]; m=q.mean(1); I=I[~((c(m)>0)&(m[:,1]<-.022)&dentro(m))]
parte(zero(lambda p:p[:,2]-vinco(p[:,0]),lambda p:abs(p[:,0]-X0)<=LARGO+.0004))
# as pálpebras viram uma rampa lisa por cima do globo
P=D['POSITION']; F_=frente(P)&(D['VERDE'][:,0]<.5)
for e,o in enumerate(OLHO):
    for borda,sinal,teto,rampa in((alto,1,.0062,1.7),(baixo,-1,.0060,1.1)):
        x=np.clip(P[:,0],o[0],o[1]); fora=np.maximum(abs(P[:,0]-(o[0]+o[1])/2)-(o[1]-o[0])/2,0); d=(P[:,2]-borda(x,o))*sinal; m=F_&(d>-.0002)&(d<teto)&(fora<.0035); y=globo(x,P[:,2],e)-.0015-rampa*np.maximum(d,0)-1.6*fora
        y2=globo(x,np.maximum(P[:,2],o[2]-o[4]-.0045),e)-.0012 # a pálpebra de baixo sobe por cima do globo
        if sinal<0: q=F_&(d>-.0002)&(d<.0100)&(fora<.0035); P[q,1]+=((np.minimum(P[:,1],y2)-P[:,1])*(1-ss(.0035,.0100,d))*(1-ss(0,.0035,fora)))[q]
        peso=(1-ss(.5,1,d/teto))*(1-ss(0,.0035,fora)); P[m,1]+=((np.maximum(P[:,1],y)-P[:,1])*peso)[m]; perto=m&(d<.0012); P[perto,1]+=((np.minimum(P[:,1],y)-P[:,1])*peso)[perto]
for e,o in enumerate(OLHO): # nos cantos o modelo tinha a covinha dos óculos: a pele cobre o globo
    fora=np.maximum(o[0]-P[:,0],P[:,0]-o[1]); m=F_&(fora>0)&(fora<.0075)&(abs(P[:,2]-meio(P[:,0],o))<.0065); y=globo(np.clip(P[:,0],o[0],o[1]),P[:,2],e)-.0010; P[m,1]+=((np.minimum(P[:,1],y)-P[:,1])*(1-ss(.0035,.0075,fora))*(1-ss(.0030,.0065,abs(P[:,2]-meio(P[:,0],o)))))[m]
if os.environ.get('DK_QUEM_ROSTO') in('Raff','Mario','Roveda'): # e a pele amassada do canto de fora é passada a ferro: só a fundura muda, o desenho do olho fica
    _,ju=np.unique(np.round(P*2e5),axis=0,return_inverse=True); ju=ju.ravel(); nj=ju.max()+1; cj=np.bincount(ju); media=lambda v:np.bincount(ju,v,nj)/cj; X_=np.stack([media(P[:,k]) for k in range(3)],1); peso=np.zeros(nj)
    for o in OLHO: cx=o[0] if o[0]<X0-.03 else o[1]; s_=1 if cx>X0 else -1; e_=np.hypot((X_[:,0]-cx-s_*.0050)/.0105,(X_[:,2]-meio(X_[:,0],o))/.0095); peso=np.maximum(peso,(1-ss(.55,1,e_))*(X_[:,1]<-.012)*((X_[:,0]-cx)*s_>.0004))
    T_=ju[I]; A_=np.unique(np.sort(np.concatenate([T_[:,[0,1]],T_[:,[1,2]],T_[:,[2,0]]]),1),axis=0); A_=A_[(A_[:,0]!=A_[:,1])&(peso[A_].max(1)>0)]; gr=np.maximum(np.bincount(A_.ravel(),minlength=nj),1); y_=X_[:,1].copy()
    for _ in range(60): m_=(np.bincount(A_[:,0],y_[A_[:,1]],nj)+np.bincount(A_[:,1],y_[A_[:,0]],nj))/gr; y_=np.where(peso>0,y_+(m_-y_)*.6*peso,y_)
    y_=X_[:,1]+np.where(abs(y_-X_[:,1])<.006,y_-X_[:,1],0); P[:,1]+=(y_-X_[:,1])[ju]; print('LOG canto liso',int((peso>0).sum()),'pontos, até mm',round(abs(y_-X_[:,1]).max()*1000,1))
alto0,baixo0=alto,baixo # os contornos em que a pele foi pintada
if os.environ.get('DK_QUEM_ROSTO')=='Mario': # a pálpebra pousa no olho: a de cima cobre mais da íris e a de baixo encosta nela, senão ele vive de olho arregalado. A pele desce inteira, com a pintura, e dali para baixo tudo usa os contornos novos
    DESCE,SOBE=.080,.085 # quanto do vão cada uma fecha
    alto=lambda x,o:alto0(x,o)-DESCE*(alto0(x,o)-baixo0(x,o)); baixo=lambda x,o:baixo0(x,o)+SOBE*(alto0(x,o)-baixo0(x,o)); FORMAS.alto,FORMAS.baixo=alto,baixo
    for e,o in enumerate(OLHO):
        x,z=P[:,0],P[:,2].copy(); xx=np.clip(x,o[0],o[1]); t_,b_=alto0(xx,o),baixo0(xx,o); m=F_&(x>o[0]-.001)&(x<o[1]+.001); du,dl=z-t_,b_-z; u=np.where(m&(du>-.0004),1-ss(0,.0066,du),0.); l=np.where(m&(dl>-.0004)&(du<0),1-ss(0,.0070,dl),0.)
        dz=(t_-b_)*(SOBE*l-DESCE*u); P[:,1]+=(globo(xx,z+dz,e)-globo(xx,z,e))*np.maximum(u,l); P[:,2]+=dz; print('LOG pálpebra',e,'desce até mm',round(-dz.min()*1000,2),'sobe até mm',round(dz.max()*1000,2))
# ---- lábio de cima e lábio de baixo se separam: o que está no vinco ganha uma cópia
P=D['POSITION']; no=abs(P[:,2]-vinco(P[:,0]))<1.5e-4; no&=(abs(P[:,0]-X0)<LARGO+.0004)&F_[:len(P)]; c=P[I].mean(1); desce=(c[:,2]<vinco(c[:,0]))&frente(c)&(abs(c[:,0]-X0)<LARGO+.004); troca=np.arange(len(P)); q=np.unique(I[desce][no[I[desce]]]); troca[q]=len(P)+np.arange(len(q))
for k in D: D[k]=np.concatenate([D[k],D[k][q]])
t=I[desce]; I[desce]=np.where(no[t],troca[t],t); LADO=np.where(D['POSITION'][:,2]>=vinco(D['POSITION'][:,0]),1,-1); LADO[no.nonzero()[0]]=1; LADO[len(P):]=-1
print('LOG vinco',int(no.sum()),'pontos')
# ---- as expressões: para cada ponto parado, quanto ele anda
QUEIXO=np.array([.018,1.553]) # eixo da mandíbula, (y, z), na frente da orelha
def mandibula(p,ang):
    y,z=p[:,1]-QUEIXO[0],p[:,2]-QUEIXO[1]; c,s=np.cos(ang),np.sin(ang); return np.stack([p[:,0]*0,y*c-z*s-y,y*s+z*c-z],1)
def move(p,lado,J_=None,palp=None):
    x,y,z=p.T; dx=x-X0; ax,sx=abs(dx),np.sign(dx); r={k:np.zeros_like(p) for k in EXPR}; d=z-vinco(x); fr=1-ss(-.036,-.014,y)
    ab=np.sqrt(np.clip(1-(ax/LARGO)**2,0,1))
    if J_ is None:
        j=np.where(lado>0,.42*(1-ab)*(1-ss(0,.021,np.maximum(d,0))),1-(1-(.42+.58*ab))*(1-ss(0,.020,np.maximum(-d,0)))); j=np.where((ax>.045),j*(1-ss(.045,.068,ax)*.5),j)
        h=z-(1.498+.24*y); j=j*ss(-.024,-.004,h)*(1-ss(-.028,.024,y))*(1-ss(1.552,1.577,z))
    else: j=J_
    r['Abre']=mandibula(p,np.radians(19.)*j); r['Abre'][:,1]+=.0020*j
    if J_ is not None: return r
    lab=np.exp(-(d/.0090)**2)*fr; larg=np.clip(1-(ax/.033)**2,0,1); canto=g2(ax-.0235,d,.010,.011)*fr; mac=g2(ax-.037,z-1.565,.015,.014)*fr
    cima,bx=lado>0,lado<0
    q=r['Dentes']; q[:,2]+=np.where(cima,.0062*lab*ab*(.62+.38*ss(.0,.011,ax)),-.0052*lab*ab); q[:,0]+=sx*.0036*canto; q[:,1]+=.0018*canto+.0010*lab*ab; q[:,2]+=.0018*canto+.0022*mac; q[:,1]-=.0014*mac; nz=g2(ax-.0135,z-1.560,.0065,.0075)*fr; q[:,2]+=.0018*nz; q[:,0]+=sx*.0012*nz
    s1=g2(ax-.016,z-1.6010,.012,.0075)*fr; s2=g2(ax-.040,z-1.6065,.015,.0075)*fr; s3=g2(ax-.022,z-1.6180,.026,.013)*fr
    q=r['Franze']; q[:,2]+=-.0042*s1-.0016*s2-.0012*s3; q[:,0]+=-sx*(.0030*s1*ss(.002,.010,ax)+.0014*s2); q[:,1]+=-.0014*s1
    q=r['Ergue']; q[:,2]+=.0054*s1+.0030*s2+.0030*s3; q[:,0]+=-sx*.0012*s1*ss(.002,.010,ax)
    q=r['Sorri']; q[:,2]+=.0044*canto+.0028*mac; q[:,0]+=sx*(.0038*canto+.0010*mac); q[:,1]+=.0024*canto-.0022*mac
    q=r['Bico']; q[:,0]+=-sx*.0058*np.minimum(ax/.021,1)*np.exp(-(d/.011)**2)*(1-ss(.027,.042,ax))*fr; q[:,1]+=-.0040*lab*larg; q[:,2]+=np.where(cima,.0016,-.0022)*lab*ab
    for e,o in enumerate(OLHO):
        xx=np.clip(x,o[0],o[1]); t_,b_=alto(xx,o),baixo(xx,o); ab_=t_-b_; m=(x>o[0]-.001)&(x<o[1]+.001)&(y<-.022); du=z-t_; dl=b_-z; u=np.where(m&(du>-.0004),1-ss(0,.0066,du),0.); l=np.where(m&(dl>-.0004)&(du<0),1-ss(0,.0070,dl),0.)
        if palp is not None: u,l=(palp>0)*m*1.,(palp<0)*m*1.
        for nome,fu,fl in(('Pisca',.90,.12),('Aperta',.22,.26)):
            dz=-ab_*fu*u+ab_*fl*l; r[nome][:,2]+=dz; r[nome][:,1]+=np.where(u+l>0,globo(xx,z+dz,e)-globo(xx,z,e),0)*np.maximum(u,l)
    q=r['Aperta']; q[:,2]+=.0022*mac+.0010*g2(ax-.034,z-1.579,.016,.009)*fr; return r
if FORMAS: move=lambda p,lado,J_=None,palp=None:FORMAS.move(p,lado,globo,J_,palp)
# ---- peças novas
PECAS={}
def poe(mat,pos,tri,uv,desl,uv1=None,nor=None,uv2=None):
    d=PECAS.setdefault(mat,dict(p=[],i=[],u=[],v=[],w2=[],n=[],m={k:[] for k in EXPR},t=0)); d['p'].append(pos); d['i'].append(np.asarray(tri,int)+d['t']); d['u'].append(uv); d['v'].append(np.zeros_like(uv) if uv1 is None else uv1); d['w2'].append(np.zeros_like(uv) if uv2 is None else uv2); d['n'].append(np.full((len(pos),3),np.nan) if nor is None else nor); d['t']+=len(pos)
    for k in EXPR: d['m'][k].append(desl[k])
def grade(a,b,vira=False):
    i=np.arange(a*b).reshape(a,b); q=np.stack([i[:-1,:-1],i[:-1,1:],i[1:,1:],i[1:,:-1]],-1).reshape(-1,4); t=np.concatenate([q[:,[0,1,2]],q[:,[0,2,3]]]); return t[:,::-1] if vira else t
nada=lambda n:{k:np.zeros((n,3)) for k in EXPR}
plano=lambda x,z:np.stack([(x-X0+LADO_JAN/2)/LADO_JAN,(ZT-z)/LADO_JAN],1)
def junta(pos,tri,copia,le,lado):
    global I
    n0=len(D['POSITION'])
    for k in D: D[k]=np.concatenate([D[k],pos if k=='POSITION' else le if k=='PLANO' else D[k][copia]])
    I=np.concatenate([I,np.asarray(tri,int)+n0]); return n0
base=len(D['POSITION']); EXTRA=[]
def perto(xz,quem): q=D['POSITION'][quem]; return quem[np.argmin((q[None,:,0]-xz[:,None,0])**2+(q[None,:,2]-xz[:,None,1])**2,1)]
pele0=np.where(frente(D['POSITION']))[0]; ONDE=D['POSITION'].copy()
def beira(sel):
    i=np.where(sel)[0]; o=i[np.argsort(ONDE[i,0])]; x=ONDE[o,0]; return o[np.r_[True,np.diff(x)>2e-5]]
usa=np.zeros(len(ONDE),bool); usa[np.unique(I)]=True
sorteio=np.random.default_rng(7)
def cilios(e,o,sinal,borda,xs,yb,yg):
    """os cílios do Mario: em tufos que se juntam na ponta, finos e fechados na raiz; a raiz escura na quina da pálpebra de cima; e o filete de lágrima na de baixo"""
    cima=sinal>0; L_=o[1]-o[0]; nt,por=(30,4) if cima else (17,3); c=o[0]+L_*(.045+.91*(np.arange(nt)+.5+sorteio.uniform(-.28,.28,nt))/nt); c=np.repeat(c,por); n=len(c); x=np.clip(c+sorteio.normal(0,.00030,n),o[0]+.0008,o[1]-.0008)
    fora=(x-(o[0]+o[1])/2)/L_*2; comp=(.0056 if cima else .0029)*np.repeat(sorteio.uniform(.82,1.10,nt),por)*sorteio.uniform(.72,1.05,n)*(.60+.40*np.sqrt(np.clip(1-fora**2,0,1))+.16*fora*np.sign(o[0]-X0))
    r0=np.stack([x,np.interp(x,xs,yb)+.00010,borda(x,o)+(.00005 if cima else 0)],1); rumo=un(np.stack([fora*.50+(c-x)/comp*.75+sorteio.normal(0,.05,n),-np.ones(n),sinal*np.full(n,.15 if cima else .30)],1)); sobe=np.array([0,0,1.])*sinal; k=np.array([0.,.34,.68,1.]); q=len(k)
    eixo=r0[:,None]+rumo[:,None]*(comp[:,None]*k)[...,None]+sobe*((comp[:,None]*(.53 if cima else .40)*k**2.1)[...,None]); lg=np.array([1.,.74,.42,.06])*(.000105 if cima else .000070); lat=un(np.cross(rumo,sobe))
    v=np.concatenate([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],1).reshape(-1,3); f=np.concatenate([np.array([[a,a+1,a+q+1],[a,a+q+1,a+q]]) for a in range(q-1)]); tri=(f[None]+np.arange(n)[:,None,None]*2*q).reshape(-1,3)
    raiz=np.repeat(r0,2*q,0); des=move(raiz,np.ones(len(v)),palp=np.full(len(v),float(sinal))); rel=v-raiz
    for nome,ac,ab_ in CILIO:
        a=np.radians(ac if cima else ab_); des[nome+('Left' if e else 'Right')]+=np.stack([rel[:,0]*0,rel[:,1]*np.cos(a)-rel[:,2]*np.sin(a)-rel[:,1],rel[:,1]*np.sin(a)+rel[:,2]*np.cos(a)-rel[:,2]],1)
    poe('M_Pelo',v,tri,np.stack([np.repeat(sorteio.random(n),2*q),np.tile(k,2*n)],1),des,np.zeros((len(v),2)),np.repeat(un(np.array([[0,-1,.35]])),len(v),0))
    z=borda(xs,o); beirada=np.stack([xs,yb,z],1); fim_=np.sqrt(np.clip(arco(xs,o),0,1))
    if cima: # a quina da pálpebra fica escura, da largura de um risco: é a raiz dos fios, não maquiagem
        h=.00011*fim_; F=[np.stack([xs,yb-1.5*h-.00006,z+h],1),np.stack([xs,yb-.00008,z-.00009],1),np.stack([xs,yb*.55+yg*.45,z-.00010],1)]; pos=np.concatenate(F)
        poe('M_Pelo',pos,grade(3,33,True),np.zeros((99,2)),move(np.tile(beirada,(3,1)),np.ones(99),palp=np.ones(99)),np.zeros((99,2)),np.repeat(un(np.array([[0,-1.,.10],[0,-.8,-.6],[0,-.3,-1.]])),33,0))
    else: # a lágrima: um filete côncavo entre a beira da pálpebra e o globo. Vai com o material do olho, que é liso ali (U1.y = 0,028)
        za=z+.00034*fim_; F=[np.stack([xs,yg-.00058*fim_-.00002,z-.00006],1),np.stack([xs,yg-.00022*fim_-.00002,z+.00011*fim_],1),np.stack([xs,globo(xs,za,e)-.00006,za],1)]; pos=np.concatenate(F)
        poe(OLHO_MAT,pos,grade(3,33),np.stack([(pos[:,0]-IRIS[e][0])/R_IRIS,(pos[:,2]-IRIS[e][1])/R_IRIS],1),move(pos,np.ones(99),palp=-np.ones(99)),np.stack([(np.tile(alto(xs,o),3)-pos[:,2])*100,np.full(99,.028)],1),np.repeat(un(np.array([[0,-.35,1.],[0,-.8,.65],[0,-1.,.05]])),33,0),np.stack([np.full(99,float(e)),np.zeros(99)],1))
# pálpebras com espessura, cílios e globo (U2.x = 0 no olho direito, 1 no esquerdo)
for e,o in enumerate(OLHO):
    xs=np.linspace(o[0]+.0002,o[1]-.0002,33)
    for borda,sinal in((alto,1),(baixo,-1)):
        b_=beira(usa&(abs(ONDE[:,2]-borda(ONDE[:,0],o))<2e-4)&(ONDE[:,0]>o[0])&(ONDE[:,0]<o[1])&(ONDE[:,1]<-.022)); z=borda(xs,o); yb=np.interp(xs,ONDE[b_,0],ONDE[b_,1]); yg=globo(xs,z,e)
        L=[np.stack([xs,yb*(1-k)+(yg+.0012)*k-.00025*np.sin(np.pi*k),z+sinal*(-.0001+.0009*k*k)],1) for k in(0,.33,.67,1)]; pos=np.concatenate(L); cp=perto(np.stack([xs,z+sinal*.0016],1),pele0); n0=junta(pos,grade(4,33,sinal<0),np.tile(cp,4),np.tile(plano(xs,(alto0 if sinal>0 else baixo0)(xs,o)+sinal*.0004),(4,1)),0)
        borda0=np.tile(L[0],(4,1)); EXTRA.append((n0,move(borda0,np.ones(len(pos)),palp=np.full(len(pos),float(sinal)))))
        # cílios (2 segmentos por fio: mesma curva em close-up, menos vértices sob morph)
        nc=56 if sinal>0 else 30; x=np.sort(rng.uniform(o[0]+.0012,o[1]-.0014,nc)); r0=np.stack([x,np.interp(x,xs,yb)+.0003,borda(x,o)],1); fora=(x-(o[0]+o[1])/2)/(o[1]-o[0])*2; comp=(.0044 if sinal>0 else .0024)*rng.uniform(.7,1.1,nc)*(.65+.35*np.sqrt(np.clip(1-fora**2,0,1))+.12*fora*np.sign(o[0]-X0))
        rumo=un(np.stack([fora*.55+rng.normal(0,.12,nc),-np.ones(nc),sinal*np.full(nc,.10 if sinal>0 else .35)],1)); sobe=np.array([0,0,1.])*sinal; k=np.array([0.,.5,1.]); eixo=r0[:,None]+rumo[:,None]*(comp[:,None]*k)[...,None]+sobe*((comp[:,None]*.55*k**2.2)[...,None]); lg=np.array([1.,.7,.08])*.00014
        lat=un(np.cross(rumo,sobe)); v=np.concatenate([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],1).reshape(-1,3); f=np.concatenate([np.array([[a,a+1,a+4],[a,a+4,a+3]]) for a in range(2)]); tri=(f[None]+np.arange(nc)[:,None,None]*6).reshape(-1,3)
        m=move(np.repeat(r0,6,0),np.ones(nc*6),palp=np.full(nc*6,float(sinal))); des={kk:m[kk].copy() for kk in EXPR}
        rel=v-np.repeat(r0,6,0)
        for nome,ac,ab_ in CILIO:
            a=np.radians(ac if sinal>0 else ab_); des[nome+(('Left' if e else 'Right') if FORMAS else '')]+=np.stack([rel[:,0]*0,rel[:,1]*np.cos(a)-rel[:,2]*np.sin(a)-rel[:,1],rel[:,1]*np.sin(a)+rel[:,2]*np.cos(a)-rel[:,2]],1)
        sorte=rng.random(nc)
        if os.environ.get('DK_QUEM_ROSTO')=='Mario': cilios(e,o,sinal,borda,xs,yb,yg); continue # os sorteios de cima ficam, para a sobrancelha e a barba saírem iguais
        poe('M_Pelo',v,tri,np.stack([np.repeat(sorte,6),np.tile(k,2*nc)],1),des,np.zeros((nc*6,2)),np.repeat(un(np.array([[0,-1,.35]])),nc*6,0))
    gx,gz=np.meshgrid(np.linspace(o[0]-.004,o[1]+.004,21),np.linspace(o[2]-o[4]-.0042,o[2]+o[3]+.0042,13)); x,z=gx.ravel(),gz.ravel(); y=globo(x,z,e); nn=un(np.stack([GLOBO[e][1]+28*(x-IRIS[e][0]),-np.ones(len(x)),68*(z-IRIS[e][1])],1)); xx=np.clip(x,o[0],o[1])
    poe(OLHO_MAT,np.stack([x,y,z],1),grade(13,21),np.stack([(x-IRIS[e][0])/R_IRIS,(z-IRIS[e][1])/R_IRIS],1),nada(len(x)),np.stack([(alto(xx,o)-z)*100,(z-baixo(xx,o))*100],1),nn,np.stack([np.full(len(x),float(e)),np.zeros(len(x))],1))
    x=np.repeat(np.linspace(o[0]-(.009 if e else -.001),o[1]+(-.001 if e else .009),9),2); z=np.tile([o[2]-.0055,o[2]+.0050],9); pos=np.stack([x,globo(np.clip(x,o[0],o[1]),np.full(18,o[2]),e)+.0045,z],1); poe('M_Boca',pos,grade(9,2),np.tile([[0.,1.]],(18,1)),nada(18)) # atrás do globo, escuro: não se vê o avesso do cabelo pelo canto
# o lábio dobra para dentro e a boca tem fundo
xs=np.linspace(X0-LARGO-.0002,X0+LARGO+.0002,37); fim={}
for lado in(1,-1):
    b_=beira(usa&(abs(ONDE[:,2]-vinco(ONDE[:,0]))<1.6e-4)&(abs(ONDE[:,0]-X0)<LARGO)&(LADO[:len(ONDE)]==lado)&(ONDE[:,1]<-.030)); yb=np.interp(xs,ONDE[b_,0],ONDE[b_,1]); z=vinco(xs); cheio=np.sqrt(np.clip(1-((xs-X0)/LARGO)**2,0,1))
    L=[np.stack([X0+(xs-X0)*(1-.02*k),yb+dy*(.35+.65*cheio),z+lado*dz*cheio],1) for k,(dy,dz) in enumerate(((0,0),(.0016,.0004),(.0037,.0019),(.0050,.0076)))]; pos=np.concatenate(L); cp=perto(np.stack([X0+(xs-X0)*.93,z+lado*.0026*cheio],1),pele0[LADO[pele0]==lado]); n0=junta(pos,grade(4,37,lado<0),np.tile(cp,4),np.concatenate([plano(X0+(xs-X0)*.985,z+lado*(.0011+.0014*k/3)*cheio) for k in range(4)]),lado)
    EXTRA.append((n0,move(np.tile(L[0],(4,1)),np.full(len(pos),lado)))); fim[lado]=(L[-1],np.tile(L[0],(1,1)))
    forro=pos+np.array([0,.0004,lado*.0003]); poe('M_Boca',forro,grade(4,37,lado<0),np.stack([np.zeros(len(forro)),np.full(len(forro),.12)],1),move(np.tile(L[0],(4,1)),np.full(len(pos),lado)))
fundo=[]; jj=[]
for lado,ks in((1,(0,1,2)),(-1,(2,1,0))):
    a=fim[lado][0]
    for k in ks: s=(0,.45,1)[k]; fundo.append(np.stack([X0+(a[:,0]-X0)*(1+.10*np.sin(np.pi*s)),a[:,1]*(1-s)+(-.010)*s,a[:,2]*(1-s)+(1.5325+(.0020+lado*.0032)*cheio)*s+lado*.0056*cheio*np.sin(np.pi*s)],1)); jj.append(.42+.58*cheio if lado<0 else .42*(1-cheio))
pos=np.concatenate(fundo); m=move(pos,np.ones(len(pos)),J_=np.concatenate(jj))
for lado,k in((1,0),(-1,5)): mm=move(fim[lado][1],np.full(37,lado)); [m[q].__setitem__(slice(k*37,k*37+37),mm[q]) for q in EXPR]; [m[q].__setitem__(slice(n_*37,n_*37+37),mm[q]*f_) for q in EXPR if q!='Abre' and not q.startswith('jaw') for n_,f_ in((1,.8),(2,.45)) for n_ in(n_ if lado>0 else 5-n_,)] # o fundo acompanha os cantos
poe('M_Boca',pos,grade(6,37,True),np.stack([np.zeros(len(pos)),np.clip((pos[:,1]+.050)/.040,0,1)],1),m)
def cabe(pos): return np.stack([X0+(pos[:,0]-X0)*.70,-.0462+(pos[:,1]+.1038)*.80,1.5312+(pos[:,2]-1.5880)*.80],1)
arcada=lambda x,y0:np.stack([x,y0+36*x**2],1); LARG=[.0086,.0068,.0076,.0070,.0068,.0098]
def dentes(cima):
    lado,y0=(1,-.1038) if cima else(-1,-.1012); zb=1.5880 if cima else 1.5882; t=np.linspace(0,.032,900); c=arcada(t,y0); S=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]; f=1 if cima else .78; jw=0. if cima else 1.
    for sg in(1,-1):
        s0=0
        for k,l in enumerate(LARG):
            l*=f; alt=(.0098,.0086,.0102,.0080,.0074,.0066)[k]*(1 if cima else .85); u,v=np.meshgrid(np.linspace(-1,1,5),np.linspace(0,1,4)); u,v=u.ravel(),v.ravel(); estreito=(.985-.10*v) if k!=2 else(.985-.10*v-.16*(1-v)**4); s=s0+l/2+u*l/2*estreito; x=np.interp(s,S,t); q=arcada(x,y0); tg=un(np.stack([np.ones(len(x)),72*x],1)); nx=np.stack([tg[:,1],-tg[:,0]],1)
            bojo=.0012*(1-abs(u)**3.2)*(1-.75*(1-v)**6)-.0018*(1-v)**9-.0006*abs(u)**8; q=q+nx*(bojo+rng.normal(0,.00005))[:,None]; pta=(.0007*abs(u)**4+(.0006 if k==1 else -.0007*(1-abs(u)) if k==2 else 0))*(1-v)**2; pos=np.stack([X0+q[:,0]*sg,q[:,1],zb+lado*(pta+alt*v)],1); s0+=l; fu=np.clip((pos[:,1]+.1045)/.05,0,1); pos=cabe(pos)
            poe('M_Boca',pos,grade(4,5,(sg>0)==cima),np.stack([np.ones(20),fu],1),move(pos,np.ones(20),J_=np.full(20,jw)),np.stack([v,np.full(20,rng.random())],1))
    x=np.linspace(-.029,.029,31); v=np.linspace(0,1,4); X,V=np.meshgrid(x,v); X,V=X.ravel(),V.ravel(); q=arcada(X,y0); q[:,1]+=.0025*V*(0 if cima else 1)-.0008*np.sin(np.pi*np.clip(V*1.1+.12,0,1)); den=abs(np.sin(np.cumsum(np.ones(31))*.62)); alt=.0078 if cima else .0060; pos=np.stack([X0+q[:,0],q[:,1],zb+lado*(alt+.0010*np.tile(den,4)*(1-V)+(.010 if cima else .0065)*V)],1); fu=np.clip((pos[:,1]+.1045)/.05,0,1); pos=cabe(pos)
    poe('M_Boca',pos,grade(4,31,not cima),np.stack([np.full(len(X),2.),fu],1),move(pos,np.ones(len(X)),J_=np.full(len(X),jw)))
dentes(True); dentes(False)
a,h=np.meshgrid(np.linspace(0,2*np.pi,17),np.linspace(0,np.pi/2,6)); a,h=a.ravel(),h.ravel(); pos=np.stack([X0+.0165*np.cos(a)*np.sin(h),-.076+.0225*np.sin(a)*np.sin(h),1.5778+.0065*np.cos(h)-.0016*np.exp(-(np.cos(a)*np.sin(h)/.16)**2)*np.cos(h)],1); fu=np.clip((pos[:,1]+.1045)/.05,0,1); pos=cabe(pos)
poe('M_Boca',pos,grade(6,17),np.stack([np.full(len(a),3.),fu],1),move(pos,np.ones(len(a)),J_=np.ones(len(a))))
# ---- pelos faciais (bigode, sobrancelha, mosca e barba do queixo): nascem onde a foto do modelo é escura
luz=lambda uv:cor_uv(uv)@np.array([.3,.59,.11])
P=D['POSITION'][:base]; T0=I[(I<base).all(1)]; c=P[T0].mean(1); fn=np.cross(P[T0[:,1]]-P[T0[:,0]],P[T0[:,2]]-P[T0[:,0]]); area=np.linalg.norm(fn,axis=1)/2; fn=un(fn)
def fios(onde,densidade,escuro,comp,rumo,tipo,grosso,ergue,lim=-.12,barba=1,fundo=.010): # barba (U1.y): 1 bigode e barba, 0 sobrancelha; pelo.hlsl pinta cada um de uma cor no Raff
    z=onde(c)&(c[:,1]<fundo)&(D['VERDE'][:base,0][T0].max(1)<.5)&(fn[:,1]<lim); t=np.where(z)[0]; n=int(area[t].sum()*1e6*densidade); q=rng.choice(t,n,p=area[t]/area[t].sum()); u=rng.random((n,2)); u=np.where((u.sum(1)>1)[:,None],1-u,u); bw=np.c_[1-u.sum(1),u]; p=np.einsum('ni,nij->nj',bw,P[T0[q]]); uv=np.einsum('ni,nij->nj',bw,D['TEXCOORD_0'][T0[q]]); ok=onde(p)&(rng.random(n)<1-ss(escuro*.82,escuro*1.12,luz(uv))); p,no_=p[ok],fn[q[ok]]; n=len(p)
    r=rumo(p)+rng.normal(0,.16,(n,3)); r=un(r-no_*(r*no_).sum(1)[:,None]); L=comp(p)*rng.uniform(.65,1.12,n); k=np.array([0.,.5,1.]); cai=np.array([0,0,-1.])*(tipo>0)
    eixo=p[:,None]+r[:,None]*(L[:,None]*k)[...,None]+no_[:,None]*((L[:,None]*ergue*np.sin(k*2.2))[...,None]+.00015)+cai*((L[:,None]*.16*k**2)[...,None]); lat=un(np.cross(r,no_)); lg=np.array([1.,.80,.06])*grosso
    v=np.stack([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],2).reshape(-1,3); f=np.array([[0,1,3],[0,3,2],[2,3,5],[2,5,4]]); tri=(f[None]+np.arange(n)[:,None,None]*6).reshape(-1,3); raiz=np.repeat(p,6,0)
    poe('M_Pelo',v,tri,np.stack([np.repeat(rng.random(n),6),np.tile(np.repeat(k,2),n)],1),move(raiz,np.where(raiz[:,2]>=vinco(raiz[:,0]),1,-1)),np.stack([np.full(n*6,float(tipo)),np.full(n*6,float(barba))],1),un(np.repeat(no_,6,0)+np.tile(np.array([-.45,.45]*3),n)[:,None]*np.repeat(lat,6,0))); print('LOG fios',n)
ROVEDA=os.environ.get('DK_QUEM_ROSTO')=='Roveda' # sem barba: só a sobrancelha ganha fios
MARIO=os.environ.get('DK_QUEM_ROSTO')=='Mario' # o bigode, a mosca e a barba dele são curtos e ralos: os fios nascem só onde a foto é escura
# bigode (acima do lábio de cima)
big=lambda p:(abs(p[:,0]-X0)<.030)&(p[:,2]>vinco(p[:,0])+.0050-.0048*ss(.017,.024,abs(p[:,0]-X0)))&(p[:,2]<1.5515-.16*abs(p[:,0]-X0))
if MARIO: fios(lambda p:(abs(p[:,0]-X0)<.029)&(p[:,2]>vinco(p[:,0])+.0072-.0070*ss(.016,.024,abs(p[:,0]-X0)))&(p[:,2]<1.5535-.16*abs(p[:,0]-X0)),1.5,.43,lambda p:.0022+.0012*ss(.004,.022,abs(p[:,0]-X0)),lambda p:np.stack([np.sign(p[:,0]-X0)*(.28+.95*ss(.002,.020,abs(p[:,0]-X0))),p[:,0]*0,-1.0+.35*ss(.008,.024,abs(p[:,0]-X0))],1),0,.000062,.14)
elif not ROVEDA: fios(big,1.0,.50,lambda p:.0026+.0014*ss(.004,.022,abs(p[:,0]-X0)),lambda p:np.stack([np.sign(p[:,0]-X0)*(.28+.95*ss(.002,.020,abs(p[:,0]-X0))),p[:,0]*0,-1.0+.35*ss(.008,.024,abs(p[:,0]-X0))],1),0,.000090,.15)
# sobrancelhas: o desenho está em medidas.py, porque a foto do modelo tinha os óculos por cima
sob=lambda p:sobrancelha(p[:,0],p[:,2])>rng.uniform(.25,.8,len(p))
fios(sob,3.6,9.,lambda p:.0046+.0012*ss(.014,.030,abs(p[:,0]-X0)),lambda p:np.stack([np.sign(p[:,0]-X0)*(.35+.90*ss(.010,.024,abs(p[:,0]-X0))),p[:,0]*0,.70-.95*ss(.012,.046,abs(p[:,0]-X0))],1),0,.000080 if MARIO else .000090 if ROVEDA else .000105,.10,barba=0)
# barba: queixo e lados do rosto, seguindo a mandíbula
qxo=lambda p:(p[:,2]>1.489)&(p[:,2]-(1.498+.24*p[:,1])>-.003)&(p[:,2]<1.545)&((p[:,2]<vinco(p[:,0])-.0085)|(abs(p[:,0]-X0)>.036))&(abs(p[:,0]-X0)<.062)&(rng.random(len(p))<1-.9*ss(1.510,1.545,p[:,2]))
if MARIO: fios(lambda p:(p[:,2]>1.487)&(p[:,2]<1.5262)&((p[:,2]<1.512+.35*np.maximum(abs(p[:,0]-X0)-.022,0))|((abs(p[:,0]-X0)<.013)&(p[:,2]>1.5165)))&(abs(p[:,0]-X0)<.062),1.5,.43,lambda p:.0026+.0016*(1-ss(1.492,1.512,p[:,2])),lambda p:np.stack([np.sign(p[:,0]-X0)*(.18+.25*ss(.008,.032,abs(p[:,0]-X0))),.30*ss(.02,.05,abs(p[:,0]-X0)),np.full(len(p),-1.0)],1),0,.000066,.15,.25)
elif not ROVEDA: fios(qxo,.80,.46,lambda p:.0042+.0016*(1-ss(1.495,1.520,p[:,2])),lambda p:np.stack([np.sign(p[:,0]-X0)*(.18+.25*ss(.008,.032,abs(p[:,0]-X0))),.30*ss(.02,.05,abs(p[:,0]-X0)),np.full(len(p),-1.0)],1),0,.000105,.16,.25)
if FORMAS and not ROVEDA: # Raff: a barba dos lados e a costeleta, que no modelo são gomos escuros, também ganham fios
    lad=lambda p:(p[:,2]>1.503)&(p[:,2]<1.592)&(p[:,1]>-.014)&(p[:,1]<.047)&(abs(p[:,0]-X0)>.040)&(rng.random(len(p))<1-.75*ss(1.570,1.592,p[:,2]))
    fios(lad,*((1.1,.40,lambda p:.0036+.0010*ss(1.560,1.590,p[:,2])) if MARIO else (.62,.40,lambda p:.0088-.0040*ss(1.525,1.585,p[:,2]))),lambda p:np.stack([np.sign(p[:,0]-X0)*.10,-.34+.25*ss(1.52,1.56,p[:,2]),np.full(len(p),-1.0)],1),0,.000072 if MARIO else .000165,.20,.62,fundo=.047)
# ---- formas da pele e as normais
limpa_m=lambda a:np.where(np.linalg.norm(a,axis=1,keepdims=True)<5e-5,0.,a) # corta caudas gaussianas abaixo de 0,05 mm: invisíveis e pesavam 2/3 dos deltas de morph
P=D['POSITION']; LADO=np.r_[LADO[:base],np.zeros(len(P)-base)]; des=move(P[:base],LADO[:base]); solto=1-ss(.05,.5,D['VERDE'][:base]); des={k:v*solto for k,v in des.items()}; des={k:np.concatenate([v,np.zeros((len(P)-base,3))]) for k,v in des.items()}
for n0,m in EXTRA:
    for k in EXPR: des[k][n0:n0+len(m[k])]=m[k]
for k in EXPR: des[k]=limpa_m(des[k])
_,sol=np.unique(np.c_[np.round(P*2e5),LADO*(abs(P[:,2]-vinco(P[:,0]))<3e-4)*(abs(P[:,0]-X0)<LARGO+.001)*(P[:,1]<-.030),np.arange(len(P))>=base],axis=0,return_inverse=True); sol=sol.ravel()
# quem anda diferente no mesmo lugar começa 0,04 mm afastado para o Unreal não soldar os dois lábios
_,mesmo=np.unique(np.round(P*2e5),axis=0,return_inverse=True); mesmo=mesmo.ravel(); anda=np.concatenate([des[k] for k in EXPR],1); media=np.zeros((mesmo.max()+1,anda.shape[1])); np.add.at(media,mesmo,anda); media/=np.bincount(mesmo)[:,None]; solta=np.linalg.norm(anda-media[mesmo],axis=1)>2e-5
AFASTA=np.zeros((len(P),3)); AFASTA[solta]=un(((anda-media[mesmo])[solta].reshape(-1,len(EXPR),3)*(np.linspace(1,.3,len(EXPR)) if FORMAS else np.array([1,.83,.71,.62,.53,.44,.37,.31,.27,.23])[:len(EXPR)])[:,None]).sum(1)+1e-12)*4e-5; print('LOG descolados',int(solta.sum()))
def normais(p,tri,g):
    f=np.cross(p[tri[:,1]]-p[tri[:,0]],p[tri[:,2]]-p[tri[:,0]]); a=np.zeros((g.max()+1,3))
    for k in range(3): np.add.at(a,g[tri[:,k]],f)
    return un(a)[g]
n0=normais(P,I,sol); zona=np.zeros(len(P))
for o,ir in zip(OLHO,IRIS): zona=np.maximum(zona,(P[:,1]<-.020)*(1-ss(.75,1.05,np.hypot((P[:,0]-ir[0])/.024,(P[:,2]-ir[1])/.012))))
zona[base:]=1; zona*=D['VERDE'][:,0]<.5; D['NORMAL']=un(D['NORMAL']*(1-zona)[:,None]+n0*zona[:,None])
dn={k:np.where(np.linalg.norm(des[k],axis=1,keepdims=True)>0,normais(P+des[k],I,sol)-n0,0.) for k in EXPR}
fc=un(np.stack([n0[:,0],n0[:,1],n0[:,2]*.6],1))
D['TEXCOORD_2'][:,1]=ss(.18,.50,-fc[:,1])*(P[:,1]<.010)*ss(1.484,1.494,P[:,2])*(1-ss(.060,.070,abs(P[:,0]-X0)))*(1-ss(.05,.5,D['VERDE'][:,0]))
D['TEXCOORD_2'][base:,1]=1
# ---- grava
vistas=[]; dados=[]; tam=0; ACC=[]
def grava(x,tipo,comp=5126,alvo=34962,mm=False):
    global tam
    q=np.asarray(x).astype(TIPO[comp]).tobytes(); q+=b'\0'*(-len(q)%4); vistas.append({'buffer':0,'byteOffset':tam,'byteLength':len(q),**({'target':alvo} if alvo else {})}); dados.append(q); tam+=len(q); a={'bufferView':len(vistas)-1,'componentType':comp,'count':len(x),'type':tipo}
    if mm: a['min'],a['max']=np.asarray(x).astype('<f4').min(0).tolist(),np.asarray(x).astype('<f4').max(0).tolist()
    ACC.append(a); return len(ACC)-1
def velho(i): x=ler(i); a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; r=grava(x if x.shape[1]>1 else x[:,:1],a['type'],a['componentType'],v.get('target')); ACC[r].update({k:a[k] for k in('min','max') if k in a}); return r
NULOS={}
def nulo(n): # a expressão que não mexe a peça usa sempre os mesmos zeros
    if n not in NULOS: NULOS[n]=grava(np.zeros((n,3)),'VEC3',mm=True)
    return NULOS[n]
def prim(p,n,u0,u1,u2,u3,w,tri,m,mn,mat):
    j=np.argsort(-w,1)[:,:4]; q=np.take_along_axis(w,j,1); q=q/q.sum(1)[:,None]; j=np.where(q>0,j,0)
    z0=None
    if m is None: z0=grava(np.zeros((len(p),3)),'VEC3',mm=True)
    return {'attributes':{'POSITION':grava(volta(p),'VEC3',mm=True),'NORMAL':grava(volta(n),'VEC3'),'TEXCOORD_0':grava(u0,'VEC2'),'TEXCOORD_1':grava(u1,'VEC2'),'TEXCOORD_2':grava(u2,'VEC2'),'TEXCOORD_3':grava(u3,'VEC2'),'JOINTS_0':grava(j,'VEC4',5123),'WEIGHTS_0':grava(q,'VEC4')},'mode':4,'material':mat,'indices':grava(tri.reshape(-1,1),'SCALAR',5125,34963),'targets':[{'POSITION':z0,'NORMAL':z0} for _ in EXPR] if m is None else [{'POSITION':grava(volta(m[k]),'VEC3',mm=True),'NORMAL':grava(volta(mn[k]),'VEC3')} if m[k].any() else {'POSITION':nulo(len(p)),'NORMAL':nulo(len(p))} for k in EXPR] if FORMAS else [{'POSITION':grava(volta(m[k]),'VEC3',mm=True),'NORMAL':grava(volta(mn[k]),'VEC3')} for k in EXPR]}
us=np.unique(I); mapa=np.full(len(P),-1); mapa[us]=np.arange(len(us)); nova=[]
for k,p in enumerate(prims):
    nova.append(prim(P[us]+AFASTA[us],D['NORMAL'][us],D['TEXCOORD_0'][us],D['TEXCOORD_1'][us],D['TEXCOORD_2'][us],D['PLANO'][us],D['w'][us],mapa[I],{k_:v[us] for k_,v in des.items()},{k_:v[us] for k_,v in dn.items()},p['material']))
for mat in(OLHO_MAT,'M_Boca','M_Pelo'):
    d=PECAS[mat]; p=np.concatenate(d['p']); tri=np.concatenate(d['i']); m={k:limpa_m(np.concatenate(v)) for k,v in d['m'].items()}; gg=np.arange(len(p)); a=normais(p,tri,gg); n=np.concatenate(d['n']); dada=~np.isnan(n[:,0]); n=np.where(dada[:,None],n,a); w=np.zeros((len(p),NJ)); w[:,CABECA]=1; mn={k:np.where(np.linalg.norm(m[k],axis=1,keepdims=True)>0,(normais(p+m[k],tri,gg)-a)*(~dada)[:,None],0.) for k in EXPR}
    G['materials'].append({'name':mat,'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.5,.4,.35,1],'metallicFactor':0,'roughnessFactor':.5}})
    nova.append(prim(p,n,np.concatenate(d['u']),np.concatenate(d['v']),np.concatenate(d['w2']),np.zeros((len(p),2)),w,tri,None if mat==OLHO_MAT and not MARIO else m,None if mat==OLHO_MAT and not MARIO else mn,len(G['materials'])-1)); print('LOG',mat,len(p),'pontos',len(tri),'triângulos')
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

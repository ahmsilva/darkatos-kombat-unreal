# o cabelo do Raff, ondulado, solto e louro, em mechas de fios (o material é o do Boris e do Dedos). Roda depois de 13_rosto.py, na raiz do projeto:
#   uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/animar/corpo/raff/15_cabelo.py SK_Raff_rosto.glb saida.glb
# O cabelo esculpido do modelo, de gomos duros, encolhe e vira uma touca lisa e escura (o fundo). Por cima vão as mechas: cada uma nasce no couro, sai para onde o cabelo é penteado (rumo), pesa e cai, e escorre por cima da cabeça, da orelha e da haste dos óculos (escorre).
# Onda não é cacho: a mecha vai de um lado para o outro no plano da cabeça, em ondas compridas, e as vizinhas ondulam juntas (FASE). Se ela também subisse e descesse fora de compasso viraria um parafuso, que é o cacho. Mais ou menos ondulado: ONDA e VAI.
# Quem desenha os fios de cada fita é Ferramentas/materiais/cabelo.hlsl (M_Cabelo_Boris), a partir de U0 (de lado a lado, da raiz à ponta) e U1 (sorteio; quanto está por fora das outras: 0 fundo, 1 fora).
# Metros, modelo parado: X para a esquerda dele, Y para trás, Z para cima. Para subir ou descer a linha do cabelo, mude só LINHA.
import json,struct,sys,io,numpy as np
from PIL import Image
from scipy.spatial import cKDTree
ENTRA,SAI=sys.argv[1:3]; rng=np.random.default_rng(37); C=np.array([0,-.012,1.682])
TOUCA=.030; ONDA=(.100,.146); VAI=.0052 # quanto a touca fica para dentro do cabelo esculpido; de quanto a quanto mede uma onda, e quanto ela vai para cada lado
LINHA=lambda az:np.interp(az,np.radians([0,25,45,62,80,95,120,180]),[1.6870,1.6850,1.6780,1.6680,1.6600,1.6580,1.6480,1.6420]) # az: 0 na frente, 180 graus na nuca
TALHO=np.array([.0155,1.6520]) # x e z, na testa
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
b=open(ENTRA,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=bytearray(b[28+n:])
assert G['asset'].get('extras',{}).get('rosto') and not any(m['name'].startswith('M_Cabelo') for m in G['materials']),'entra o modelo com o rosto novo e ainda sem os cachos'
def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(bytes(B),TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c).copy()
def poe(i,x):
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); q=np.asarray(x).astype(TIPO[a['componentType']]); B[o:o+q.nbytes]=q.tobytes()
    if 'min' in a: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
def novo(x,tipo,comp=5126,alvo=34962,mm=False):
    q=np.asarray(x).astype(TIPO[comp]); B.extend(b'\0'*(-len(B)%4)); G['bufferViews'].append({'buffer':0,'byteOffset':len(B),'byteLength':q.nbytes,'target':alvo}); B.extend(q.tobytes()); a={'bufferView':len(G['bufferViews'])-1,'componentType':comp,'count':len(q),'type':tipo}
    if mm: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
    G['accessors'].append(a); return len(G['accessors'])-1
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1)
pr=G['meshes'][0]['primitives'][0]; at=pr['attributes']; P=vira(ler(at['POSITION'])); N=vira(ler(at['NORMAL'])); U=ler(at['TEXCOORD_0']); U2=ler(at['TEXCOORD_2']); I=ler(pr['indices']).reshape(-1,3).astype(int)
v=G['bufferViews'][G['images'][0]['bufferView']]; F=np.array(Image.open(io.BytesIO(bytes(B[v['byteOffset']:v['byteOffset']+v['byteLength']]))).convert('RGB')); R=F.shape[0]; q=np.clip((U*R).astype(int),0,R-1); lum=F[q[:,1],q[:,0]]/255.@np.array([.3,.59,.11])
oculos=(ler(at['TEXCOORD_3'])==0).all(1) # 13_rosto.py põe os óculos sem lugar no desenho do rosto
_,g=np.unique(np.round(P*2e5),axis=0,return_inverse=True); g=g.ravel(); tem=lambda m:np.logical_or.reduceat(m[np.argsort(g,kind='stable')],np.r_[0,np.cumsum(np.bincount(g))[:-1]])[g]
def olha(p): d=p-C; r=np.linalg.norm(d,axis=-1); return r,d/r[...,None],np.arctan2(abs(d[...,0]),-d[...,1])
r,D,az=olha(P); perto=(P[:,2]>1.60)&(r<.17)&~oculos
orelha=(abs(P[:,0])>.066)&(P[:,1]>-.030)&(P[:,1]<.016)&(P[:,2]<1.662)
acima=P[:,2]-LINHA(az); cab=perto&~orelha&(((lum<.36)&(acima>-.012)&~((az<.9)&(acima<-.011)))|(acima>.012)); cab=tem(cab)
# ---- a touca: o raio dela em cada direção vem da média do cabelo esculpido; na linha do cabelo ela encontra a pele
NA,NE=144,72; ga=(np.arange(NA)+.5)/NA*2*np.pi-np.pi; ge=(np.arange(NE)+.5)/NE*np.pi-np.pi/2; E_,A_=np.meshgrid(ge,ga,indexing='ij'); dirs=np.stack([np.sin(A_)*np.cos(E_),-np.cos(A_)*np.cos(E_),np.sin(E_)],-1)
def campo(d,r,s): # média macia de r em volta de cada direção
    k=np.zeros(dirs.shape[:2]); 
    for i in range(NE): w=np.exp((dirs[i]@d.T-1)/s**2)+1e-30; k[i]=(w*r).sum(1)/w.sum(1)
    return k
pele=perto&~cab&~orelha&(acima>-.045)&((N*D).sum(1)>.35); PM=campo(D[pele],r[pele],.09); HM=campo(D[cab],r[cab],.10); HV=np.sqrt(campo(D[cab],(r[cab]-r[cab].mean())**2,.10))
def le(K,d): # lê a grade em qualquer direção
    a=(np.arctan2(d[...,0],-d[...,1])+np.pi)/(2*np.pi)*NA-.5; e=np.clip((np.arcsin(np.clip(d[...,2],-1,1))+np.pi/2)/np.pi*NE-.5,0,NE-1.001); a0=np.floor(a).astype(int); e0=e.astype(int); fa,fe=a-a0,e-e0; K_=lambda i,j:K[np.minimum(i,NE-1),j%NA]
    return (K_(e0,a0)*(1-fa)+K_(e0,a0+1)*fa)*(1-fe)+(K_(e0+1,a0)*(1-fa)+K_(e0+1,a0+1)*fa)*fe
def raio(d):
    p=le(PM,d)-.0015; m=le(HM,d)-TOUCA; sobe=C[2]+d[...,2]*p-LINHA(np.arctan2(abs(d[...,0]),-d[...,1])); t=ss(-.002,.044+.026*ss(.7,1.3,np.arctan2(abs(d[...,0]),-d[...,1])),sobe); return p*(1-t)+np.maximum(m,p*.96)*t-.004*ss(.002,-.004,sobe),sobe
def casco(d): # ponto e normal da touca numa direção
    p=C+d*raio(d)[0][...,None]; a=un(np.cross(d,np.array([0,0,1.])+d*0+np.array([1e-4,0,0]))); b_=np.cross(d,a); h=.03; pa,pb=[(lambda u,w:C+u*raio(u)[0][...,None]-C-w*raio(w)[0][...,None])(un(d+x*h),un(d-x*h)) for x in(a,b_)]; nn=un(np.cross(pa,pb)); return p,nn*np.sign((nn*d).sum(-1,keepdims=True))
mais=perto&~orelha&~cab&(acima>-.020)&(az<1.35)&(r>le(PM,D)+.0035); cab=tem(cab|mais); print('LOG franja que sobrava',int(mais.sum())) # pedaço da franja esculpida que a foto pintou de pele
novoP=P.copy(); pc,nc=casco(D[cab]); novoP[cab]=pc; poe(at['POSITION'],volta(novoP)); N2=N.copy(); N2[cab]=nc; poe(at['NORMAL'],volta(N2)); U2[cab,1]=-1; poe(at['TEXCOORD_2'],U2) # -1: rosto_cor.hlsl escurece
for t in pr['targets']: # a touca não acompanha as expressões
    for k in('POSITION','NORMAL'): x=ler(t[k]); x[cab]=0; poe(t[k],x)
# o que sobra da franja esculpida abaixo da linha do cabelo vira testa: deita na pele e recebe a pintura do rosto
franja=perto&~orelha&~cab&(az<1.05)&(acima>-.036)&((lum<.36)|(r>le(PM,D)+.0022)); U3=ler(at['TEXCOORD_3']); t_=perto&~cab&~franja&(az<.7)&(P[:,2]>1.655)&(P[:,2]<LINHA(az)-.004)&(abs(r-le(PM,D))<.002); cu=np.linalg.lstsq(np.c_[P[t_][:,[0,2]],np.ones(t_.sum())],U3[t_],rcond=None)[0]
novoP[franja]=C+D[franja]*(le(PM,D[franja])-.0002)[:,None]; N2[franja]=casco(D[franja])[1]; U2[franja,1]=1; U3[franja]=np.c_[novoP[franja][:,[0,2]],np.ones(franja.sum())]@cu; poe(at['POSITION'],volta(novoP)); poe(at['NORMAL'],volta(N2)); poe(at['TEXCOORD_2'],U2); poe(at['TEXCOORD_3'],U3); print('LOG franja que virou testa',int(franja.sum()),'pontos; pintura medida em',int(t_.sum()))
for t in pr['targets']:
    for k in('POSITION','NORMAL'): x=ler(t[k]); x[franja]=0; poe(t[k],x)
# a testa inteira, da sobrancelha à linha do cabelo, vira uma pele lisa: o esculpido tinha degraus onde a franja encostava
def lisa(d): # ponto e normal da pele média numa direção
    f=lambda u:C+u*le(PM,u)[...,None]; a=un(np.cross(d,np.array([1e-4,0,1.])+d*0)); b_=np.cross(d,a); h=.03; nn=un(np.cross(f(un(d+a*h))-f(un(d-a*h)),f(un(d+b_*h))-f(un(d-b_*h)))); return f(d),nn*np.sign((nn*d).sum(-1,keepdims=True))
w=(ss(1.650,1.667,P[:,2])*(1-ss(.85,1.10,az))*(perto&~orelha&~cab))[:,None]; pl,nl=lisa(D); novoP=novoP*(1-w)+pl*w; N2=un(N2*(1-w)+nl*w); poe(at['POSITION'],volta(novoP)); poe(at['NORMAL'],volta(N2)); print('LOG testa alisada',int((w>0).sum()),'pontos, até mm',(np.linalg.norm(novoP-P,axis=1)[w[:,0]>.5].max()*1000).round(1))
# o talho que sobrou acima da sobrancelha esquerda: a pele em volta diz como ela seria ali
m_=perto&~orelha&~cab&(P[:,1]<-.05); dt=np.hypot(P[:,0]-TALHO[0],P[:,2]-TALHO[1]); rn,_,_=olha(novoP); q=(P[:,[0,2]]-TALHO)*100; base_=np.c_[q,q**2,q[:,:1]*q[:,1:],np.ones(len(q))]; anel=m_&(dt>.0065)&(dt<.013); cf=np.linalg.lstsq(base_[anel],rn[anel],rcond=None)[0]; w=((1-ss(.0045,.0085,dt))*m_)[:,None]
antes_=novoP.copy(); novoP=novoP*(1-w)+(C+D*(base_@cf)[:,None])*w; N2=un(N2*(1-w)+lisa(D)[1]*w); poe(at['POSITION'],volta(novoP)); poe(at['NORMAL'],volta(N2)); print('LOG talho',int((w>.5).sum()),'pontos, até mm',(np.linalg.norm(novoP-antes_,axis=1).max()*1000).round(2),'anel',int(anel.sum()))
print('LOG touca',int(cab.sum()),'pontos; cabelo de',(HM[NE//2:]*1000).min().round(),'a',(HM[NE//2:]*1000).max().round(),'mm do centro; pele',(PM[NE//2,NA//2]*1000).round())
# ---- as mechas
saida=[]
def guarda(E,larg,lado,normal,fora,sorte,arco): # fita com um vinco no meio, para o brilho rolar
    n,m=E.shape[:2]; k=np.linspace(0,1,m); w=larg[...,None]/2; v=np.stack([E-lado*w,E+normal*w*arco,E+lado*w],2).reshape(-1,3); nv=np.stack([un(normal-lado*.55),normal,un(normal+lado*.55)],2).reshape(-1,3)
    i=(np.arange(m-1)[:,None]*3+np.arange(2)).ravel(); f=np.concatenate([np.stack([i,i+1,i+4],1),np.stack([i,i+4,i+3],1)]); tri=(f[None]+np.arange(n)[:,None,None]*m*3).reshape(-1,3)
    u0=np.stack([np.tile([0.,.5,1.],(n,m,1)),np.tile(k[None,:,None],(n,1,3))],-1).reshape(-1,2); saida.append((v,tri,u0,np.stack([np.repeat(sorte,m*3),np.repeat(np.clip(fora,0,1).ravel(),3)],1),nv))
def espalha(n,raio_,de,ate): # n direções na touca, sem duas mechas nascendo coladas; de/ate: altura acima da linha
    fica=np.zeros((0,3)); dd=un(rng.normal(0,1,(n*60,3))); rr,sobe=raio(dd); p=C+dd*rr[:,None]; ok=(sobe>de)&(sobe<ate); p,dd=p[ok],dd[ok]; q=[]
    for i in range(len(p)):
        if len(q)>=n: break
        if not len(fica) or ((fica-p[i])**2).sum(1).min()>raio_**2: fica=np.r_[fica,p[i:i+1]]; q.append(i)
    return dd[q]
# ---- por onde o cabelo escorre: a touca, a pele, as orelhas e os óculos
ossudo=np.unique(np.r_[np.where(cab)[0],np.where((P[:,2]>1.52)&(r<.22))[0]]); CP=novoP[ossudo]; CN=un(N2[ossudo]); oc=oculos[ossudo]; CN[oc]=un(np.stack([np.sign(CP[oc,0]),np.full(oc.sum(),-.15),np.full(oc.sum(),.35)],1)); ARV=cKDTree(CP)
def fora_(p): # quanto o ponto está para fora da cabeça, e para que lado é fora: média dos vizinhos, para não dar tranco
    d,i=ARV.query(p.reshape(-1,3),k=6); w=1/(d+.0012)**2; w/=w.sum(1)[:,None]; q=CP[i]; nn=un((CN[i]*w[...,None]).sum(1)); s=((p.reshape(-1,3)[:,None]-q)*CN[i]).sum(2); s=(s*w).sum(1); return s.reshape(p.shape[:-1]),nn.reshape(p.shape)
RISCA=.022 # onde o cabelo se reparte na frente (para a esquerda dele)
def rumo(p): # para onde o pente leva: na testa sobe e vai para trás, abrindo para os dois lados da risca; em cima corre para trás e para o lado; dos lados e atrás, desce
    fr=ss(-.045,-.085,p[:,1:2])*ss(1.668,1.684,p[:,2:3]); ld=np.tanh((p[:,:1]-RISCA)/.030); alto_=ss(1.715,1.765,p[:,2:3]); tras=ss(-.02,.06,p[:,1:2]); return un(np.concatenate([ld*(.55+.45*alto_)*(1-.55*tras),.75-.10*fr-.25*tras*(1-alto_),-.95*(1-alto_)*(1-fr)+.55*fr],1))
FD=un(rng.normal(0,1,(5,3)))*np.array([22,27,33,17,40])[:,None]; FF=rng.uniform(0,6.28,5)
FASE=lambda p:2.6*np.sin(p@FD.T+FF).mean(-1)*1.6 # muda devagar de um lugar para o outro: mechas vizinhas ondulam juntas
def perdido(E): # a mecha entrou no rosto? Só atrás das têmporas ela pode passar da linha do cabelo
    _,_,a=olha(E); return ((a<1.02)&(E[...,2]<LINHA(a)-.0015))|((a<1.36)&(E[...,2]<1.652))|((E[...,1]<-.040)&(E[...,2]<1.662))|(E[...,2]<1.634-.040*ss(.015,.06,E[...,1]))
def escorre(p0,n0,L,camada,passos,peso,desvio,levanta,rumo=rumo): # o caminho de cada mecha, passo a passo
    ds=(L/(passos-1))[:,None]; p=p0.copy(); t=un(rumo(p0)+n0*levanta[:,None]); eixo=[p]; nos=[n0]
    for i in range(1,passos):
        k=i/(passos-1); s,nn=fora_(p); r_=rumo(p); r_=un(r_*np.cos(desvio)[:,None]+np.cross(nn,r_)*np.sin(desvio)[:,None]); r_=r_-nn*(r_*nn).sum(1)[:,None]; alvo=camada*ss(0,.22,k)*(1-.62*ss(1.700,1.655,p[:,2])*ss(.045,.065,abs(p[:,0])))+.0008 # sobre a orelha a mecha assenta, senão abre para os lados
        t=un(t*.62+r_*(.34*(1-.45*k))+np.array([0,0,-1.])*(peso*(.05+.30*k))[:,None]+nn*np.clip((alvo-s)/ds[:,0],-.35,.6)[:,None]*.55); p=p+t*ds; s,nn=fora_(p); p=p+nn*np.maximum(alvo*.80-s,0)[:,None]; eixo.append(p); nos.append(nn)
    X=np.stack(eixo,1); NN=np.stack(nos,1)
    for _ in range(2): X[:,1:-1]=.25*X[:,:-2]+.5*X[:,1:-1]+.25*X[:,2:]; NN[:,1:-1]=un(.25*NN[:,:-2]+.5*NN[:,1:-1]+.25*NN[:,2:])
    return X,NN
def ondas(nome,d,compr,larg,passos,fitas,camada,peso=1.,vai=1.,levanta=.35,solto=.30): # mechas compridas em ondas largas; camada: de que altura a que altura da cabeça; solto: quanto as pontas abrem
    n=len(d); p0,n0=casco(d); k=np.linspace(0,1,passos); L=compr*rng.uniform(.78,1.18,n); fora=rng.random(n); cm=camada[0]+(camada[1]-camada[0])*fora; lam=rng.uniform(*ONDA,n); am=VAI*vai*rng.uniform(.75,1.25,n); f0=FASE(p0)+rng.normal(0,.38,n); desvio=rng.normal(0,.16,n); vivo=np.arange(n); prontas=[]
    for volta_ in range(7): # quem cairia no rosto encurta e tenta de novo
        i=vivo; X,NN=escorre(p0[i],n0[i],L[i],cm[i],passos,peso*np.ones(len(i)),desvio[i],np.full(len(i),levanta)); tg=un(np.gradient(X,axis=1)); la=un(np.cross(tg,NN)); feitas=[]; ok=~perdido(X).any(1); cresce=ss(.02,.34,k)*(1+.30*k)
        for j in range(fitas):
            fase=(f0[i]+j*.22)[:,None]+2*np.pi*(L[i]/lam[i])[:,None]*k*(1+.10*k); onda=np.sin(fase); abre=((j-(fitas-1)/2)*larg*.62)*(.75+solto*2.2*k**1.6)+rng.normal(0,.0010,(len(i),1))*k
            E=X+la*(am[i][:,None]*onda*cresce+abre)[...,None]+NN*(am[i][:,None]*.16*(1+onda)*cresce+.0009*j)[...,None] # a subida acompanha a ida: é onda deitada, não parafuso
            s,_=fora_(E); E=E+NN*np.maximum(.0010+.25*cm[i][:,None]*ss(.05,.3,k)-s,0)[...,None]; ok&=~perdido(E).any(1); t2=un(np.gradient(E,axis=1)); no=un(NN+la*(.30*np.cos(fase)*cresce)[...,None]); no=un(no-t2*(no*t2).sum(2,keepdims=True)); ld=un(np.cross(t2,no))
            feitas.append((E,larg*(1-.12*j)*(.50+.50*ss(0,.16,k)-.74*ss(.58,1,k)),ld,no,np.clip(.34+.52*fora[i][:,None]+.16*onda-.06*j,.06,1)))
        ult=volta_==6
        for E,w,ld,no,al in feitas: guarda(E[ok],np.tile(w,(int(ok.sum()),1)),ld[ok],no[ok],al[ok],rng.random(int(ok.sum())),.34)
        prontas.append(int(ok.sum())); L[i[~ok]]*=.74; vivo=i[~ok]
        if not len(vivo): break
    print('LOG ondas',nome,sum(prontas),'de',n,prontas)
ondas('de baixo',espalha(300,.0105,.001,9),.090,.0150,14,1,(.0010,.0050),levanta=.15)
ondas('grandes',espalha(235,.0120,.006,9),.122,.0125,20,2,(.0050,.0150))
ondas('por fora',espalha(120,.0160,.014,9),.132,.0085,22,1,(.0130,.0210),vai=1.15,levanta=.55,solto=.5)
f=[] # a frente: nasce logo acima da testa, sobe e cai para os dois lados da risca; é o volume que se vê de frente
for sobe_,quantos in((.003,24),(.012,18),(.026,13)):
    a=np.linspace(-1.02,1.02,quantos)+rng.normal(0,.03,quantos); z=LINHA(abs(a))+sobe_+rng.normal(0,.0016,quantos); d=np.stack([np.sin(a),-np.cos(a),np.zeros(quantos)],1)
    for _ in range(8): e=np.clip((z-C[2])/raio(un(d))[0],-.98,.98); d=np.c_[np.sin(a)*np.sqrt(1-e**2),-np.cos(a)*np.sqrt(1-e**2),e]
    f.append(d)
ondas('da frente',np.concatenate(f),.128,.0120,21,2,(.0040,.0150),peso=.8,vai=.8,levanta=.85)
def fios(n,de,ate,comp,larg,camada,passos,levanta,vai): # fios finos na passagem da pele para o cabelo, e fios soltos por fora
    d=espalha(n,.0012,de,ate); p,nn=casco(d); n=len(p); k=np.linspace(0,1,passos); L=comp*rng.uniform(.6,1.2,n); X,NN=escorre(p,nn,L,camada*rng.uniform(.5,1.3,n),passos,np.ones(n),rng.normal(0,.35,n),np.full(n,levanta)); tg=un(np.gradient(X,axis=1)); la=un(np.cross(tg,NN)); fase=(FASE(p)+rng.normal(0,.7,n))[:,None]+2*np.pi*(L/rng.uniform(*ONDA,n))[:,None]*k
    E=X+la*(VAI*vai*np.sin(fase)*ss(0,.3,k))[...,None]; ok=~perdido(E).any(1); E,NN,n=E[ok],NN[ok],int(ok.sum()); tg=un(np.gradient(E,axis=1)); guarda(E,larg*(1-.7*k**1.5)[None]*np.ones((n,1)),un(np.cross(tg,NN)),NN,rng.uniform(.50,.95,n)[:,None]*np.ones((1,passos)),rng.random(n),.2)
def testa(): # poucas mechinhas finas que escapam e caem na testa, de um lado e do outro
    a=np.array([-.86,-.70,-.52,-.33,.42,.60,.78,.90])+rng.normal(0,.02,8); z=LINHA(abs(a))+.004; d=np.stack([np.sin(a),-np.cos(a),np.zeros(8)],1)
    for _ in range(8): e=np.clip((z-C[2])/raio(un(d))[0],-.98,.98); d=np.c_[np.sin(a)*np.sqrt(1-e**2),-np.cos(a)*np.sqrt(1-e**2),e]
    p,nn=casco(d); L=np.array([.034,.026,.038,.022,.024,.036,.028,.031]); desce=lambda q:un(np.stack([np.sign(a)*.38,q[:,0]*0-.05,q[:,0]*0-1.],1)); X,NN=escorre(p,nn,L,np.full(8,.0030),12,np.ones(8),np.zeros(8),np.full(8,.75),desce); k=np.linspace(0,1,12); tg=un(np.gradient(X,axis=1)); la=un(np.cross(tg,NN))
    E=X+la*(.0022*np.sin(k*4.6+a[:,None]*5)*ss(0,.3,k))[...,None]; tg=un(np.gradient(E,axis=1)); guarda(E,np.full((8,1),.0034)*(1-.72*k**1.4),un(np.cross(tg,NN)),NN,np.full((8,12),.85),rng.random(8),.25); print('LOG mechinhas na testa até',E[...,2].min(1).round(3))
testa(); fios(460,-.001,.012,.018,.0050,.0016,4,.1,.1); fios(190,.008,9,.105,.00050,.0190,13,.6,1.3)
# ---- junta ao modelo
tot=0; X=[[] for _ in range(5)]
for a in saida: [X[k].append(a[k]+(tot if k==1 else 0)) for k in range(5)]; tot+=len(a[0])
v,tri,u0,u1,nv=[np.concatenate(x) for x in X]; cabeca=[G['nodes'][j]['name'] for j in G['skins'][0]['joints']].index('Head'); z2=novo(np.zeros((tot,2)),'VEC2'); z3=novo(np.zeros((tot,3)),'VEC3',mm=True)
G['materials'].append({'name':'M_Cabelo_Boris','doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.03,.02,.015,1],'metallicFactor':0,'roughnessFactor':.5}})
G['meshes'][0]['primitives'].append({'attributes':{'POSITION':novo(volta(v),'VEC3',mm=True),'NORMAL':novo(volta(nv),'VEC3'),'TEXCOORD_0':novo(u0,'VEC2'),'TEXCOORD_1':novo(u1,'VEC2'),'TEXCOORD_2':z2,'TEXCOORD_3':z2,'JOINTS_0':novo(np.tile([cabeca,0,0,0],(tot,1)),'VEC4',5123),'WEIGHTS_0':novo(np.tile([1.,0,0,0],(tot,1)),'VEC4')},'mode':4,'material':len(G['materials'])-1,'indices':novo(tri.reshape(-1,1),'SCALAR',5125,34963),'targets':[{'POSITION':z3,'NORMAL':z3} for _ in pr['targets']]})
B.extend(b'\0'*(-len(B)%4)); G['buffers']=[{'byteLength':len(B)}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(SAI,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+len(B),len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x4E4942)+bytes(B)); print('LOG',SAI,len(tri),'triângulos de cabelo',round((28+len(j)+len(B))/1e6,1),'MB')

# o cabelo do Raff, ondulado e louro escuro, em mechas de fios, no padrão do Boris (boris/cabelo.py) e do Dedos. Roda depois de 13_rosto.py, na raiz do projeto:
#   uv run --no-project --with numpy --with pillow python Ferramentas/animar/corpo/raff/15_cabelo.py SK_Raff_rosto.glb saida.glb
# O cabelo esculpido do modelo, de gomos duros, encolhe e vira uma touca lisa e escura (o fundo); por cima vão as mechas: fitas compridas que nascem na testa e correm para trás e para os lados em ondas largas (rumo). A nuca raspada e a costeleta da foto ficam.
# Quem desenha os fios de cada fita é Ferramentas/materiais/cabelo.hlsl (M_Cabelo_Boris), a partir de U0 (de lado a lado, da raiz à ponta) e U1 (sorteio; quanto está por fora das outras: 0 fundo, 1 fora).
# Metros, modelo parado: X para a esquerda dele, Y para trás, Z para cima. Para subir ou descer a linha do cabelo, mude só LINHA.
import json,struct,sys,io,numpy as np
from PIL import Image
ENTRA,SAI=sys.argv[1:3]; rng=np.random.default_rng(37); C=np.array([0,-.012,1.682])
LINHA=lambda az:np.interp(az,np.radians([0,25,45,62,80,95,120,180]),[1.6870,1.6850,1.6780,1.6680,1.6600,1.6580,1.6480,1.6420]) # az: 0 na frente, 180 graus na nuca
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
    p=le(PM,d)-.0015; m=le(HM,d)-.0165; sobe=C[2]+d[...,2]*p-LINHA(np.arctan2(abs(d[...,0]),-d[...,1])); t=ss(-.002,.044+.026*ss(.7,1.3,np.arctan2(abs(d[...,0]),-d[...,1])),sobe); return p*(1-t)+np.maximum(m,p*.96)*t-.004*ss(.002,-.004,sobe),sobe
def casco(d): # ponto e normal da touca numa direção
    p=C+d*raio(d)[0][...,None]; a=un(np.cross(d,np.array([0,0,1.])+d*0+np.array([1e-4,0,0]))); b_=np.cross(d,a); h=.03; pa,pb=[(lambda u,w:C+u*raio(u)[0][...,None]-C-w*raio(w)[0][...,None])(un(d+x*h),un(d-x*h)) for x in(a,b_)]; nn=un(np.cross(pa,pb)); return p,nn*np.sign((nn*d).sum(-1,keepdims=True))
mais=perto&~orelha&~cab&(acima>-.020)&(az<1.35)&(r>le(PM,D)+.0035); cab=tem(cab|mais); print('LOG franja que sobrava',int(mais.sum())) # pedaço da franja esculpida que a foto pintou de pele
novoP=P.copy(); pc,nc=casco(D[cab]); novoP[cab]=pc; poe(at['POSITION'],volta(novoP)); N2=N.copy(); N2[cab]=nc; poe(at['NORMAL'],volta(N2)); U2[cab,1]=-1; poe(at['TEXCOORD_2'],U2) # -1: rosto_cor.hlsl escurece
for t in pr['targets']: # a touca não acompanha as expressões
    for k in('POSITION','NORMAL'): x=ler(t[k]); x[cab]=0; poe(t[k],x)
print('LOG touca',int(cab.sum()),'pontos; cabelo de',(HM[NE//2:]*1000).min().round(),'a',(HM[NE//2:]*1000).max().round(),'mm do centro; pele',(PM[NE//2,NA//2]*1000).round())
# ---- as mechas
saida=[]
def guarda(E,larg,lado,normal,fora,sorte,arco): # fita com um vinco no meio, para o brilho rolar
    n,m=E.shape[:2]; k=np.linspace(0,1,m); w=larg[...,None]/2; v=np.stack([E-lado*w,E+normal*w*arco,E+lado*w],2).reshape(-1,3); nv=np.stack([un(normal-lado*.55),normal,un(normal+lado*.55)],2).reshape(-1,3)
    i=(np.arange(m-1)[:,None]*3+np.arange(2)).ravel(); f=np.concatenate([np.stack([i,i+1,i+4],1),np.stack([i,i+4,i+3],1)]); tri=(f[None]+np.arange(n)[:,None,None]*m*3).reshape(-1,3)
    u0=np.stack([np.tile([0.,.5,1.],(n,m,1)),np.tile(k[None,:,None],(n,1,3))],-1).reshape(-1,2); saida.append((v,tri,u0,np.stack([np.repeat(sorte,m*3),np.repeat(np.clip(fora,0,1).ravel(),3)],1),nv))
def cabe(E,folga): # nenhum cacho entra no rosto, na orelha nem na haste dos óculos
    _,d,a=olha(E); return ~(((E[...,2]<LINHA(a)-folga-.012*ss(1.75,2.3,a))|((abs(E[...,0])>.060)&(E[...,1]>-.034)&(E[...,1]<.018)&(E[...,2]<1.659))).any(1))
def espalha(n,raio_,de,ate): # n direções na touca, sem dois cachos nascendo colados; de/ate: altura acima da linha
    fica=np.zeros((0,3)); dd=un(rng.normal(0,1,(n*60,3))); rr,sobe=raio(dd); p=C+dd*rr[:,None]; ok=(sobe>de)&(sobe<ate); p,dd=p[ok],dd[ok]; q=[]
    for i in range(len(p)):
        if len(q)>=n: break
        if not len(fica) or ((fica-p[i])**2).sum(1).min()>raio_**2: fica=np.r_[fica,p[i:i+1]]; q.append(i)
    return dd[q]
RISCA=.024 # onde o cabelo se reparte na frente (para a esquerda dele)
def rumo(p,nn): # nasce na testa e corre para trás; na frente sobe e abre para os dois lados da risca, nos lados e atrás vai caindo
    fr=ss(.030,-.075,p[:,1:2]); lado=np.tanh((p[:,:1]-RISCA)/.045); cai=ss(1.775,1.70,p[:,2:3])*ss(-.085,-.02,p[:,1:2]); return np.concatenate([lado*(.25+.60*fr),lado*0+1.,-.35-1.1*cai+1.5*fr],1)
def ondas(nome,d,compr,onda,amp,larg,passos,fitas,de,ate,folga): # mechas compridas que correm deitadas na cabeça em ondas largas; de/ate: altura das camadas
    n=len(d); p0,n0=casco(d); k=np.linspace(0,1,passos); L=compr*rng.uniform(.75,1.2,n)*(.62+.38*ss(.012,.055,raio(d)[1])); lam=onda*rng.uniform(.85,1.2,n); am=amp*rng.uniform(.75,1.25,n); f0=rng.uniform(0,2*np.pi,n); fora=rng.random(n); desvio=rng.normal(0,.26,n); gira=rng.choice([-1.,1.],n); vivo=np.arange(n); prontas=[]
    for volta_ in range(5): # quem passaria da linha do cabelo encurta e tenta de novo
        i=vivo; p=p0[i]; nn=n0[i]; eixo=[p]; nos=[nn]; passo_=(L[i]/(passos-1))[:,None]
        for _ in range(passos-1):
            r_=rumo(p,nn); r_=un(r_-nn*(r_*nn).sum(1)[:,None]); r_=un(r_*np.cos(desvio[i])[:,None]+np.cross(nn,r_)*np.sin(desvio[i])[:,None]); p,nn=casco(un(p+r_*passo_-C)); eixo.append(p); nos.append(nn)
        X=np.stack(eixo,1); NN=np.stack(nos,1); tg=un(np.gradient(X,axis=1)); la=un(np.cross(tg,NN)); feitas=[]; ok=np.ones(len(i),bool); solta=ss(0,.30,k)*(1+.35*k); cheio=.30+.70*ss(.004,.055,raio(un(X-C))[1]) # rente nas beiras, cheio em cima
        for j in range(fitas):
            fase=(f0[i]+j*.75)[:,None]+2*np.pi*(L[i]/lam[i])[:,None]*k; al=(de+(ate-de)*fora[i])[:,None]*ss(-.10,.35,k)+.0012; lat=am[i][:,None]*np.sin(fase)*solta+(j*.55*larg)*(1-.4*k); sobe=(al+am[i][:,None]*.62*(1+np.cos(fase)*gira[i][:,None])*solta)*cheio-j*.0012
            E=X+la*lat[...,None]+NN*np.maximum(sobe,.0008)[...,None]; ok&=cabe(E,folga); t2=un(np.gradient(E,axis=1)); torce=.55*np.sin(fase)*gira[i][:,None]; no=un(NN+la*torce[...,None]); no=un(no-t2*(no*t2).sum(2,keepdims=True)); ld=un(np.cross(t2,no))
            feitas.append((E,larg*(1-.18*j)*(.55+.45*ss(0,.18,k)-.72*ss(.62,1,k)),ld,no,np.clip(.30+.55*fora[i][:,None]+.22*np.cos(fase)*gira[i][:,None]-.10*j,.06,1)))
        for E,w,ld,no,al in feitas: guarda(E[ok],np.tile(w,(int(ok.sum()),1)),ld[ok],no[ok],al[ok],rng.random(int(ok.sum())),.40)
        prontas.append(int(ok.sum())); L[i[~ok]]*=.72; vivo=i[~ok]
        if not len(vivo): break
    print('LOG ondas',nome,sum(prontas),'de',n,prontas)
ondas('de baixo',espalha(320,.0105,.001,9),.070,.046,.0040,.0145,14,1,.0008,.0040,.006)
ondas('grandes',espalha(225,.0125,.004,9),.098,.050,.0062,.0120,22,2,.0040,.0140,.010)
ondas('por fora',espalha(110,.0170,.012,9),.092,.046,.0070,.0065,22,1,.0110,.0180,.010)
f=[] # a frente: uma fileira nasce logo acima da testa e outra cobre a risca
for sobe_,quantos in((.004,19),(.014,15),(.030,11)):
    a=np.linspace(-.95,.95,quantos)+rng.normal(0,.03,quantos); z=LINHA(abs(a))+sobe_+rng.normal(0,.0016,quantos); d=np.stack([np.sin(a),-np.cos(a),np.zeros(quantos)],1)
    for _ in range(8): e=np.clip((z-C[2])/raio(un(d))[0],-.98,.98); d=np.c_[np.sin(a)*np.sqrt(1-e**2),-np.cos(a)*np.sqrt(1-e**2),e]
    f.append(d)
ondas('da frente',np.concatenate(f),.090,.050,.0060,.0120,20,2,.0030,.0120,.010)
def fios(n,de,ate,comp,larg,ergue,passos): # mechinhas deitadas na passagem da pele para o cabelo, e fios soltos
    d=espalha(n,.0012,de,ate); p,nn=casco(d); n=len(p); k=np.linspace(0,1,passos); dr=un(rumo(p,nn)+rng.normal(0,.35,(n,3))); dr=un(dr-nn*(dr*nn).sum(1)[:,None]); la=np.cross(dr,nn); cp=comp*rng.uniform(.6,1.2,n); s=rng.normal(0,.22,n)
    E=p[:,None]+dr[:,None]*(cp[:,None]*k)[...,None]+nn[:,None]*(.0016+(ergue*rng.uniform(.5,1.3,n))[:,None]*np.sin(k*2.3))[...,None]+la[:,None]*((s*cp)[:,None]*np.sin(k*3.4))[...,None]; ok=cabe(E,.010); E,nn,n=E[ok],nn[ok],int(ok.sum()); tg=un(np.gradient(E,axis=1)); no=np.repeat(nn[:,None],passos,1)
    guarda(E,larg*(1-.7*k**1.5)[None]*np.ones((n,1)),un(np.cross(tg,no)),no,rng.uniform(.45,.95,n)[:,None]*np.ones((1,passos)),rng.random(n),.2)
fios(480,-.001,.012,.0110,.0050,.0014,4); fios(150,.012,9,.024,.00045,.0150,5)
# ---- junta ao modelo
tot=0; X=[[] for _ in range(5)]
for a in saida: [X[k].append(a[k]+(tot if k==1 else 0)) for k in range(5)]; tot+=len(a[0])
v,tri,u0,u1,nv=[np.concatenate(x) for x in X]; cabeca=[G['nodes'][j]['name'] for j in G['skins'][0]['joints']].index('Head'); z2=novo(np.zeros((tot,2)),'VEC2'); z3=novo(np.zeros((tot,3)),'VEC3',mm=True)
G['materials'].append({'name':'M_Cabelo_Boris','doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.03,.02,.015,1],'metallicFactor':0,'roughnessFactor':.5}})
G['meshes'][0]['primitives'].append({'attributes':{'POSITION':novo(volta(v),'VEC3',mm=True),'NORMAL':novo(volta(nv),'VEC3'),'TEXCOORD_0':novo(u0,'VEC2'),'TEXCOORD_1':novo(u1,'VEC2'),'TEXCOORD_2':z2,'TEXCOORD_3':z2,'JOINTS_0':novo(np.tile([cabeca,0,0,0],(tot,1)),'VEC4',5123),'WEIGHTS_0':novo(np.tile([1.,0,0,0],(tot,1)),'VEC4')},'mode':4,'material':len(G['materials'])-1,'indices':novo(tri.reshape(-1,1),'SCALAR',5125,34963),'targets':[{'POSITION':z3,'NORMAL':z3} for _ in pr['targets']]})
B.extend(b'\0'*(-len(B)%4)); G['buffers']=[{'byteLength':len(B)}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(SAI,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+len(B),len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x4E4942)+bytes(B)); print('LOG',SAI,len(tri),'triângulos de cabelo',round((28+len(j)+len(B))/1e6,1),'MB')

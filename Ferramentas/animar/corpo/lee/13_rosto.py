# o rosto do Marcão do Mal: abre olhos e boca na malha dele, põe globo, cílio, dente e língua, e cria as 38 expressões (formas.py). Grava pasta/rosto.npz, que 15_junta.py põe nos três corpos
#   13_rosto.py pasta SK_Lee_velho.glb
# U1 da pele: x = quanto a luz atravessa ali (orelha, asa do nariz), y = o quanto está aberta para a luz
import sys,os,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import glb; from medidas import *; from formas import *
T=sys.argv[1]; rng=np.random.default_rng(43); Z=np.load(T+'/reduzida.npz'); F=glb.Abre(sys.argv[2]).imagem(4)/255.; R=F.shape[0]
def cor_uv(uv): q=(uv*R).astype(int); return F[np.clip(q[:,1],0,R-1),np.clip(q[:,0],0,R-1)]
luzcor=lambda uv:cor_uv(uv)@np.array([.3,.59,.11])
def normais(p,tri,g):
    f=np.cross(p[tri[:,1]]-p[tri[:,0]],p[tri[:,2]]-p[tri[:,0]]); a=np.zeros((g.max()+1,3))
    for k in range(3): np.add.at(a,g[tri[:,k]],f)
    return un(a)[g]
def separa(sel): # um ponto por canto de triângulo com a mesma foto
    v=Z['I'][sel].ravel(); u=Z['U'].reshape(-1,3,2)[sel].reshape(-1,2); _,pri,inv=np.unique(np.c_[v,np.round(u*65536).astype(int)],axis=0,return_index=True,return_inverse=True); v,u=v[pri],u[pri]; return dict(POSITION=Z['P'][v].astype(float),U0=u.astype(float),U1=np.stack([Z['fino'][v],Z['luz'][v]],1),w=Z['W'][v]),inv.reshape(-1,3)
CAB,ICAB=separa(Z['pele']==0); _,s_=np.unique(np.round(CAB['POSITION']*1e6),axis=0,return_inverse=True); CAB['n']=normais(CAB['POSITION'],ICAB,s_.ravel())
D,I=separa(Z['pele']==1)
# ---- o globo: encostado na frente do olho do modelo, redondo para fora e mais raso para o lado do nariz, onde fica a carne do canto
FRENTE=[]
for e in(0,1):
    x,y,z=D['POSITION'].T; m=(abs(x-IRIS[e][0])<.006)&(abs(z-IRIS[e][1])<.003)&(y<-.045); FRENTE.append(float(np.median(y[m]))-.0008); print('LOG globo',int(m.sum()),'pontos, frente',round(FRENTE[e],4))
def globo(x,z,e): dx=(x-IRIS[e][0])*(-1 if e==0 else 1); return FRENTE[e]+(22+12*np.tanh(dx/.004))*dx**2+33*(z-IRIS[e][1])**2 # dx cresce para fora do rosto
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
frente=lambda p:p[:,1]<-.030
def fina(a,b):
    c=(a+b)/2; L=np.linalg.norm(a-b,axis=1); lim=np.full(len(c),9.); f=frente(c)
    for ir in IRIS: r=np.hypot((c[:,0]-ir[0])/.031,(c[:,2]-ir[1])/.019); lim=np.where(f&(r<1),np.minimum(lim,.0013+.0018*r),lim)
    r=np.hypot((c[:,0]-X0)/.050,(c[:,2]-1.5535)/.026); lim=np.where(f&(r<1),np.minimum(lim,.0015+.0020*r),lim); return L>lim,np.full(len(c),.5)
for _ in range(3): print('LOG arestas partidas',parte(fina))
def zero(campo,onde):
    def f(a,b): x,y=campo(a),campo(b); s=((x<0)!=(y<0)); t=np.where(s,x/np.where(s,x-y,1),.5); t=np.clip(t,.02,.98); m=a*(1-t)[:,None]+b*t[:,None]; return s&onde(m)&frente(m),t
    return f
for e in(0,1):
    c=lambda p,e=e:np.minimum(ALTO[e](p[:,0])-p[:,2],p[:,2]-BAIXO[e](p[:,0])); dentro=lambda p,e=e:(p[:,0]>CANTO[e][0])&(p[:,0]<CANTO[e][1])&(abs(p[:,2]-IRIS[e][1])<.013)&(p[:,1]<-.045)
    parte(zero(lambda p:ALTO[e](p[:,0])-p[:,2],dentro)); parte(zero(lambda p:p[:,2]-BAIXO[e](p[:,0]),dentro)); m=D['POSITION'][I].mean(1); I=I[~((c(m)>0)&dentro(m))]
parte(zero(lambda p:p[:,2]-vinco(p[:,0]),lambda p:abs(p[:,0]-X0)<=LARGO+.0004))
# ---- as pálpebras assentam no globo: a pele em volta do olho fica sempre por fora dele
P=D['POSITION']; F_=frente(P)
for e in(0,1):
    x,z=P[:,0],P[:,2]; xx=np.clip(x,*CANTO[e]); fora=np.maximum(np.maximum(CANTO[e][0]-x,x-CANTO[e][1]),0); alto_=z-ALTO[e](xx); bai=BAIXO[e](xx)-z; dd=np.maximum(alto_,bai); m=F_&(dd>-.0004)&(dd<.0105)&(fora<.0070)
    beira_=globo(xx,z,e)-.00125-.10*np.maximum(dd,0); k=(1-ss(.0060,.0105,dd))*(1-ss(.0020,.0070,fora)); y=np.minimum(P[:,1],beira_); perto=dd<.0014; y=np.where(perto,beira_+(y-beira_)*.35,y); P[m,1]+=((y-P[:,1])*k)[m]
# ---- lábio de cima e lábio de baixo se separam: o que está na linha ganha uma cópia
no=abs(P[:,2]-vinco(P[:,0]))<1.5e-4; no&=(abs(P[:,0]-X0)<LARGO+.0004)&F_; c=P[I].mean(1); desce=(c[:,2]<vinco(c[:,0]))&frente(c)&(abs(c[:,0]-X0)<LARGO+.004); troca=np.arange(len(P)); q=np.unique(I[desce][no[I[desce]]]); troca[q]=len(P)+np.arange(len(q))
for k in D: D[k]=np.concatenate([D[k],D[k][q]])
t=I[desce]; I[desce]=np.where(no[t],troca[t],t); LADO=np.where(D['POSITION'][:,2]>=vinco(D['POSITION'][:,0]),1,-1); LADO[no.nonzero()[0]]=1; LADO[len(P):]=-1; print('LOG linha da boca',int(no.sum()),'pontos')
P=D['POSITION']; mv=lambda p,lado,**k:move(p,lado,globo,**k)
# ---- peças novas
PECAS={}
def poe(mat,pos,tri,uv,desl,uv1=None,nor=None,uv2=None):
    d=PECAS.setdefault(mat,dict(p=[],i=[],u=[],v=[],w2=[],n=[],m={k:[] for k in EXPR},t=0)); d['p'].append(pos); d['i'].append(np.asarray(tri,int)+d['t']); d['u'].append(uv); d['v'].append(np.zeros_like(uv) if uv1 is None else uv1); d['w2'].append(np.zeros_like(uv) if uv2 is None else uv2); d['n'].append(np.full((len(pos),3),np.nan) if nor is None else nor); d['t']+=len(pos)
    for k in EXPR: d['m'][k].append(desl[k])
def grade(a,b,vira=False):
    i=np.arange(a*b).reshape(a,b); q=np.stack([i[:-1,:-1],i[:-1,1:],i[1:,1:],i[1:,:-1]],-1).reshape(-1,4); t=np.concatenate([q[:,[0,1,2]],q[:,[0,2,3]]]); return t[:,::-1] if vira else t
nada=lambda n:{k:np.zeros((n,3)) for k in EXPR}
def junta(pos,tri,copia):
    global I
    n0=len(D['POSITION'])
    for k in D: D[k]=np.concatenate([D[k],pos if k=='POSITION' else D[k][copia]])
    I=np.concatenate([I,np.asarray(tri,int)+n0]); return n0
base=len(P); EXTRA=[]; ONDE=P.copy(); pele0=np.where(frente(ONDE))[0]; usa=np.zeros(base,bool); usa[np.unique(I)]=True; pele0=pele0[usa[pele0]]
def perto(xz,quem): q=ONDE[quem]; return quem[np.argmin((q[None,:,0]-xz[:,None,0])**2+(q[None,:,2]-xz[:,None,1])**2,1)]
def beira(sel): i=np.where(sel)[0]; o=i[np.argsort(ONDE[i,0])]; x=ONDE[o,0]; return o[np.r_[True,np.diff(x)>2e-5]]
for e in(0,1):
    a0,a1=CANTO[e]; xs=np.linspace(a0+.0003,a1-.0003,41); rumo_fora=-1 if e==0 else 1
    for borda,sinal in((ALTO[e],1),(BAIXO[e],-1)):
        b_=beira(usa&(abs(ONDE[:,2]-borda(ONDE[:,0]))<2e-4)&(ONDE[:,0]>a0)&(ONDE[:,0]<a1)&(ONDE[:,1]<-.045)); z=borda(xs); yb=np.interp(xs,ONDE[b_,0],ONDE[b_,1]); yg=globo(xs,z,e)
        L=[np.stack([xs,yb*(1-k)+(yg+.0014)*k-.0002*np.sin(np.pi*k),z+sinal*(-.00012+.0010*k*k)],1) for k in(0,.33,.67,1)]; pos=np.concatenate(L); cp=perto(np.stack([xs,z+sinal*.0010],1),pele0); n0=junta(pos,grade(4,41,sinal<0),np.tile(cp,4)); EXTRA.append((n0,mv(np.tile(L[0],(4,1)),np.ones(len(pos)),palp=np.full(len(pos),float(sinal))))); D['U1'][n0:]=[.5,.75]
        # cílios
        nc=84 if sinal>0 else 44; ini=.0055 if e else .0010; fim=.0010 if e else .0055; x=np.sort(rng.uniform(a0+ini,a1-fim,nc)); r0=np.stack([x,np.interp(x,xs,yb)+.0002,borda(x)],1); fora=(x-(a0+a1)/2)/(a1-a0)*2; comp=(.0066 if sinal>0 else .0034)*rng.uniform(.65,1.1,nc)*(.62+.38*np.sqrt(np.clip(1-fora**2,0,1))+.14*fora*rumo_fora)
        rumo=un(np.stack([fora*.60+rng.normal(0,.13,nc),-np.ones(nc),sinal*np.full(nc,-.10 if sinal>0 else .30)],1)); sobe=np.array([0,0,1.])*sinal; k=np.array([0.,.5,1.]); eixo=r0[:,None]+rumo[:,None]*(comp[:,None]*k)[...,None]+sobe*((comp[:,None]*.62*k**2.1)[...,None]); lg=np.array([1.,.7,.08])*.00010
        lat=un(np.cross(rumo,sobe)); v=np.concatenate([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],1).reshape(-1,3); f=np.concatenate([np.array([[a,a+1,a+4],[a,a+4,a+3]]) for a in range(2)]); tri=(f[None]+np.arange(nc)[:,None,None]*6).reshape(-1,3)
        des=mv(np.repeat(r0,6,0),np.ones(nc*6),palp=np.full(nc*6,float(sinal))); des={kk:vv.copy() for kk,vv in des.items()}; rel=v-np.repeat(r0,6,0)
        for nome,ang in(('eyeBlink',48 if sinal>0 else 4),('eyeSquint',8 if sinal>0 else -6),('eyeLookDown',22 if sinal>0 else 0),('eyeLookUp',-8 if sinal>0 else 0),('eyeWide',-7 if sinal>0 else 0)):
            a=np.radians(ang); des[nome+('Left' if e else 'Right')]+=np.stack([rel[:,0]*0,rel[:,1]*np.cos(a)-rel[:,2]*np.sin(a)-rel[:,1],rel[:,1]*np.sin(a)+rel[:,2]*np.cos(a)-rel[:,2]],1)
        poe('M_Pelo_Boris',v,tri,np.stack([np.repeat(rng.random(nc),6),np.tile(k,2*nc)],1),des,np.zeros((nc*6,2)),np.repeat(un(np.array([[0,-1,.35]])),nc*6,0))
    # globo: U0 = lugar em raios da íris; U1 = cm até a pálpebra de cima e a de baixo; U2.x = lado
    meia=np.sin(np.linspace(-1,1,33)*np.pi/2*.62)/np.sin(np.pi/2*.62); gx,gz=np.meshgrid(np.where(meia<0,IRIS[e][0]+meia*(IRIS[e][0]-a0+.005),IRIS[e][0]+meia*(a1+.005-IRIS[e][0])),IRIS[e][1]+np.linspace(-1,1,21)*.0125); x,z=gx.ravel(),gz.ravel(); y=globo(x,z,e); h=1e-4; nn=un(np.stack([(globo(x+h,z,e)-globo(x-h,z,e))/(2*h),-np.ones(len(x)),(globo(x,z+h,e)-globo(x,z-h,e))/(2*h)],1)); xx=np.clip(x,a0,a1)
    poe('M_Olho_Lee',np.stack([x,y,z],1),grade(21,33),np.stack([(x-IRIS[e][0])/R_IRIS,(z-IRIS[e][1])/R_IRIS],1),nada(len(x)),np.stack([(ALTO[e](xx)-z)*100,(z-BAIXO[e](xx))*100],1),nn,np.stack([np.full(len(x),float(e)),np.zeros(len(x))],1))
# o lábio dobra para dentro e a boca tem fundo
xs=np.linspace(X0-LARGO-.0002,X0+LARGO+.0002,45); fim={}; zc=float(vinco(X0)); cheio=np.sqrt(np.clip(1-((xs-X0)/LARGO)**2,0,1)); yb0={}
for lado in(1,-1):
    b_=beira(usa&(abs(ONDE[:,2]-vinco(ONDE[:,0]))<1.6e-4)&(abs(ONDE[:,0]-X0)<LARGO)&(LADO[:base]==lado)&(ONDE[:,1]<-.040)); yb=np.interp(xs,ONDE[b_,0],ONDE[b_,1]); yb0[lado]=yb; z=vinco(xs)
    L=[np.stack([X0+(xs-X0)*(1-.02*k),yb+dy*(.35+.65*cheio),z+lado*dz*cheio],1) for k,(dy,dz) in enumerate(((0,0),(.0022,.0004),(.0050,.0022),(.0066,.0100)))]; pos=np.concatenate(L); cp=perto(np.stack([X0+(xs-X0)*.93,z+lado*.0034*cheio],1),pele0[LADO[pele0]==lado]); n0=junta(pos,grade(4,45,lado<0),np.tile(cp,4))
    EXTRA.append((n0,mv(np.tile(L[0],(4,1)),np.full(len(pos),lado)))); D['U1'][n0:]=np.repeat([[.7,.7],[.7,.45],[.6,.25],[.5,.12]],45,0); fim[lado]=(L[-1],L[0]); forro=pos+np.array([0,.0005,lado*.0004]); poe('M_Boca',forro,grade(4,45,lado<0),np.stack([np.zeros(len(forro)),np.full(len(forro),.12)],1),mv(np.tile(L[0],(4,1)),np.full(len(pos),lado)))
YB=float((yb0[1][22]+yb0[-1][22])/2); YD=YB+.0092; print('LOG lábio no meio, y',round(YB,4)); ESC=1.16
fundo=[]; jj=[]
for lado,ks in((1,(0,1,2)),(-1,(2,1,0))):
    a=fim[lado][0]
    for k in ks: s=(0,.45,1)[k]; fundo.append(np.stack([X0+(a[:,0]-X0)*(1+.08*np.sin(np.pi*s)),a[:,1]*(1-s)+(YB+.062)*s,a[:,2]*(1-s)+(zc-.002+(.0030+lado*.0050)*cheio)*s+lado*.0085*cheio*np.sin(np.pi*s)],1)); jj.append(.42+.58*cheio if lado<0 else .42*(1-cheio))
pos=np.concatenate(fundo); m=mv(pos,np.ones(len(pos)),J_=np.concatenate(jj))
for lado,k in((1,0),(-1,5)):
    mm=mv(fim[lado][1],np.full(45,lado))
    for q in EXPR:
        m[q][k*45:k*45+45]=mm[q]
        if not q.startswith('jaw'):
            for n_,f_ in((1,.8),(2,.45)): j_=n_ if lado>0 else 5-n_; m[q][j_*45:j_*45+45]=mm[q]*f_
poe('M_Boca',pos,grade(6,45,True),np.stack([np.zeros(len(pos)),np.clip((pos[:,1]-YB)/.050,0,1)],1),m)
cabe=lambda pos:np.stack([X0+(pos[:,0]-X0)*ESC,YD+(pos[:,1]+.1038)*ESC,zc+.0002+(pos[:,2]-1.5880)*ESC],1); fundo_u=lambda pos:np.clip((pos[:,1]-YD-.001)/.052,0,1)
arcada=lambda x,y0:np.stack([x,y0+36*x**2],1); LARG=[.0086,.0068,.0076,.0070,.0068,.0098]
def dentes(cima):
    lado,y0=(1,-.1038) if cima else(-1,-.1012); zb=1.5852 if cima else 1.5872; t=np.linspace(0,.032,900); c=arcada(t,y0); S=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]; f=1 if cima else .78; jw=0. if cima else 1.
    for sg in(1,-1):
        s0=0
        for k,l in enumerate(LARG):
            l*=f; alt=(.0098,.0086,.0102,.0080,.0074,.0066)[k]*(1 if cima else .85); u,v=np.meshgrid(np.linspace(-1,1,7),np.linspace(0,1,5)); u,v=u.ravel(),v.ravel(); estreito=(.985-.10*v) if k!=2 else(.985-.10*v-.16*(1-v)**4); s=s0+l/2+u*l/2*estreito; x=np.interp(s,S,t); q=arcada(x,y0); tg=un(np.stack([np.ones(len(x)),72*x],1)); nx=np.stack([tg[:,1],-tg[:,0]],1)
            bojo=.0012*(1-abs(u)**3.2)*(1-.75*(1-v)**6)-.0018*(1-v)**9-.0006*abs(u)**8; q=q+nx*(bojo+rng.normal(0,.00005))[:,None]; pta=(.0007*abs(u)**4+(.0006 if k==1 else -.0007*(1-abs(u)) if k==2 else 0))*(1-v)**2; pos=np.stack([X0+q[:,0]*sg,q[:,1],zb+lado*(pta+alt*v)],1); s0+=l; pos=cabe(pos)
            poe('M_Boca',pos,grade(5,7,(sg>0)==cima),np.stack([np.ones(35),fundo_u(pos)],1),mv(pos,np.ones(35),J_=np.full(35,jw)),np.stack([v,np.full(35,rng.random())],1))
    x=np.linspace(-.029,.029,31); v=np.linspace(0,1,4); X,V=np.meshgrid(x,v); X,V=X.ravel(),V.ravel(); q=arcada(X,y0); q[:,1]+=.0025*V*(0 if cima else 1)-.0008*np.sin(np.pi*np.clip(V*1.1+.12,0,1)); den=abs(np.sin(np.cumsum(np.ones(31))*.62)); alt=.0078 if cima else .0060; pos=cabe(np.stack([X0+q[:,0],q[:,1],zb+lado*(alt+.0010*np.tile(den,4)*(1-V)+(.010 if cima else .0065)*V)],1))
    poe('M_Boca',pos,grade(4,31,not cima),np.stack([np.full(len(X),2.),fundo_u(pos)],1),mv(pos,np.ones(len(X)),J_=np.full(len(X),jw)))
dentes(True); dentes(False)
a,h=np.meshgrid(np.linspace(0,2*np.pi,21),np.linspace(0,np.pi/2,7)); a,h=a.ravel(),h.ravel(); pos=cabe(np.stack([X0+.0165*np.cos(a)*np.sin(h),-.076+.0225*np.sin(a)*np.sin(h),1.5768+.0065*np.cos(h)-.0016*np.exp(-(np.cos(a)*np.sin(h)/.16)**2)*np.cos(h)],1)); poe('M_Boca',pos,grade(7,21),np.stack([np.full(len(a),3.),fundo_u(pos)],1),mv(pos,np.ones(len(a)),J_=np.ones(len(a))))
# ---- sobrancelha em fios, só onde a foto é escura
T0=I[(I<base).all(1)]; c=ONDE[T0].mean(1); fn=np.cross(ONDE[T0[:,1]]-ONDE[T0[:,0]],ONDE[T0[:,2]]-ONDE[T0[:,0]]); area=np.linalg.norm(fn,axis=1)/2; fn=un(fn)
sob=lambda p:(p[:,2]>1.6415)&(p[:,2]<1.6620)&(abs(p[:,0]-X0)>.013)&(abs(p[:,0]-X0)<.073)
t=np.where(sob(c)&(fn[:,1]<-.12)&frente(c))[0]; n=int(area[t].sum()*1e6*1.5); q=rng.choice(t,n,p=area[t]/area[t].sum()); u=rng.random((n,2)); u=np.where((u.sum(1)>1)[:,None],1-u,u); bw=np.c_[1-u.sum(1),u]; p=np.einsum('ni,nij->nj',bw,ONDE[T0[q]]); lz=luzcor(np.einsum('ni,nij->nj',bw,D['U0'][:base][T0[q]])); ok=sob(p)&(rng.random(n)<1-ss(.20,.34,lz)); p,no_=p[ok],fn[q[ok]]; n=len(p); ax=abs(p[:,0]-X0)
r=np.stack([np.sign(p[:,0]-X0)*(.45+.90*ss(.016,.034,ax)),p[:,0]*0,.75-.95*ss(.018,.060,ax)],1)+rng.normal(0,.15,(n,3)); r=un(r-no_*(r*no_).sum(1)[:,None]); Lc=.0058*rng.uniform(.65,1.12,n); k=np.array([0.,.5,1.]); eixo=p[:,None]+r[:,None]*(Lc[:,None]*k)[...,None]+no_[:,None]*((Lc[:,None]*.10*np.sin(k*2.2))[...,None]+.00012); lat=un(np.cross(r,no_)); lg=np.array([1.,.80,.06])*.000085
v=np.stack([eixo-lat[:,None]*lg[None,:,None],eixo+lat[:,None]*lg[None,:,None]],2).reshape(-1,3); f=np.array([[0,1,3],[0,3,2],[2,3,5],[2,5,4]]); tri=(f[None]+np.arange(n)[:,None,None]*6).reshape(-1,3); raiz=np.repeat(p,6,0)
poe('M_Pelo_Boris',v,tri,np.stack([np.repeat(rng.random(n),6),np.tile(np.repeat(k,2),n)],1),mv(raiz,np.ones(len(raiz))),np.zeros((n*6,2)),un(np.repeat(no_,6,0)+np.tile(np.array([-.45,.45]*3),n)[:,None]*np.repeat(lat,6,0))); print('LOG fios de sobrancelha',n)
# ---- formas da pele e as normais
limpa=lambda a:np.where(np.linalg.norm(a,axis=1,keepdims=True)<4e-5,0.,a)
P=D['POSITION']; LADO=np.r_[LADO[:base],np.zeros(len(P)-base)]; des=mv(ONDE,LADO[:base]); des={k:np.concatenate([v,np.zeros((len(P)-base,3))]) for k,v in des.items()}
for n0,m in EXTRA:
    for k in EXPR: des[k][n0:n0+len(m[k])]=m[k]
des={k:limpa(v) for k,v in des.items()}
_,sol=np.unique(np.c_[np.round(P*2e5),LADO*(abs(P[:,2]-vinco(P[:,0]))<3e-4)*(abs(P[:,0]-X0)<LARGO+.001)*(P[:,1]<-.030),np.arange(len(P))>=base],axis=0,return_inverse=True); sol=sol.ravel()
_,mesmo=np.unique(np.round(P*2e5),axis=0,return_inverse=True); mesmo=mesmo.ravel(); anda=np.concatenate([des[k] for k in EXPR],1); media=np.zeros((mesmo.max()+1,anda.shape[1])); np.add.at(media,mesmo,anda); media/=np.bincount(mesmo)[:,None]; solta=np.linalg.norm(anda-media[mesmo],axis=1)>2e-5
AFASTA=np.zeros((len(P),3)); AFASTA[solta]=un(((anda-media[mesmo])[solta].reshape(-1,len(EXPR),3)*np.linspace(1,.3,len(EXPR))[:,None]).sum(1)+1e-12)*4e-5; print('LOG descolados',int(solta.sum())) # quem anda diferente no mesmo lugar começa 0,04 mm afastado, para o Unreal não soldar os dois lábios
n0=normais(P,I,sol); dn={k:np.where(np.linalg.norm(des[k],axis=1,keepdims=True)>0,normais(P+des[k],I,sol)-n0,0.) for k in EXPR}
mexe=np.zeros(len(P),bool); [np.logical_or(mexe,abs(des[k]).max(1)>0,out=mexe) for k in EXPR]; viva=mexe[I].any(1); print('LOG pele viva',int(viva.sum()),'parada',int((~viva).sum()),'triângulos')
SAI={}
def guarda(nome,p,n,u0,u1,u2,w,tri,m=None,mn=None): SAI.update({nome+'_p':p,nome+'_n':n,nome+'_u0':u0,nome+'_u1':u1,nome+'_u2':u2,nome+'_i':tri} | ({} if w is None else {nome+'_w':w}) | ({} if m is None else {nome+'_m':np.stack([m[k] for k in EXPR]).astype('f4'),nome+'_mn':np.stack([mn[k] for k in EXPR]).astype('f4')}))
for nome,sel in(('pele',viva),('nuca',~viva)):
    us=np.unique(I[sel]); mapa=np.full(len(P),-1); mapa[us]=np.arange(len(us)); guarda(nome,(P+AFASTA)[us],n0[us],D['U0'][us],D['U1'][us],np.zeros((len(us),2)),D['w'][us],mapa[I[sel]],{k:v[us] for k,v in des.items()} if nome=='pele' else None,{k:v[us] for k,v in dn.items()} if nome=='pele' else None); print('LOG',nome,len(us),'pontos')
guarda('cabelo',CAB['POSITION'],CAB['n'],CAB['U0'],CAB['U1'],np.zeros((len(CAB['n']),2)),CAB['w'],ICAB)
for mat in('M_Olho_Lee','M_Boca','M_Pelo_Boris'):
    d=PECAS[mat]; p=np.concatenate(d['p']); tri=np.concatenate(d['i']); m={k:limpa(np.concatenate(v)) for k,v in d['m'].items()}; gg=np.arange(len(p)); a=normais(p,tri,gg); n=np.concatenate(d['n']); dada=~np.isnan(n[:,0]); n=np.where(dada[:,None],n,a); mn={k:np.where(np.linalg.norm(m[k],axis=1,keepdims=True)>0,(normais(p+m[k],tri,gg)-a)*(~dada)[:,None],0.) for k in EXPR}
    guarda(mat,p,n,np.concatenate(d['u']),np.concatenate(d['v']),np.concatenate(d['w2']),None,tri,None if mat=='M_Olho_Lee' else m,None if mat=='M_Olho_Lee' else mn); print('LOG',mat,len(p),'pontos',len(tri),'triângulos')
np.savez(T+'/rosto.npz',frente=np.array(FRENTE),**SAI)

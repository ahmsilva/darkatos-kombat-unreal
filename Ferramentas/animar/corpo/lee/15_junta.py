# põe o rosto novo (13_rosto.py) nos corpos do Marcão do Mal e refaz o que faltava no corpo: gola limpa, mãos com dedos no lugar do punho fundido, ossos de torção no braço, pontas da faixa soltas e pesos macios nas juntas
#   15_junta.py pasta SK_Lee_velho.glb entrada.glb saida.glb     (a cor do primeiro diz o que é pele, pano e faixa; o portão 6 e o 8 têm a mesma malha com outra foto)
import sys,os,json,copy,numpy as np
from scipy.spatial import cKDTree
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import glb; from formas import EXPR,un; ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
T,VELHO,ENTRA,SAI=sys.argv[1:5]; A=glb.Abre(ENTRA); G=copy.deepcopy(A.G); NOS=G['nodes']; Js=list(G['skins'][0]['joints']); nm=[NOS[j]['name'] for j in Js]; pai={c:i for i,x in enumerate(NOS) for c in x.get('children',[])}
def lugar(i): t=np.array(NOS[i].get('translation',(0,0,0)),float); return t+(lugar(pai[i]) if i in pai else 0) # os ossos parados não têm giro
H={x['name']:glb.vira(lugar(i)[None])[0] for i,x in enumerate(NOS)}
p0=A.G['meshes'][0]['primitives'][0]; at=p0['attributes']; D=dict(P=glb.vira(A.ler(at['POSITION'])),N=glb.vira(A.ler(at['NORMAL'])),U=A.ler(at['TEXCOORD_0']).astype(float),w=A.pesos(at)); I=A.ler(p0['indices']).reshape(-1,3).astype(int)
F=glb.Abre(VELHO).imagem(1)/255.; q=np.clip((D['U']*F.shape[0]).astype(int),0,F.shape[0]-1); D['C']=F[q[:,1],q[:,0]]
def solda(): _,um,ju=np.unique(np.round(D['P']*1e5),axis=0,return_index=True,return_inverse=True); return um,ju.ravel()
def parte(corta):
    global I
    E=np.sort(np.concatenate([I[:,[0,1]],I[:,[1,2]],I[:,[2,0]]]),1); E,inv=np.unique(E,axis=0,return_inverse=True); inv=inv.ravel().reshape(3,-1).T
    s,t=corta(D['P'][E[:,0]],D['P'][E[:,1]]); idx=np.full(len(E),-1); n0=len(D['P']); idx[s]=n0+np.arange(s.sum()); e,t=E[s],t[s][:,None]
    for k in D: D[k]=np.concatenate([D[k],D[k][e[:,0]]*(1-t)+D[k][e[:,1]]*t])
    m=idx[inv]; toca=(m>=0).any(1); novos=[]
    for (i,j,k),(p,q,r) in zip(I[toca],m[toca]):
        while not(p>=0 and (q>=0 or r<0)): i,j,k,p,q,r=j,k,i,q,r,p
        novos+=[(i,p,k),(p,j,k)] if q<0 else [(p,j,q),(i,p,q),(i,q,k)] if r<0 else [(i,p,r),(p,j,q),(r,q,k),(p,q,r)]
    I=np.concatenate([I[~toca],np.array(novos,int).reshape(-1,3)])
def zero(campo,onde):
    def f(a,b): x,y=campo(a),campo(b); s=((x<0)!=(y<0)); t=np.clip(np.where(s,x/np.where(s,x-y,1),.5),.02,.98); return s&onde(a*(1-t)[:,None]+b*t[:,None]),t
    return f
def grade(a,b,vira=False): # b fecha a volta
    i=np.arange(a*b).reshape(a,b); j=np.roll(i,-1,1); t=np.concatenate([np.stack([i[:-1],j[:-1],j[1:]],-1).reshape(-1,3),np.stack([i[:-1],j[1:],i[1:]],-1).reshape(-1,3)]); return t[:,::-1] if vira else t
def junta(P,tri,U,w):
    global I
    n0=len(D['P']); novo=dict(P=P,N=np.zeros_like(P),U=U,w=w,C=np.zeros((len(P),3)))
    for k in D: D[k]=np.concatenate([D[k],novo[k]])
    I=np.concatenate([I,np.asarray(tri,int)+n0]); return n0
# ---- lascas soltas e o resto do rosto antigo
um,ju=solda(); t=ju[I]; e=np.concatenate([t[:,[0,1]],t[:,[1,2]]]); _,l=connected_components(coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(len(um),)*2),False); tam=np.bincount(l)[l[t[:,0]]]; c=D['P'][I].mean(1); cor=D['C'][I].mean(1); eixo=np.array([0,.01]); rr=np.hypot(c[:,0],c[:,1]-eixo[1])
fora=(tam<20)|((c[:,2]>1.488)&(c[:,2]<1.62)&(rr<.100)&(cor[:,0]>.33)&(cor[:,0]>1.35*cor[:,1]))|((c[:,2]>1.497)&(c[:,2]<1.60)&(rr<.090)&(abs(np.arctan2(c[:,0],-(c[:,1]-.01)))<np.radians(135))&(cor[:,0]>1.10*cor[:,1])); I=I[~fora]; print('LOG tirados da gola',int(fora.sum()),'triângulos')
# ---- gola: corta em curva lisa e põe uma dobra de pano
NT=72; th=np.linspace(0,2*np.pi,NT,endpoint=False); th=np.where(th>np.pi,th-2*np.pi,th); zc=1.4845+.047*ss(np.radians(18),np.radians(95),abs(th))+.030*ss(np.radians(74),np.radians(112),abs(th)); dire=np.stack([np.sin(th),-np.cos(th)],1)
z_tri=D['P'][I][:,:,2]; perto=(z_tri.max(1)>1.44)&(z_tri.min(1)<1.60)&(np.hypot(D['P'][I][:,:,0],D['P'][I][:,:,1]-eixo[1]).min(1)<.11); TR=D['P'][I[perto]]
def raio(o,d): # primeira batida
    a,e1,e2=TR[:,0],TR[:,1]-TR[:,0],TR[:,2]-TR[:,0]; h=np.cross(d,e2); det=(e1*h).sum(1); det=np.where(abs(det)<1e-12,1e-12,det); s=o-a; u=(s*h).sum(1)/det; q=np.cross(s,e1); v=(q@d)/det; k=(e2*q).sum(1)/det; ok=(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)&(k>.02); return k[ok].min() if ok.any() else np.nan
rc=np.array([np.nanmin([raio(np.array([eixo[0],eixo[1],z_-dz]),np.array([d[0],d[1],0.])) for dz in(.002,.005,.008)] or [np.nan]) for z_,d in zip(zc,dire)]); rc=np.where(rc>.085,np.nan,rc); ok=~np.isnan(rc); o_=np.argsort(th); xs=np.r_[th[o_][ok[o_]]-2*np.pi,th[o_][ok[o_]],th[o_][ok[o_]]+2*np.pi]; rc=np.interp(th,xs,np.tile(rc[o_][ok[o_]],3))
pe=np.load(T+'/rosto.npz'); pe=np.concatenate([pe['pele_p'],pe['nuca_p']]); ap=np.arctan2(pe[:,0],-(pe[:,1]-eixo[1])); rp=np.hypot(pe[:,0],pe[:,1]-eixo[1])
for i in range(NT):
    k=(abs(((ap-th[i]+np.pi)%(2*np.pi))-np.pi)<np.radians(5))&(pe[:,2]>zc[i]-.014)&(pe[:,2]<zc[i]+.008)&(rp<.080) # o pescoço cabe dentro da gola; na frente é o queixo que fica por cima
    if np.radians(52)<abs(th[i])<np.radians(125) and k.any(): rc[i]=max(rc[i],rp[k].max()+.0035)
f=np.fft.rfft(rc); f[8:]=0; rc=np.fft.irfft(f,NT); print('LOG gola raio cm',(rc[::9]*100).round(1),'sem batida',int((~ok).sum()))
ang=lambda p:np.arctan2(p[:,0],-(p[:,1]-eixo[1])); xo=np.sort(th); RC=lambda a:np.interp(a,xo,rc[np.argsort(th)],period=2*np.pi); ZC=lambda a:np.interp(a,xo,zc[np.argsort(th)],period=2*np.pi)
pano=lambda p:(p[:,2]>1.46)&(p[:,2]<1.60)&(np.hypot(p[:,0],p[:,1]-eixo[1])<RC(ang(p))+.012)&(abs(ang(p))<np.radians(100))
parte(zero(lambda p:p[:,2]-ZC(ang(p)),pano)); c=D['P'][I].mean(1); I=I[~(pano(c)&(c[:,2]>ZC(ang(c))))]
PERFIL=np.array([(-.0022,-.0120),(-.0012,-.0040),(.0020,-.0042),(.0033,-.0012),(.0034,.0022),(.0020,.0050),(-.0006,.0058),(-.0030,.0042),(-.0058,-.0040),(-.0100,-.0170),(-.0260,-.0230)])
enche=ss(np.radians(48),np.radians(72),abs(th)) # nos lados o pano vai até a parede de dentro do colete, para não sobrar fresta
gola=np.concatenate([np.stack([dire[:,0]*(rc+a),eixo[1]+dire[:,1]*(rc+a),zc+b],1) for a,b in [(e_*enche-.0022*(1-enche),f_*enche-.0120*(1-enche)) for e_,f_ in((.019,-.0170),(.0105,-.0085))]+[(np.where(enche>.5,.0036,a) if j<3 else a,b) for j,(a,b) in enumerate(PERFIL)]]+[np.stack([dire[:,0]*.006,eixo[1]+dire[:,1]*.006,zc*0+1.462],1)]); verde=(D['C'][:,1]>1.5*D['C'][:,0])&(D['P'][:,2]>1.45)&(D['P'][:,2]<1.482)&(D['P'][:,1]<-.02); k=np.where(verde)[0]; k=k[np.argmin(np.linalg.norm(D['P'][k]-[.022,-.052,1.470],axis=1))]; uv0=D['U'][k]
uvg=np.concatenate([np.stack([uv0[0]+.005*np.cos(th),uv0[1]+.005*np.sin(th)*(1-.05*j)],1) for j in range(len(PERFIL)+3)]); us=np.unique(I); us=us[(D['P'][us,2]>1.44)&(D['P'][us,2]<1.60)]; dd,vz=cKDTree(D['P'][us]).query(gola,8); pw=1/(dd+.004); wg=(D['w'][us][vz]*pw[...,None]).sum(1)/pw.sum(1)[:,None]; ngola=junta(gola,grade(len(PERFIL)+3,NT),uvg,wg)
# ---- mãos: sai o punho fundido, entra a mão com dedos (Marcao_Master.blend), saindo de dentro da atadura
M2=np.load(T+'/maos.npz'); gs=list(M2['gs']); b2={str(k):(h,t_) for k,h,t_ in zip(M2['bn'],M2['bh'],M2['bt'])}; CORTE=.012; ESC=1.06; MAO=[]; PULSO={}
def braco(p,L): s=1 if L=='Left' else -1; return (p[:,0]*s>.27)&(p[:,2]<1.12)&(p[:,2]>.78)
def gira(a,b): v=np.cross(a,b); c_=a@b; K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]); return np.eye(3)+K+K@K/(1+c_)
for L in('Left','Right'):
    E,M=H[L+'ForeArm'],H[L+'Hand']; d=(M-E)/np.linalg.norm(M-E); m=braco(D['P'],L); s=(D['P']-M)@d; k=m&(s>-.030)&(s<.010); q=D['P'][k]-M-np.outer(s[k],d); u1=un(np.cross(d,[0,1.,0])); u2=np.cross(d,u1); qa,qb=q@u1,q@u2; meio=u1*(np.percentile(qa,3)+np.percentile(qa,97))/2+u2*(np.percentile(qb,3)+np.percentile(qb,97))/2; M1=M+meio; print('LOG',L,'pulso no meio da atadura',M1.round(4),'andou mm',(np.linalg.norm(meio)*1000).round(1))
    d=(M1-E)/np.linalg.norm(M1-E); campo=lambda p,M1=M1,d=d:(p-M1)@d-CORTE; parte(zero(campo,lambda p,L=L:braco(p,L))); c=D['P'][I].mean(1); I=I[~(braco(c,L)&(campo(c)>0))]; PULSO[L]=(M1,d); H[L+'Hand']=M1
    # a boca da atadura vira para dentro
    i=np.unique(I); i=i[braco(D['P'][i],L)&(abs(campo(D['P'][i]))<2e-4)]; q=D['P'][i]-M1; u1=un(np.cross(d,[0,1.,0])); u2=np.cross(d,u1); a=np.arctan2(q@u2,q@u1); o_=np.argsort(a); a,q,i=a[o_],q[o_],i[o_]; NB=40; an=np.linspace(-np.pi,np.pi,NB,endpoint=False); r_=np.interp(an,a,np.hypot(q@u1,q@u2),period=2*np.pi); pt=lambda r,s_:M1+np.outer(np.cos(an)*r,u1)+np.outer(np.sin(an)*r,u2)+d*(CORTE+s_)
    kU=i[np.argmin(abs(((a[None]-an[:,None]+np.pi)%(2*np.pi))-np.pi),1)]; anel=np.concatenate([pt(r_*1.0,-.0005),pt(r_*.985,.0016),pt(r_*.90,.0010),pt(r_*.72,-.008),pt(r_*.55,-.026)]); ub=D['U'][kU]; cu=np.median(ub,0); junta(anel,grade(5,NB,L=='Left'),np.concatenate([cu+(np.clip(ub-cu,-.012,.012))*f_ for f_ in(1,.9,.8,.7,.6)]),np.tile(D['w'][kU],(5,1)))
    # a mão
    h2=b2[L+'Hand'][0]; e2=b2[L+'ForeArm'][0]; Rm=gira((h2-e2)/np.linalg.norm(h2-e2),d); leva=lambda x,h2=h2,Rm=Rm,M1=M1:(x-h2)@Rm.T*ESC+M1; lado=(M2['v'][:,0]>0)==(L=='Left'); q=leva(M2['v'][lado])-M1; s=q@d; k=(s>-.008)&(s<.014)&(M2['W'][lado][:,[i for i,b in enumerate(gs) if b in(L+'Hand',L+'ForeArmTwist')]].sum(1)>.8); qa,qb=q[k]@u1,q[k]@u2; meio=u1*(np.percentile(qa,3)+np.percentile(qa,97))/2+u2*(np.percentile(qb,3)+np.percentile(qb,97))/2; print('LOG mão centrada, mm',(np.linalg.norm(meio)*1000).round(1),'largura',np.ptp(qa).round(3),np.ptp(qb).round(3),'atadura',np.ptp(r_*np.cos(an)).round(3),np.ptp(r_*np.sin(an)).round(3)); leva=lambda x,h2=h2,Rm=Rm,M1=M1-meio:(x-h2)@Rm.T*ESC+M1; MAO.append((L,lado,leva,Rm))
    for b in b2:
        if b.startswith(L+'Hand') and b!=L+'Hand': H[b]=leva(b2[b][0][None])[0]
    H[L+'ForeArmTwist']=E*.5+M1*.5; H[L+'ArmTwist']=H[L+'Arm']*.65+E*.35
H['LeftEye'],H['RightEye']=[np.array([ir[0],-.050,ir[1]]) for ir in((.0433,1.632),(-.038,1.631))]
FAIXA={'FaixaA':[(.187,-.018,.988),(.199,-.030,.957),(.207,-.036,.925),(.215,-.041,.894)],'FaixaB':[(.188,.004,.988),(.203,.006,.955),(.214,.005,.919),(.226,.001,.884)]}
for f_,ps in FAIXA.items():
    for j in range(3): H[f'{f_}{j+1}']=np.array(ps[j])
# ---- ossos novos
def osso(n,p): NOS.append({'name':n,'translation':[0,0,0]}); i=len(NOS)-1; k=next(j for j,x in enumerate(NOS) if x['name']==p); NOS[k]['children']=NOS[k].get('children',[])+[i]; pai[i]=k; Js.append(i); nm.append(n)
for L in('Left','Right'):
    osso(L+'ArmTwist',L+'Arm'); osso(L+'ForeArmTwist',L+'ForeArm')
    for d_ in('Thumb','Index','Middle','Ring','Pinky'):
        for j in(1,2,3): osso(f'{L}Hand{d_}{j}',L+'Hand' if j==1 else f'{L}Hand{d_}{j-1}')
osso('LeftEye','Head'); osso('RightEye','Head')
for f_ in FAIXA:
    for j in(1,2,3): osso(f'{f_}{j}','Hips' if j==1 else f'{f_}{j-1}')
for i,x in enumerate(NOS):
    if i in pai and NOS[pai[i]]['name'] in H and x['name'] in H and x['name']!='Hips' and NOS[pai[i]]['name']!='Armature': x['translation']=glb.volta((H[x['name']]-H[NOS[pai[i]]['name']])[None])[0].astype(float).tolist()
NJ=len(Js); D['w']=np.pad(D['w'],((0,0),(0,NJ-D['w'].shape[1]))); o=nm.index
# ---- pesos: macios em volta das juntas, sem mexer no meio dos ossos
us=np.unique(I); mapa=np.full(len(D['P']),-1); mapa[us]=np.arange(len(us)); D={k:v[us] for k,v in D.items()}; I=mapa[I]; um,ju=solda(); X=D['P'][um]; w=D['w'][um]; t=ju[I]; e=np.unique(np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1),axis=0); e=e[e[:,0]!=e[:,1]]; g=np.maximum(np.bincount(e.ravel(),minlength=len(X)),1)
viz=coo_matrix((np.ones(2*len(e)),(np.r_[e[:,0],e[:,1]],np.r_[e[:,1],e[:,0]])),(len(X),)*2).tocsr(); k=np.zeros(len(X))
for n_,r_ in(('Arm',.13),('ForeArm',.10),('UpLeg',.15),('Leg',.12),('Foot',.09)):
    for L in('Left','Right'): k=np.maximum(k,1-ss(.45*r_,r_,np.linalg.norm(X-H[L+n_],axis=1)))
antes=w.copy()
for _ in range(5): w=w+.55*k[:,None]*(viz@w/g[:,None]-w)
print('LOG pesos amaciados em',int((k>0).sum()),'pontos, mudança média',round(float(abs(w-antes).sum(1)[k>0].mean()/2),3))
def torce(w,X,L): # reparte braço e antebraço com os ossos de torção, e a mão entra aos poucos no pulso
    E,(M1,d)=H[L+'ForeArm'],PULSO[L]; B=H[L+'Arm']; c=np.clip(((X-E)@(M1-E))/((M1-E)@(M1-E)),0,1.2); f=w[:,o(L+'ForeArm')]+w[:,o(L+'Hand')]; h=ss(-.045,.034,(X-M1)@d)*(f>0); w[:,o(L+'Hand')]=f*h; r=f*(1-h); tw=ss(.12,.86,c); w[:,o(L+'ForeArm')],w[:,o(L+'ForeArmTwist')]=r*(1-tw),r*tw
    c=np.clip(((X-B)@(E-B))/((E-B)@(E-B)),0,1); f=w[:,o(L+'Arm')].copy(); tw=1-ss(.18,.80,c); w[:,o(L+'Arm')],w[:,o(L+'ArmTwist')]=f*(1-tw),f*tw; return w
for L in('Left','Right'): w=torce(w,X,L)
co=D['C'][um]; verm=(co[:,0]>.33)&(co[:,1]<.42*co[:,0])&(X[:,0]>.180)&(X[:,2]<.992)&(X[:,2]>.875)
for f_,sel in(('FaixaA',X[:,1]<-.0135),('FaixaB',X[:,1]>=-.0135)):
    z=np.array([p[2] for p in FAIXA[f_]]); m=verm&sel; s=np.interp(-X[:,2],-z,[0,1,2,3]); pt=np.zeros((len(X),4)); pt[:,0]=1-ss(0,1.2,s)
    for j in range(3): pt[:,j+1]=np.clip(1-abs(s-(j+.5)),0,1)*(1-pt[:,0])
    pt[:,1]+=np.where(s<.5,(1-pt.sum(1)),0); pt[:,3]+=np.where(s>2.5,(1-pt.sum(1)),0); pt/=pt.sum(1)[:,None]; w[m]*=pt[m][:,:1]; w[np.ix_(m,[o(f'{f_}{j}') for j in(1,2,3)])]=pt[m][:,1:]; print('LOG',f_,int(m.sum()),'pontos')
D['w']=w[ju]
f=np.cross(D['P'][I[:,1]]-D['P'][I[:,0]],D['P'][I[:,2]]-D['P'][I[:,0]]); nn=np.zeros((len(um),3)); [np.add.at(nn,ju[I[:,j]],f) for j in range(3)]; nn=un(nn)[ju]; sem=np.linalg.norm(D['N'],axis=1)<.5; D['N']=np.where(sem[:,None],nn,un(D['N']))
# ---- grava
g=glb.Grava(); COR={'M_Olho_Lee':[.75,.72,.70,1],'M_Boca':[.55,.42,.36,1],'M_Pelo_Boris':[.02,.015,.01,1],'M_Mao_Lee':[.42,.22,.13,1],'M_Cabelo_Lee':None}
def quatro(w): j=np.argsort(-w,1)[:,:4]; q=np.take_along_axis(w,j,1); q=np.where(q<.004,0,q); q/=q.sum(1)[:,None]; return np.where(q>0,j,0),q
def prim(p,n,u,w,tri,mat,m=None,mn=None):
    j,q=quatro(w); z=None if m is not None else g.poe(np.zeros((len(p),3)),'VEC3',mm=True)
    return {'attributes':{'POSITION':g.poe(glb.volta(p),'VEC3',mm=True),'NORMAL':g.poe(glb.volta(n),'VEC3'),**{f'TEXCOORD_{i}':g.poe(x,'VEC2') for i,x in enumerate(u)},'JOINTS_0':g.poe(j,'VEC4',5123),'WEIGHTS_0':g.poe(q,'VEC4')},'mode':4,'material':mat,'indices':g.poe(tri.reshape(-1,1),'SCALAR',5125,34963),'targets':[{'POSITION':z,'NORMAL':z} for _ in EXPR] if m is None else [{'POSITION':g.poe(glb.volta(a),'VEC3',mm=True),'NORMAL':g.poe(glb.volta(b),'VEC3')} for a,b in zip(m,mn)]}
def material(n):
    x=copy.deepcopy(G['materials'][1]) if COR[n] is None else {'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':COR[n],'metallicFactor':0,'roughnessFactor':.5}}; x['name']=n; G['materials'].append(x); return len(G['materials'])-1
zu=np.zeros((len(D['P']),2)); prims=[prim(D['P'],D['N'],[D['U'],zu,zu],D['w'],I,0)]; print('LOG corpo',len(D['P']),'pontos',len(I),'triângulos')
Z=np.load(T+'/rosto.npz')
for k in('pele','nuca','cabelo','M_Olho_Lee','M_Boca','M_Pelo_Boris'):
    p=Z[k+'_p']; w=np.pad(Z[k+'_w'],((0,0),(0,NJ-25))) if k+'_w' in Z else np.zeros((len(p),NJ))
    if k+'_w' not in Z: w[:,o('Head')]=1
    prims.append(prim(p,Z[k+'_n'],[Z[k+'_u0'],Z[k+'_u1'],Z[k+'_u2']],w,Z[k+'_i'],1 if k in('pele','nuca') else material('M_Cabelo_Lee' if k=='cabelo' else k),*((Z[k+'_m'],Z[k+'_mn']) if k+'_m' in Z else ())))
ps,ns,us_,ws,ts=[],[],[],[],[]; n0=0
for L,lado,leva,Rm in MAO:
    tr=M2['t'][lado[M2['lv'][M2['t'][:,0]]]]; ch=np.unique(tr); de=np.full(len(M2['lv']),-1); de[ch]=np.arange(len(ch)); v=M2['lv'][ch]; k=np.c_[v,np.round(M2['uv'][ch]*65536),np.round(M2['n'][ch]*200)]; _,pri,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); v,c_=v[pri],ch[pri]; p=leva(M2['v'][v]); w=np.zeros((len(p),NJ))
    for a,b in enumerate(gs):
        if b.startswith(L) and M2['W'][:,a].any(): w[:,o(b) if b in nm else o(L+'Hand')]+=M2['W'][v,a]
    w/=w.sum(1)[:,None]; (M1,d)=PULSO[L]; s=(p-M1)@d; f=w[:,o(L+'Hand')]+w[:,o(L+'ForeArmTwist')]+w[:,o(L+'ForeArm')]; h=ss(-.045,.034,s); c=1+s/np.linalg.norm(M1-H[L+'ForeArm']); tw=ss(.12,.86,c); w[:,o(L+'Hand')],w[:,o(L+'ForeArmTwist')],w[:,o(L+'ForeArm')]=f*h,f*(1-h)*tw,f*(1-h)*(1-tw)
    ps.append(p); ns.append(un(M2['n'][c_]@Rm.T)); u=M2['uv'][c_].copy(); u[:,1]=1-u[:,1]; us_.append(u); ws.append(w); ts.append(inv.ravel()[de[tr]]+n0); n0+=len(p)
ps,ns,us_,ws,ts=map(np.concatenate,(ps,ns,us_,ws,ts)); prims.append(prim(ps,ns,[us_,np.tile([[.25,1.]],(len(ps),1)),np.zeros((len(ps),2))],ws,ts,material('M_Mao_Lee'))); print('LOG mãos',len(ps),'pontos',len(ts),'triângulos')
G['meshes']=[{'name':'Body','primitives':prims,'extras':{'targetNames':EXPR},'weights':[0]*len(EXPR)}]; G['skins'][0]['joints']=Js
def mundo(i): t=np.array(NOS[i].get('translation',(0,0,0)),float); return t+(mundo(pai[i]) if i in pai else 0)
ib=np.tile(np.eye(4),(NJ,1,1)); ib[:,3,:3]=[-mundo(j) for j in Js]; G['skins'][0]['inverseBindMatrices']=g.poe(ib.reshape(NJ,16),'MAT4',alvo=None)
# ---- clipes: iguais aos de antes, mais os dedos. Na luta quem mexe nos dedos é o DKMaos; aqui vai a mão de cada clipe para o menu
MA=json.load(open('Content/Dados/maos.json',encoding='utf8'))['maos']
def q_de(a,b): a,b=un(a),un(b); c_=a@b; v=np.cross(a,b); q=np.r_[v,1+c_] if c_>-.9999 else np.r_[1,0,0,0]; return q/np.linalg.norm(q)
def q_eixo(a,g_): return np.r_[un(a)*np.sin(g_/2),np.cos(g_/2)]
def qm(a,b): return np.r_[a[3]*b[:3]+b[3]*a[:3]+np.cross(a[:3],b[:3]),a[3]*b[3]-a[:3]@b[:3]]
def qv(q,v): return v+2*np.cross(q[:3],np.cross(q[:3],v)+q[3]*v)
def mao(L,p):
    s=1 if L=='Left' else -1; h=H[L+'Hand']; d=un(H[L+'HandMiddle1']-h); la=H[L+'HandPinky1']-H[L+'HandIndex1']; la=un(la-d*(la@d)); pa=un(np.cross(d,la)); pa=-pa if pa[0]*s>0 else pa; R={}; Tt=[H[L+f'HandThumb{i}'] for i in(1,2,3)]; Tt.append(Tt[2]*2-Tt[1]); ant=np.r_[0,0,0,1.]
    for j in range(3): v=p[16+3*j:19+3*j]; inv=ant*[-1,-1,-1,1]; q=q_de(Tt[j+1]-Tt[j],qv(inv,d*v[0]+pa*v[1]+la*v[2])); R[L+f'HandThumb{j+1}']=q; ant=qm(ant,q)
    for k,n_ in enumerate(('Index','Middle','Ring','Pinky')):
        F_=[H[L+f'Hand{n_}{j}'] for j in(1,2,3)]
        for j in range(3): a=un((F_[j+1]-F_[j]) if j<2 else(F_[2]-F_[1])); R[L+f'Hand{n_}{j+1}']=q_eixo(np.cross(a,pa),np.radians(p[k*4+j]))
        a=un(F_[1]-F_[0]); R[L+f'Hand{n_}1']=qm(q_eixo(pa,np.arctan2(np.cross(a,d)@pa,a@d)*p[k*4+3]),R[L+f'Hand{n_}1'])
    return {k:np.r_[q[0],q[2],-q[1],q[3]] for k,q in R.items()}
POSE={(L,n):{k:g.poe(np.tile(q,(2,1)),'VEC4',alvo=None) for k,q in mao(L,np.array(MA[n],float)).items()} for L in('Left','Right') for n in('punho','relaxa','pronta')}; tempo={}; ja={}; no={x['name']:i for i,x in enumerate(NOS)}
def velho(i): 
    if i not in ja: a=A.G['accessors'][i]; ja[i]=g.poe(A.ler(i),a['type'],a['componentType'],None); g.ACC[ja[i]].update({k:a[k] for k in('min','max') if k in a})
    return ja[i]
for a in G['animations']:
    dur=max(float(A.ler(s['input']).max()) for s in a['samplers'])
    for c in a['channels']:
        n_=NOS[c['target']['node']]['name']
        if c['target']['path']=='translation' and n_ in('LeftHand','RightHand'):
            s=a['samplers'][c['sampler']]; v=A.ler(s['output']).astype(float); r0=np.array(A.G['nodes'][c['target']['node']]['translation']); assert abs(v-r0).max()<2e-3,(a['name'],n_,abs(v-r0).max()); s['output']=(n_,len(v)) # o pulso mudou de lugar: a posição parada dele nos clipes também
    for s in a['samplers']:
        s['input']=velho(s['input'])
        if isinstance(s['output'],tuple):
            n_,q=s['output']
            if (n_,q) not in tempo: tempo[(n_,q)]=g.poe(np.tile(NOS[no[n_]]['translation'],(q,1)),'VEC3',alvo=None)
            s['output']=tempo[(n_,q)]
        else: s['output']=velho(s['output'])
    if dur not in tempo: tempo[dur]=g.poe(np.array([[0.],[max(dur,1/30)]]),'SCALAR',alvo=None,mm=True)
    pose='relaxa' if a['name'].split('.')[0] in('Repouso','Vitoria') else 'pronta' if a['name'].split('.')[0]=='Guarda' else 'punho'
    for L in('Left','Right'):
        for k,i in POSE[(L,pose)].items(): a['samplers'].append({'input':tempo[dur],'output':i,'interpolation':'LINEAR'}); a['channels'].append({'sampler':len(a['samplers'])-1,'target':{'node':no[k],'path':'rotation'}})
for i,im in enumerate(G['images']): im['bufferView']=g.bruto(A.bytes_da_imagem(i))
G['asset'].setdefault('extras',{})['rosto']=1; print('LOG gravado',round(g.fecha(G,SAI),1),'MB,',NJ,'ossos')

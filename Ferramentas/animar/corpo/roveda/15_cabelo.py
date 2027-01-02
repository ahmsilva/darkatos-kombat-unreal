# o cabelo do Roveda em mechas de fios, no mesmo corte do modelo (o material é o do Boris, do Raff e do Mario). É mario/15_cabelo.py com as medidas dele: repartido no meio, franja em cortina, ondas para trás e nuca baixa. Roda depois de 13_rosto.py, na raiz do projeto:
#   uv run --no-project --with numpy --with scipy --with pillow python Ferramentas/animar/corpo/roveda/15_cabelo.py SK_Roveda_rosto.glb saida.glb
# Aqui o penteado não é inventado: o cabelo esculpido é bonito e é ele que manda. Os fios pintados na foto e os gomos da malha dizem para onde o cabelo corre em cada ponto (campo); cada mecha nasce na superfície esculpida, segue esse rumo e anda por cima dela.
# O esculpido encolhe uns milímetros, escurece e vira o fundo. Assim a silhueta, a franja em cortina, as ondas dos lados e a nuca curta continuam os mesmos.
# Quem desenha os fios de cada fita é Ferramentas/materiais/cabelo.hlsl (M_Cabelo_Boris), a partir de U0 (de lado a lado, da raiz à ponta) e U1 (sorteio; quanto está por fora das outras: 0 fundo, 1 fora). O castanho é o número Castanho, em DKLutador e DKPalco.
# Metros, modelo parado: X para a esquerda dele, Y para trás, Z para cima.
import json,struct,sys,io,numpy as np
from PIL import Image,ImageDraw
from scipy.spatial import cKDTree
from scipy.ndimage import gaussian_filter
ENTRA,SAI=sys.argv[1:3]; rng=np.random.default_rng(53); XC=0.; RISCA=.004; ENCOLHE=.0030 # RISCA: onde o cabelo se reparte na testa; ENCOLHE: quanto o esculpido entra
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
b=open(ENTRA,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=bytearray(b[28+n:])
assert G['asset'].get('extras',{}).get('rosto') and not any(m['name'].startswith('M_Cabelo') for m in G['materials']),'entra o modelo com o rosto novo e ainda sem as mechas'
def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); t=np.dtype(TIPO[a['componentType']]); return np.frombuffer(bytes(B[o:o+a['count']*c*t.itemsize]),t).reshape(-1,c).copy()
def poe(i,x):
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); q=np.asarray(x).astype(TIPO[a['componentType']]); B[o:o+q.nbytes]=q.tobytes()
    if 'min' in a: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
def novo(x,tipo,comp=5126,alvo=34962,mm=False):
    q=np.asarray(x).astype(TIPO[comp]); B.extend(b'\0'*(-len(B)%4)); G['bufferViews'].append({'buffer':0,'byteOffset':len(B),'byteLength':q.nbytes,'target':alvo}); B.extend(q.tobytes()); a={'bufferView':len(G['bufferViews'])-1,'componentType':comp,'count':len(q),'type':tipo}
    if mm: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
    G['accessors'].append(a); return len(G['accessors'])-1
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1)
pr=G['meshes'][0]['primitives'][0]; at=pr['attributes']; P=vira(ler(at['POSITION'])); N=vira(ler(at['NORMAL'])); U=ler(at['TEXCOORD_0']).astype(float); U2=ler(at['TEXCOORD_2']); I=ler(pr['indices']).reshape(-1,3).astype(int)
v=G['bufferViews'][G['images'][0]['bufferView']]; F=np.array(Image.open(io.BytesIO(bytes(B[v['byteOffset']:v['byteOffset']+v['byteLength']]))).convert('RGB')); R=F.shape[0]; LU=F@np.array([.3,.59,.11])/255.; LS=gaussian_filter(LU,2.); q=np.clip((U*R).astype(int),0,R-1); lum=LS[q[:,1],q[:,0]]
_,g=np.unique(np.round(P*2e5),axis=0,return_inverse=True); g=g.ravel(); ng=g.max()+1; cg=np.bincount(g); med=lambda x:(np.bincount(g,x,ng)/cg)[g]
x,y,z=P.T; lum=med(lum); ax=abs(x-XC)
# ---- o que é cabelo: escuro na foto, menos sobrancelha, barba e orelha
frente=(y<-.050)&(z<1.6745)&(ax<.061); orelha=(ax>.066)&(y>-.034)&(y<.036)&(z<1.668)&(lum>.33); baixo=(z<1.637)&(y<-.012); fora=frente|orelha|baixo|(z<1.585)
E=np.unique(np.sort(np.concatenate([g[I][:,[0,1]],g[I][:,[1,2]],g[I][:,[2,0]]]),1),axis=0); E=E[E[:,0]!=E[:,1]]; gr=np.maximum(np.bincount(E.ravel(),minlength=ng),1)
def vizinho(w): w=w.reshape(ng,-1).astype(float); s=np.zeros_like(w); np.add.at(s,E[:,0],w[E[:,1]]); np.add.at(s,E[:,1],w[E[:,0]]); return s/gr[:,None]
cab=(lum<.40)&~fora|((z>1.715)&(lum<.50)&~fora)|(z>1.752); c_=np.zeros(ng,bool); c_[g]=cab; fg=np.zeros(ng,bool); fg[g]=fora
for _ in range(4): m=vizinho(c_)[:,0]; c_=np.where(m>.62,True,np.where(m<.30,False,c_))&~fg
cab=c_[g]; T=I[cab[I].all(1)]; print('LOG cabelo',int(cab.sum()),'pontos',len(T),'triângulos')
# ---- retoque da foto: a têmpora tinha o borrão da haste dos óculos, a bochecha era mais verde que o rosto novo e a beira da orelha tinha cacos da cor do cabelo
lado_=(z>1.545)&(z<1.705)&(y<.045)&~cab&(ax<.108); claro_=lado_&(lum>.30)&((z>1.600)|(lum>.42)); cf=gaussian_filter(F.astype(np.float32),(3,3,0))/255.; cv=cf[q[:,1],q[:,0]]; AL=cKDTree(P[claro_]); d,i=AL.query(P[lado_],k=60); w=np.exp(-(d/.006)**2)+1e-9; baixa=(cv[claro_][i]*w[...,None]).sum(1)/w.sum(1)[:,None]; PELE=np.array([.790,.575,.490]); ganho=np.ones((len(P),3)); ec=ss(.0,.45,(baixa@[.3,.59,.11])/(PELE@[.3,.59,.11])); ganho[lado_]=np.clip(1+(PELE/baixa-1)*.72*ec[:,None],.7,1.9); ganho=np.stack([med(ganho[:,k]) for k in range(3)],1)
o_=(ax>np.where(z<1.612,.066,.078))&(y>-.034)&(y<.036)&(z>1.604)&(z<1.664)&~cab; ganho=1+(ganho-1)*(ss(1.548,1.585,z)*(1-ss(-.022,.004,y))*(1-ss(.066,.078,ax)*ss(-.046,-.036,y)))[:,None]; ganho=1+(ganho-1)*(1-ss(1.650,1.668,z)*(1-ss(.002,.016,cKDTree(P[cab]).query(P)[0])))[:,None]; ganho[o_]=1; ORELHA=np.array([.755,.505,.430]) # a orelha fica de uma cor só, com um resto do claro e escuro da foto: a sombra dos cantos quem faz é ../raff/16_luz.py
NF=F.astype(np.float32)/255.; feito=np.zeros(F.shape[:2],bool)
for tt in I[(lado_[I].all(1))|(o_[I].any(1))]: # pinta triângulo a triângulo, no mapa da foto
    u_=U[tt]*R; a0=np.floor(u_.min(0)).astype(int)-1; a1=np.ceil(u_.max(0)).astype(int)+2; gx_,gy_=np.meshgrid(np.arange(a0[0],a1[0])+.5,np.arange(a0[1],a1[1])+.5); m=np.array([u_[1]-u_[0],u_[2]-u_[0]]).T
    if abs(np.linalg.det(m))<1e-6 or np.prod(a1-a0)>250000: continue
    s=np.linalg.inv(m)@np.stack([gx_.ravel()-u_[0,0],gy_.ravel()-u_[0,1]]); w3=np.stack([1-s.sum(0),s[0],s[1]],1); dn=(w3>-.06).all(1); jx,jy=gx_.ravel()[dn].astype(int)%R,gy_.ravel()[dn].astype(int)%R; n_=~feito[jy,jx]; jx,jy,w3=jx[n_],jy[n_],np.clip(w3[dn][n_],0,1); c0=NF[jy,jx]; l0=LU[jy,jx]
    if o_[tt].any() and not cab[tt].any(): k=(1-ss(.34,.24,l0)*(y[tt].mean()<-.027))[:,None]*(w3@o_[tt].astype(float))[:,None]**.5; c0=c0*(1-k)+ORELHA*np.clip(1+.40*(l0/.50-1),.80,1.10)[:,None]*k # o escuro na frente da orelha é costeleta
    c1=c0*(w3@ganho[tt]); k=(ss(.20,.34,c0@np.array([.3,.59,.11]))*ss(.16,.28,1-c0.min(1)/np.maximum(c0.max(1),.01)))[:,None]; # cabelo, barba e gola branca ficam como estão
    NF[jy,jx]=c0*(1-k)+c1*k; feito[jy,jx]=True
# ---- a têmpora e a costeleta: na foto são tinta com a beira em cacos (os triângulos do modelo de origem). DT diz quanto cabelo há em cada ponto: 0 na beira da mancha original, 1 uns milímetros para dentro, e nunca passa dela
rt=np.random.default_rng(54); tem=(z>1.578)&(z<1.706)&(ax>.046)&(ax<.108)&(y>-.122)&(y<-.008)&~cab; Tt=I[tem[I].all(1)]; f=np.cross(P[Tt[:,1]]-P[Tt[:,0]],P[Tt[:,2]]-P[Tt[:,0]]); ar=np.linalg.norm(f,axis=1); t2=rt.choice(len(Tt),60000,p=ar/ar.sum()); u=rt.random((60000,2)); u=np.where((u.sum(1)>1)[:,None],1-u,u); w=np.c_[1-u.sum(1),u]
X2=np.einsum('ni,nij->nj',w,P[Tt[t2]]); N2=un(np.einsum('ni,nij->nj',w,N[Tt[t2]])); q2=np.clip((np.einsum('ni,nij->nj',w,U[Tt[t2]])*R).astype(int),0,R-1); A2=cKDTree(X2); esc=(LS[q2[:,1],q2[:,0]]<.33)[A2.query(X2,k=40)[1]].mean(1)>.5
liga=esc&(cKDTree(P[cab]).query(X2)[0]<.006); ae=cKDTree(X2[esc]); ie=np.where(esc)[0]; fila=list(np.where(liga)[0])
while fila: # só o que emenda no cabelo: a ponta da sobrancelha e o borrão dos óculos ficam de fora
    novos=ie[np.unique(np.concatenate([np.array(a,int) for a in ae.query_ball_point(X2[fila],.0010)]))]; novos=novos[~liga[novos]]; liga[novos]=True; fila=list(novos)
ax2=abs(X2[:,0]-XC); ore=(X2[:,1]>-.034)&((ax2>.074)|((X2[:,1]>-.030)&(X2[:,2]>1.596)&(X2[:,2]<1.662))); liga&=~ore; rosto_=~liga&~ore; dE=cKDTree(X2[liga]).query(X2)[0]
cen=rosto_&(dE>.0015); ae=cKDTree(X2[cen]); ie=np.where(cen)[0]; achou=rosto_&(dE>.010); fila=list(np.where(achou)[0]) # pele é só a que emenda na bochecha e na testa: as falhas claras no meio do cabelo ficam cobertas
while fila: novos=ie[np.unique(np.concatenate([np.array(a,int) for a in ae.query_ball_point(X2[fila],.0010)]))]; novos=novos[~achou[novos]]; achou[novos]=True; fila=list(novos)
rosto_&=cKDTree(X2[achou]).query(X2)[0]<.0030; liga|=~rosto_&~ore; dE=cKDTree(X2[liga]).query(X2)[0]; dC=cKDTree(X2[rosto_]).query(X2)[0]; sd=np.where(liga,dC,-dE); j=A2.query(X2,k=500)[1]; sd=np.minimum(sd[j].mean(1),sd+.0012); DT=ss(.0002,.0125,sd) # a média arredonda os cacos
# a pele por baixo: a cor da bochecha e da testa limpas em volta; o escuro da foto só fica onde há cabelo de verdade. No alto, junto da testa, a foto já é suave e fica como está
NS_=gaussian_filter(NF,(4,4,0)); cl=rosto_&(dE>.0050)&(NS_[q2[:,1],q2[:,0]]@np.array([.3,.59,.11])>.42); CL=NS_[q2[:,1],q2[:,0]][cl]; d,i=cKDTree(X2[cl]).query(X2,k=120); w=np.exp(-(d/.012)**2)+1e-9; limpa=(CL[i]*w[...,None]).sum(1)/w.sum(1)[:,None]; feito2=np.zeros(F.shape[:2],bool)
dono=Image.new('1',(R,R)); de_=ImageDraw.Draw(dono); meu=np.zeros(len(I),bool); meu[np.where(tem[I].all(1))[0]]=True; oz=(y>-.034)&((ax>.074)|((y>-.030)&(z>1.596)&(z<1.662))); meu&=~oz[I].all(1); Tp=I[meu] # a orelha não se pinta
for a in (U[I[~meu]]*R).reshape(-1,6): de_.polygon([tuple(a[:2]),tuple(a[2:4]),tuple(a[4:])],fill=1)
dono=np.array(dono) # os pontos da foto que são de outros triângulos: a margem não entra neles
for folga_,tt in [(0,a) for a in Tp]+[(2.5,a) for a in Tp]: # primeiro o miolo de todos, depois a margem de cada ilha
    u_=U[tt]*R; a0=np.floor(u_.min(0)).astype(int)-3; a1=np.ceil(u_.max(0)).astype(int)+4; gx_,gy_=np.meshgrid(np.arange(a0[0],a1[0])+.5,np.arange(a0[1],a1[1])+.5); m=np.array([u_[1]-u_[0],u_[2]-u_[0]]).T
    if abs(np.linalg.det(m))<1e-6 or np.prod(a1-a0)>250000: continue
    s=np.linalg.inv(m)@np.stack([gx_.ravel()-u_[0,0],gy_.ravel()-u_[0,1]]); w3=np.stack([1-s.sum(0),s[0],s[1]],1); lados=np.linalg.norm(u_[[1,2,0]]-u_[[2,0,1]],axis=1); dn=(w3>-1e-6-folga_*lados/abs(np.linalg.det(m))).all(1); jx,jy=gx_.ravel()[dn].astype(int)%R,gy_.ravel()[dn].astype(int)%R; n_=~feito2[jy,jx]&~(dono[jy,jx]&(folga_>0)); jx,jy,w3=jx[n_],jy[n_],np.clip(w3[dn][n_],0,1)
    if not len(jx): continue
    d,i=A2.query(w3@P[tt],k=6); w=1/(d+.0004); w/=w.sum(1)[:,None]; D_=(DT[i]*w).sum(1); pl=(limpa[i]*w[...,None]).sum(1); fora=(dE[i]*w).sum(1); og=(ore[i]*w).sum(1); c0=NF[jy,jx]; l0=LU[jy,jx]
    a=ss(.22,1,D_)[:,None]; dark=c0*np.minimum(1,.15/np.maximum(l0,.02))[:,None]; c1=pl*(1-.45*ss(0,.60,D_))[:,None]; c1=c1*(1-a)+dark*a; k=((1-ss(.0045,.0085,fora))*(1-og)*ss(1.580,1.606,(w3@P[tt])[:,2])*(1-ss(1.664,1.688,(w3@P[tt])[:,2])))[:,None]; NF[jy,jx]=c0*(1-k)+c1*k; feito2[jy,jx]=True
buf=io.BytesIO(); im0=Image.open(io.BytesIO(bytes(B[v['byteOffset']:v['byteOffset']+v['byteLength']]))); fmt=im0.format; nova=Image.fromarray((np.clip(NF,0,1)*255+.5).astype(np.uint8))
if 'A' in im0.getbands(): nova.putalpha(im0.getchannel('A'))
nova.save(buf,fmt,**({'quality':96,'subsampling':0} if fmt=='JPEG' else {})); B.extend(b'\0'*(-len(B)%4)); G['bufferViews'].append({'buffer':0,'byteOffset':len(B),'byteLength':len(buf.getvalue())}); B.extend(buf.getvalue()); G['images'][0]['bufferView']=len(G['bufferViews'])-1; print('LOG foto retocada',fmt,int(feito.sum()),'pontos')
# ---- amostras na superfície esculpida, e quais se veem de fora
fn=np.cross(P[T[:,1]]-P[T[:,0]],P[T[:,2]]-P[T[:,0]]); area=np.linalg.norm(fn,axis=1)/2
NS=150000; t=rng.choice(len(T),NS,p=area/area.sum()); u=rng.random((NS,2)); u=np.where((u.sum(1)>1)[:,None],1-u,u); w=np.c_[1-u.sum(1),u]; X=np.einsum('ni,nij->nj',w,P[T[t]]); XN=un(np.einsum('ni,nij->nj',w,N[T[t]])); uv=np.einsum('ni,nij->nj',w,U[T[t]])*R
def olhado(Q,QN,grosso=.0022,res=.0016): # alguém de fora vê este ponto?
    k=np.arange(64)+.5; ph=np.arccos(1-1.55*k/64); th=np.pi*(1+5**.5)*k; D=np.stack([np.cos(th)*np.sin(ph),np.sin(th)*np.sin(ph),np.cos(ph)],1); ve=np.zeros(len(Q)); tot=0
    for d in D:
        a=un(np.cross(d,[.13,.97,.2])); b_=np.cross(d,a); i=((Q@a+.3)/res).astype(int)*1000+((Q@b_+1.95)/res).astype(int)%1000; h=Q@d; _,iv=np.unique(i,return_inverse=True); iv=iv.ravel(); m=np.full(iv.max()+1,-9.); np.maximum.at(m,iv,h); ve+=(h>m[iv]-grosso)&(QN@d>.15)
    return ve
ve=olhado(X,XN); AV=cKDTree(X); fora_=ve>=4; print('LOG amostras de fora',int(fora_.sum()),'de',NS)
# ---- o rumo: o tensor do claro-escuro da foto e da curva da malha; o fio corre por onde nada muda
gy,gx=np.gradient(gaussian_filter(LU,1.1)); ui=np.clip(uv.astype(int),0,R-1); duv=np.stack([gx[ui[:,1],ui[:,0]],gy[ui[:,1],ui[:,0]]],1)
e1,e2=P[T[:,1]]-P[T[:,0]],P[T[:,2]]-P[T[:,0]]; d1,d2=(U[T[:,1]]-U[T[:,0]])*R,(U[T[:,2]]-U[T[:,0]])*R; det=d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]; det=np.where(abs(det)<1e-6,1e9,det); dPu=(e1*d2[:,1:]-e2*d1[:,1:])/det[:,None]; dPv=(e2*d1[:,:1]-e1*d2[:,:1])/det[:,None] # metros por ponto da foto
a_,b_,c__=(dPu**2).sum(1),(dPu*dPv).sum(1),(dPv**2).sum(1); dd=np.maximum(a_*c__-b_**2,1e-16); gu=(c__[t]*duv[:,0]-b_[t]*duv[:,1])/dd[t]; gv=(a_[t]*duv[:,1]-b_[t]*duv[:,0])/dd[t]; g3=dPu[t]*gu[:,None]+dPv[t]*gv[:,None]; g3/=np.maximum(np.linalg.norm(g3,axis=1,keepdims=True),np.percentile(np.linalg.norm(g3,axis=1),70))
e11,e12,e22=(e1*e1).sum(1),(e1*e2).sum(1),(e2*e2).sum(1); de=np.maximum(e11*e22-e12**2,1e-18); TG=np.zeros((len(T),3,3)) # e como a normal vira dentro de cada triângulo
for k in range(3): n1,n2=N[T[:,1],k]-N[T[:,0],k],N[T[:,2],k]-N[T[:,0],k]; gg=e1*((e22*n1-e12*n2)/de)[:,None]+e2*((e11*n2-e12*n1)/de)[:,None]; TG+=gg[:,:,None]*gg[:,None]
tr=np.trace(TG,axis1=1,axis2=2); TG/=np.maximum(tr,np.median(tr))[:,None,None]
TT=g3[:,:,None]*g3[:,None]+.45*TG[t]; so=np.where(fora_)[0]; S,SN=X[so],XN[so]; ARV=cKDTree(S); TT=TT[so]; nos=rng.choice(len(S),24000,replace=False); Q,QN=S[nos],SN[nos]; AQ=cKDTree(Q)
def media(arv,Qp,Qn,val,base_n,raio,k): # média de val em volta de cada ponto, só de quem olha para o mesmo lado
    d,i=arv.query(Qp,k=k); w=np.exp(-(d/raio)**2)*np.clip((base_n[i]*Qn[:,None]).sum(2),0,1)**2+1e-12; return np.einsum('nk,nk...->n...',w/w.sum(1)[:,None],val[i])
M=np.concatenate([media(ARV,Q[a:a+4000],QN[a:a+4000],TT,SN,.0034,160) for a in range(0,len(Q),4000)]); NL=un(np.concatenate([media(ARV,Q[a:a+4000],QN[a:a+4000],SN,SN,.0050,160) for a in range(0,len(Q),4000)]))
ta=un(np.cross(NL,[.31,.17,.93])); tb=np.cross(NL,ta); A11,A12,A22=np.einsum('ni,nij,nj->n',ta,M,ta),np.einsum('ni,nij,nj->n',ta,M,tb),np.einsum('ni,nij,nj->n',tb,M,tb); an=.5*np.arctan2(2*A12,A11-A22)+np.pi/2; campo=ta*np.cos(an)[:,None]+tb*np.sin(an)[:,None]; certo=np.sqrt((A11-A22)**2+4*A12**2)/np.maximum(A11+A22,1e-9)
def penteado(p): # só para dizer qual ponta é a raiz: da risca para os lados e para trás; dos lados, para trás; na nuca, para baixo
    fr=ss(-.085,-.120,p[:,1]); ld=np.tanh((p[:,0]-RISCA)/.020); nuca=ss(.02,.07,p[:,1])*ss(1.735,1.69,p[:,2]); lado=ss(.055,.085,abs(p[:,0]-XC))*ss(1.70,1.66,p[:,2])
    return un(np.stack([ld*(.35+.9*fr)*(1-nuca),.9-1.0*fr-.6*nuca,-.20-.55*fr*ss(1.77,1.72,p[:,2])-1.6*nuca-.35*lado],1))
pe=penteado(Q); pe=un(pe-NL*(pe*NL).sum(1)[:,None]); campo*=np.where((campo*pe).sum(1)<0,-1.,1.)[:,None]
for _ in range(3): # os vizinhos combinam; onde a foto não diz nada, vale o penteado
    d,i=AQ.query(Q,k=14); w=np.exp(-(d/.0045)**2)*np.clip((NL[i]*NL[:,None]).sum(2),0,1)*(.08+certo[i]); viz=campo[i]; sg=np.where((viz*campo[:,None]).sum(2)<0,-1.,1.); m=(viz*(w*sg)[...,None]).sum(1)/w.sum(1)[:,None]+pe*(.10*(1-certo))[:,None]; campo=un(m-NL*(m*NL).sum(1)[:,None])
# gomo ou fundo de vinco: quanto o ponto passa da média de uma volta de 1 cm
alto_=((Q-media(ARV,Q,QN,S,SN,.0085,400))*NL).sum(1); alto_=np.clip(.5+alto_/.0042,0,1); print('LOG campo: certeza',np.percentile(certo,[10,50,90]).round(2),'gomos',np.percentile(alto_,[10,50,90]).round(2))
# a beira: distância até a pele
pele=(z>1.52)&~cab&(z<1.76); AP=cKDTree(P[pele]); dQ=AP.query(Q)[0]
# ---- o fundo: o esculpido alisado, para dentro e escuro
Pg=np.zeros((ng,3)); Pg[g]=P; Ng=np.zeros((ng,3)); np.add.at(Ng,g,N); Ng=un(Ng); cg_=np.zeros(ng,bool); cg_[g]=cab; L_=Pg.copy()
for _ in range(2): L_=np.where(cg_[:,None],L_+(vizinho(L_)-L_)*.45,L_)
firme=ss(.0015,.0120,AP.query(Pg)[0])*cg_; dentro=L_-Ng*(ENCOLHE*firme)[:,None]; novoP=dentro[g]; novoP[~cab]=P[~cab]; poe(at['POSITION'],volta(novoP))
beira=ss(.0005,.0060,AP.query(P)[0]); U2[cab,1]=-beira[cab]; poe(at['TEXCOORD_2'],U2) # negativo: rosto_cor.hlsl escurece
for tg in pr['targets']: # o cabelo não acompanha as expressões
    for k in('POSITION','NORMAL'):
        xx=ler(tg[k])
        if xx[cab].any(): xx[cab]=0; poe(tg[k],xx)
# ---- as mechas
saida=[]
def guarda(E,larg,lado,normal,fora,sorte,arco): # fita com um vinco no meio, para o brilho rolar
    n,m=E.shape[:2]; k=np.linspace(0,1,m); w=larg[...,None]/2; v=np.stack([E-lado*w,E+normal*w*arco,E+lado*w],2).reshape(-1,3); nv=np.stack([un(normal-lado*.55),normal,un(normal+lado*.55)],2).reshape(-1,3)
    i=(np.arange(m-1)[:,None]*3+np.arange(2)).ravel(); f=np.concatenate([np.stack([i,i+1,i+4],1),np.stack([i,i+4,i+3],1)]); tri=(f[None]+np.arange(n)[:,None,None]*m*3).reshape(-1,3)
    u0=np.stack([np.tile([0.,.5,1.],(n,m,1)),np.tile(k[None,:,None],(n,1,3))],-1).reshape(-1,2); saida.append((v,tri,u0,np.stack([np.repeat(sorte,m*3),np.repeat(np.clip(fora,0,1).ravel(),3)],1),nv))
def espalha(n,raio_,peso): # n sementes, sem duas coladas
    o=rng.permutation(len(Q)); o=o[rng.random(len(o))<peso[o]]; livre=np.ones(len(Q),bool); q=[]
    for i in o:
        if livre[i]: q.append(i); livre[AQ.query_ball_point(Q[i],raio_)]=False
        if len(q)>=n: break
    return np.array(q)
def sente(p,nn,tg): # a superfície e o rumo em volta de um ponto
    d,i=AQ.query(p,k=7); w=np.exp(-(d/.0035)**2)*(.05+np.clip((NL[i]*nn[:,None]).sum(2),0,1))+1e-9; w/=w.sum(1)[:,None]; no=un((NL[i]*w[...,None]).sum(1)); h=(((p[:,None]-Q[i])*NL[i]).sum(2)*w).sum(1); c=campo[i]; c=c*np.where((c*tg[:,None]).sum(2)<0,-1.,1.)[...,None]; return no,h,un((c*w[...,None]).sum(1)),(alto_[i]*w).sum(1),d[:,0]
def escorre(q,L,camada,passos,desvio,solta): # a mecha anda pelo esculpido, na altura dela; solta: quanto a ponta se ergue
    ds=(L/(passos-1))[:,None]; n0=NL[q]; t_=campo[q].copy(); p=Q[q]+n0*(camada*.25)[:,None]; eixo,nos,gm=[p],[n0],[alto_[q]]; nn=n0
    for i in range(1,passos):
        k=i/(passos-1); no,h,c,a,lo=sente(p,nn,t_); c=un(c*np.cos(desvio)[:,None]+np.cross(no,c)*np.sin(desvio)[:,None]); voa=ss(.0045,.0085,lo)[:,None]; alvo=camada*ss(0,.25,k)+solta*k**2; t_=un(t_*.50+c*.55*(1-voa)+no*np.clip((alvo-h)/ds[:,0],-.5,.6)[:,None]*.6*(1-voa)+np.array([0,0,-.10])*voa); p=p+t_*ds; no,h,_,a,lo=sente(p,no,t_); p=p+no*(np.clip(alvo*.8-h,0,.004)*(lo<.006))[:,None]; nn=un(nn*.45+no*.55); eixo.append(p); nos.append(nn); gm.append(a)
    X_=np.stack(eixo,1); NN=np.stack(nos,1); X_[:,1:-1]=.25*X_[:,:-2]+.5*X_[:,1:-1]+.25*X_[:,2:]; return X_,NN,np.stack(gm,1)
PF=P[pele]; PFN=N[pele]
LONGE=.0105 # mais longe do esculpido que isso, a mecha ficou solta no ar
def perdido(E,folga=.0006): # entrou na pele ou caiu na cara
    s=E.reshape(-1,3); d,i=AP.query(s); m=(AQ.query(s)[0]>LONGE); m|=(((s-PF[i])*PFN[i]).sum(1)<folga)&(d<.010); m|=(s[:,1]<-.060)&(s[:,2]<np.interp(abs(s[:,0]),[.0,.028,.045,.066],[1.694,1.688,1.672,1.650])); return m.reshape(E.shape[:2])
def mechas(nome,n,raio_,peso,compr,larg,passos,camada,solta,arco=.34,giro=.16,claro=0.):
    q=espalha(n,raio_,peso); n=len(q); L=compr*rng.uniform(.72,1.22,n)*ss(-.010,.030,dQ[q]+.006); fora=rng.random(n); cm=(camada[0]+(camada[1]-camada[0])*fora)*ss(0,.010,dQ[q]+.002); dv=rng.normal(0,giro,n); so_=solta*rng.random(n)**2; viv=np.arange(n); k=np.linspace(0,1,passos); larg_=larg*(.50+.50*ss(0,.16,k)-.76*ss(.55,1,k)); conta=[]
    for volta_ in range(6):
        i=viv; X_,NN,gm=escorre(q[i],L[i],cm[i],passos,dv[i],so_[i]); ok=~perdido(X_[:,2:]).any(1); tg=un(np.gradient(X_,axis=1)); no=un(NN-tg*(NN*tg).sum(2,keepdims=True)); ld=un(np.cross(tg,no)); l=rng.uniform(.8,1.2,(len(i),1))*larg_[None]; guarda(X_[ok],l[ok],ld[ok],no[ok],(.10+.66*gm+.22*fora[i][:,None]+claro)[ok],rng.random(int(ok.sum())),arco); conta.append(int(ok.sum())); L[i[~ok]]*=.66; viv=i[~ok]
        if not len(viv): break
    print('LOG mechas',nome,sum(conta),'de',n,conta)
um=np.ones(len(Q)); meio=ss(.004,.012,dQ)
mechas('de baixo',640,.0062,.25+.75*meio,.040,.0088,10,(.0004,.0014),.0)
mechas('do meio',640,.0062,meio,.048,.0064,12,(.0010,.0030),.0015)
mechas('de cima',420,.0076,meio*(.35+.65*alto_),.046,.0040,12,(.0022,.0042),.0050,claro=.08)
mechas('pontas',170,.0100,meio*ss(1.715,1.745,Q[:,2]),.034,.0030,11,(.0025,.0045),.0110,giro=.40,claro=.10)
mechas('fios soltos',330,.0070,meio,.050,.00055,10,(.0030,.0060),.0090,.2,.35,.12)
# a beira: fios curtos e deitados, da pele para o cabelo, na testa, na costeleta e na nuca
mechas('beira',950,.0016,(1-ss(.006,.012,dQ))*(Q[:,2]>1.592),.0125,.0020,5,(.0003,.0012),.0008,.2,.22)
# a têmpora e a costeleta: fios finos e deitados, para trás na têmpora e para baixo na costeleta, no campo DT: perto da pele são poucos, curtos e finos. O fio que sairia da mancha encurta
PA=4 # pontos por fio
def tempora(nome,chance,livra,compr,larg,alto):
    o=rt.permutation(len(X2)); o=o[(rt.random(len(o))<chance(DT[o])*ss(1.579,1.612,X2[o,2]))&~ore[o]]; livre=np.ones(len(X2),bool); q=[]
    for i in o:
        if livre[i]: q.append(i); livre[A2.query_ball_point(X2[i],livra)]=False
    if not q: print("LOG têmpora",nome,0); return
    q=np.array(q); n=len(q); D_=DT[q]; L=compr(D_)*rt.uniform(.7,1.25,n); cai=np.maximum(ss(1.668,1.640,X2[q,2]),ss(-.060,-.044,X2[q,1])*ss(1.685,1.665,X2[q,2])); rumo=un(np.stack([np.zeros(n),.92-.70*cai+rt.normal(0,.13,n),-.32-.66*cai+rt.normal(0,.13,n)],1)); viv=np.arange(n); tot_=0
    for volta_ in range(4):
        p=X2[q[viv]]; no=N2[q[viv]]; eixo,nos,den=[p],[no],[DT[q[viv]]]
        for i in range(1,PA):
            t_=un(rumo[viv]-no*(rumo[viv]*no).sum(1)[:,None]); p=p+t_*(L[viv]/(PA-1))[:,None]; d,j=A2.query(p,k=6); no=un(N2[j].mean(1)); p=p-no*(((p-X2[j].mean(1))*no).sum(1)-alto*min(1,i/2)*(.4+.6*D_[viv]))[:,None]; eixo.append(p); nos.append(no); den.append(np.where(d[:,0]<.0025,DT[j].mean(1),1.)) # fora das amostras já é cabelo
        X_,NN,den=np.stack(eixo,1),np.stack(nos,1),np.stack(den,1); ok=(den[:,1:].min(1)>.02)&~((X_[:,-1,1]>-.033)&(X_[:,-1,2]<1.662)); X_,NN=X_[ok],NN[ok]; v_=viv[ok]; tg=un(np.gradient(X_,axis=1)); no=un(NN-tg*(NN*tg).sum(2)[...,None]); k=np.linspace(0,1,PA)
        if len(v_): # fita de duas beiras, metade dos triângulos das mechas
            n_,ld,wd=len(v_),un(np.cross(tg,no)),((larg(D_[v_])*rt.uniform(.75,1.25,len(v_)))[:,None]*(.60+.40*ss(0,.25,k)-.70*ss(.45,1,k))[None]/2)[...,None]; a=np.arange(PA-1)*2; f=np.concatenate([np.stack([a,a+1,a+3],1),np.stack([a,a+3,a+2],1)]); dd_=np.clip(.50+rt.uniform(-.15,.2,n_),0,1)
            saida.append((np.stack([X_-ld*wd,X_+ld*wd],2).reshape(-1,3),(f[None]+np.arange(n_)[:,None,None]*PA*2).reshape(-1,3),np.stack([np.tile([0.,1.],(n_,PA,1)),np.tile(k[None,:,None],(n_,1,2))],-1).reshape(-1,2),np.stack([np.repeat(rt.random(n_),PA*2),np.repeat(dd_,PA*2)],1),np.repeat(no[:,:,None],2,2).reshape(-1,3))); tot_+=n_
        L[viv[~ok]]*=.6; viv=viv[~ok]
        if not len(viv): break
    print('LOG têmpora',nome,tot_,'de',n)
tempora('por baixo',lambda d:ss(.62,1,d),.00100,lambda d:.0060+.0060*d,lambda d:.0005+.0009*d,.0007)
tempora('fios',lambda d:(.03+.97*d**1.2)*(1-.65*ss(.65,1,d)),.00042,lambda d:.0028+.0070*d,lambda d:.00016+.00022*d,.0011)
# ---- junta ao modelo
tot=0; X=[[] for _ in range(5)]
for a in saida: [X[k].append(a[k]+(tot if k==1 else 0)) for k in range(5)]; tot+=len(a[0])
v,tri,u0,u1,nv=[np.concatenate(x) for x in X]; cabeca=[G['nodes'][j]['name'] for j in G['skins'][0]['joints']].index('Head'); z2=novo(np.zeros((tot,2)),'VEC2'); z3=novo(np.zeros((tot,3)),'VEC3',mm=True)
print('LOG silhueta: esculpido',P[cab].min(0).round(3),P[cab].max(0).round(3),'mechas',v.min(0).round(3),v.max(0).round(3))
G['materials'].append({'name':'M_Cabelo_Boris','doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.05,.03,.02,1],'metallicFactor':0,'roughnessFactor':.5}})
G['meshes'][0]['primitives'].append({'attributes':{'POSITION':novo(volta(v),'VEC3',mm=True),'NORMAL':novo(volta(nv),'VEC3'),'TEXCOORD_0':novo(u0,'VEC2'),'TEXCOORD_1':novo(u1,'VEC2'),'TEXCOORD_2':z2,'TEXCOORD_3':z2,'JOINTS_0':novo(np.tile([cabeca,0,0,0],(tot,1)),'VEC4',5123),'WEIGHTS_0':novo(np.tile([1.,0,0,0],(tot,1)),'VEC4')},'mode':4,'material':len(G['materials'])-1,'indices':novo(tri.reshape(-1,1),'SCALAR',5125,34963),'targets':[{'POSITION':z3,'NORMAL':z3} for _ in pr['targets']]})
B.extend(b'\0'*(-len(B)%4)); G['buffers']=[{'byteLength':len(B)}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(SAI,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+len(B),len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x4E4942)+bytes(B)); print('LOG',SAI,len(tri),'triângulos de cabelo',round((28+len(j)+len(B))/1e6,1),'MB')

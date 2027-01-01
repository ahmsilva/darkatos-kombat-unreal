# troca o emblema do peito do Soberano: sai o S que veio esculpido no modelo e entra o A do Dedos, nas cores do traje (vermelho sobre preto)
# uv run --no-project --with numpy --with scipy --with pillow --with shapely --with triangle python 15_emblema.py SK_Soberano.glb SK_Dedos.glb saida.glb
# Recorta a placa antiga da malha e costura outra no mesmo buraco, com o A em relevo de verdade; ela ganha um lugar só dela na folha de textura, onde ficava a cabeça antiga. O desgaste muda de lugar com ela: depois, desgaste.py Soberano
import sys,io,json,struct,numpy as np,shapely.geometry as sg,triangle
from scipy import ndimage as nd
from PIL import Image
Image.MAX_IMAGE_PIXELS=None; DE,BASE,SAI=sys.argv[1:4]; NP={5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}; NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
# ---- o desenho, medido no peito do Dedos (cm, visto de frente): a beira da placa e os quatro vãos do A
CX=.35; PLACA=[(-9.9,142.95),(-8.9,143.6),(-6,143.95),(6.5,143.95),(9.7,143.5),(10.8,142.8),(14.75,138.6),(.45,125.0),(-14.2,138.5)]
VAOS=[[(-1.65,142.9),(-8.7,142.55),(-12.1,138.75),(-7.45,134.6)],[(1.95,142.95),(9.7,142.5),(13.05,138.75),(8.25,134.5)],[(.3,140.8),(2.65,136.7),(-2.2,136.7)],[(-3.55,134.1),(3.95,134.1),(5.0,131.95),(.45,127.5),(-4.55,131.95)]]
SX,SZ=1.165,1.115; leva=lambda p:(np.asarray(p,float)-(CX,125.))*(SX,SZ)+(.15,125.3) # do peito do Dedos para o do Soberano, que é mais largo
VELHA=[(-12.6,145.9),(-6,146.35),(8,146.6),(13.4,146.0),(18.0,140.9),(13.2,138.5),(8,135.2),(0,128.0),(-2.6,125.2),(-9.5,132.3),(-17.6,139.4),(-16,142.3)] # onde estava o S
FUNDO,DENS,FOLGA,TETO=.62,18.,.6,147. # fundura dos vãos (cm), pontos de imagem por cm, quanto da malha em volta é refeito e até que altura: dali para cima o pano dobra para dentro da gola
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def dist(pol,p): # distância até a beira, negativa por dentro
    pol=np.asarray(pol,float); d=np.full(p.shape[:-1],1e9); den=np.zeros(p.shape[:-1],bool)
    for a,b in zip(pol,np.roll(pol,-1,0)):
        e=b-a; q=p-a; t=np.clip((q@e)/(e@e),0,1); d=np.minimum(d,np.hypot(q[...,0]-t*e[0],q[...,1]-t*e[1])); c=(a[1]>p[...,1])!=(b[1]>p[...,1]); den^=c&(p[...,0]<(b[0]-a[0])*(p[...,1]-a[1])/(b[1]-a[1] if b[1]!=a[1] else 1e-9)+a[0])
    return np.where(den,-d,d)
def abre(f):
    b=open(f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=b[28+n:]
    def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; q=NC[a['type']]; return np.frombuffer(B,NP[a['componentType']],a['count']*q,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,q)
    def img(k): v=G['bufferViews'][G['images'][k]['bufferView']]; return np.asarray(Image.open(io.BytesIO(B[v.get('byteOffset',0):][:v['byteLength']])).convert('RGB'))
    return G,B,ler,img
def raster(px,py,d,T,A,L): # face e pesos do que se vê em cada ponto
    dep=np.full((A,L),-1e9); fa=np.full((A,L),-1); W=np.zeros((A,L,3))
    for f,t in enumerate(T):
        X,Y=px[t],py[t]; a0,a1=max(int(np.floor(X.min())),0),min(int(np.ceil(X.max()))+1,L); b0,b1=max(int(np.floor(Y.min())),0),min(int(np.ceil(Y.max()))+1,A); D=(X[0]-X[2])*(Y[1]-Y[2])-(X[1]-X[2])*(Y[0]-Y[2])
        if a0>=a1 or b0>=b1 or abs(D)<1e-9: continue
        yy,xx=np.mgrid[b0:b1,a0:a1]; a=xx+.5-X[2]; b=yy+.5-Y[2]; w0=(a*(Y[1]-Y[2])-b*(X[1]-X[2]))/D; w1=(b*(X[0]-X[2])-a*(Y[0]-Y[2]))/D; w=np.stack([w0,w1,1-w0-w1],-1); z=w@d[t]; e=(w.min(-1)>=-1e-6)&(z>dep[b0:b1,a0:a1]); dep[b0:b1,a0:a1][e]=z[e]; fa[b0:b1,a0:a1][e]=f; W[b0:b1,a0:a1][e]=w[e]
    return fa,W
X0,X1,Z0,Z1=-22.,22.,121.,150.; L,A=int((X1-X0)*DENS),int((Z1-Z0)*DENS); gz,gx=np.mgrid[:A,:L]; GR=np.stack([X0+(gx+.5)/DENS,Z1-(gz+.5)/DENS],-1)
def frente(P,U,T,ims): # o peito visto de frente: fundura e cores
    c=P*100; q=(c[:,2][T].mean(1)>0)&(c[:,1][T].max(1)>Z0)&(c[:,1][T].min(1)<Z1); ids=np.where(q)[0]; fa,W=raster((c[:,0]-X0)*DENS,(Z1-c[:,1])*DENS,c[:,2],T[ids],A,L); v=fa>=0; f=ids[np.maximum(fa,0)]; uv=(U[T[f]]*W[...,None]).sum(-2); y=(c[:,2][T[f]]*W).sum(-1); pega=lambda i:i[tuple(np.clip((uv[...,k]*i.shape[0]).astype(int),0,i.shape[0]-1) for k in(1,0))].astype(float); return v,f,W,y,[pega(i) for i in ims]
def espalha(c,tem): # preenche o que não tem, sem emenda
    i=nd.distance_transform_edt(~tem,return_distances=False,return_indices=True); c=c[tuple(i)].astype(float); fica=c.copy(); k=tem[...,None] if c.ndim==3 else tem; s=lambda q,g:nd.gaussian_filter(q,(g,g,0) if q.ndim==3 else g)
    for g in(40,40,20,20,10,10,5,5,3,3): c=np.where(k,fica,s(c,g))
    return c
# ---- a malha
G,B,ler,img=abre(DE)
if G['asset'].get('extras',{}).get('emblema'): print('LOG',DE,'já tem o A'); sys.exit()
pr=next(p for p in G['meshes'][0]['primitives'] if G['materials'][p['material']]['name']=='M_Soberano'); at=pr['attributes']; V={k:ler(i) for k,i in at.items()}; T=ler(pr['indices']).reshape(-1,3).astype(int); P=V['POSITION'].astype(float); C=P*100; F2=C[:,:2]
mat=G['materials'][pr['material']]; pb=mat['pbrMetallicRoughness']; ix=[G['textures'][t]['source'] for t in(pb['baseColorTexture']['index'],mat['normalTexture']['index'],pb['metallicRoughnessTexture']['index'])]; cor,nor,orm=[img(k).copy() for k in ix]; R=cor.shape[0]
vis,fac,W,alt,(ocor,onor,oorm)=frente(P,V['TEXCOORD_0'],T,[cor,nor,orm])
placa=leva(PLACA); vaos=[leva(v) for v in VAOS]; zona=sg.Polygon(placa).union(sg.Polygon(VELHA)).buffer(FOLGA) # zona: tudo o que sai
dv=dist(VELHA,GR); dp=dist(placa,GR); verm=(ocor[...,0]>1.8*ocor[...,2])&(ocor[...,0]>90)
# o plano da placa: uma curva lisa pelos pontos altos da antiga. O peito embaixo dela: o azul em volta, espalhado
dentro=vis&(dv<-.9)&nd.binary_erosion(verm,iterations=9); u,w=(GR[...,0])/18,(GR[...,1]-136)/11; base=np.stack([u**i*w**j for i in range(7) for j in range(7-i)],-1); q=dentro.copy()
for _ in range(4): k=np.linalg.lstsq(base[q][::5],alt[q][::5],rcond=None)[0]; r=alt-base@k; q=dentro&(abs(r)<max(.12,2*r[q].std()))
print('LOG placa: desvio',round(float(r[q].std()),3),'cm')
ing=np.hypot(*np.gradient(np.where(vis,alt,0)))*DENS; fora=vis&(dv>.45)&~(nd.binary_dilation(ing>4,iterations=2)&(GR[...,1]>146)); peito=espalha(alt,fora); peito=np.where(fora,alt,np.maximum(peito,np.where(vis,alt,0)-.5)); lis=nd.gaussian_filter(peito,5); peito=np.where(dv<.45,lis,peito); plano=base@k; plano=np.where(dv<-.9,plano,0); plano=espalha(plano,dv<-.9); plano=np.maximum(plano,peito+.28)
plano=nd.gaussian_filter(np.minimum(plano,peito+.62+.5*ss(143.5,140,GR[...,1])+1.5*np.maximum(-dp,0)),7) # na beira a placa tem no máximo 1 cm de grossura, e menos nos cantos de cima, onde o peito vira para o ombro
acerto=lambda p:0.
def altura(p): # a fundura nova em cada lugar
    d=lambda M:nd.map_coordinates(M,[(Z1-p[...,1])*DENS-.5,(p[...,0]-X0)*DENS-.5],order=1,mode='nearest'); vao=np.minimum.reduce([dist(v,p) for v in vaos]); o=1-ss(-.05,.26,dist(placa,p)); pe=d(peito)+acerto(p); return pe+o*(d(plano)-FUNDO*(1-ss(-.22,.05,vao))-pe)
# ---- o recorte: as faces da frente que tocam a zona
_,sol=np.unique(np.round(C,3),axis=0,return_inverse=True); sol=sol.ravel(); import shapely; toca=shapely.contains_xy(zona,C[:,0],C[:,1])&(C[:,1]<TETO)&(C[:,2]>5)&((C[:,1]<146)|(C[:,2]>alt[np.clip(((Z1-C[:,1])*DENS).astype(int),0,A-1),np.clip(((C[:,0]-X0)*DENS).astype(int),0,L-1)]-.5)) # a dobra da gola, por trás, fica
sai=toca[T].any(1); ar=set(map(tuple,np.vstack([sol[T[sai]][:,k] for k in([0,1],[1,2],[2,0])]).tolist())); be=[(a,b) for a,b in ar if(b,a) not in ar]; beira=dict(be); print('LOG beira',len(be),len(beira),[C[sol==a][0].round(1).tolist() for a in {a for a,_ in be} if sum(x==a for x,_ in be)>1]); assert len(beira)==len(be),'a beira do recorte se cruza'
voltas=[]; resta=dict(beira)
while resta:
    i=next(iter(resta)); l=[i]; n=resta.pop(i)
    while n!=i: l.append(n); n=resta.pop(n)
    voltas.append(l)
print('LOG saem',int(sai.sum()),'faces; beiras',[len(l) for l in voltas]); voltas.sort(key=len); laco=voltas[-1]
fic=np.unique(T[~sai]); dono={}; [dono.setdefault(sol[i],i) for i in fic]; BE=np.array([dono[s] for s in laco]); pol=sg.Polygon(F2[BE]); assert pol.is_valid,'o recorte visto de frente se dobra'; assert len(voltas)==1,'sobrou outra beira'
# ---- a malha nova: a beira do recorte, as linhas de cada quina e uma grade no meio
pts=[F2[BE]]; seg=[np.stack([np.arange(len(BE)),np.roll(np.arange(len(BE)),-1)],1)]; n=len(BE); linhas=[]
def linha(g):
    global n
    for q in(g.geoms if hasattr(g,'geoms') else [g]):
        if q.is_empty: continue
        c=np.array(q.exterior.coords)[:-1]; s=[]
        for a,b in zip(c,np.roll(c,-1,0)): m=max(1,int(np.ceil(np.hypot(*(b-a))/.7))); s+=[a+(b-a)*i/m for i in range(m)]
        pts.append(np.array(s)); seg.append(np.stack([np.arange(len(s)),np.roll(np.arange(len(s)),-1)],1)+n); n+=len(s); linhas.append(q)
bu=lambda p,d:sg.Polygon(p).buffer(d,join_style='mitre',mitre_limit=2.5)
for d in(-.14,-.05,.05,.155,.26,.38): linha(bu(placa,d))
for v in vaos:
    for d in(-.32,-.22,-.13,-.05,.05,.14): linha(bu(v,d))
gr=np.stack(np.meshgrid(np.arange(-20,20,.75),np.arange(122,149,.75)),-1).reshape(-1,2); longe=shapely.distance(shapely.points(gr),shapely.union_all([l.exterior for l in linhas]+[pol.exterior]))
gr=gr[(longe>.3)&shapely.contains_xy(pol,gr[:,0],gr[:,1])]; t=triangle.triangulate(dict(vertices=np.vstack(pts+[gr]),segments=np.vstack(seg)),'pYYq10'); N2,TN=t['vertices'],t['triangles'].astype(int); assert np.allclose(N2[:len(BE)],F2[BE])
e=N2[TN]; d1,d2=e[:,1]-e[:,0],e[:,2]-e[:,0]; area=d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]; TN[area<0]=TN[area<0][:,::-1]; print('LOG placa nova:',len(N2),'pontos',len(TN),'faces')
from scipy.spatial import cKDTree
fino_=np.vstack([F2[BE]+(np.roll(F2[BE],-1,0)-F2[BE])*i/6 for i in range(6)]); alvo=np.concatenate([C[BE,2]+(np.roll(C[BE,2],-1)-C[BE,2])*i/6 for i in range(6)]); dif=alvo-altura(fino_); arv=cKDTree(fino_); print('LOG degrau na costura, antes do acerto',abs(dif).max().round(2))
def acerto(p): d,i=arv.query(p,8); w=1/(d+.02)**2; return (dif[i]*w).sum(-1)/w.sum(-1)*ss(1.1,0,d[...,0]) # a malha nova encosta na antiga sem degrau
H=altura(N2); H[:len(BE)]=C[BE,2]; h=.02; gxh=(altura(N2+(h,0))-altura(N2-(h,0)))/(2*h); gzh=(altura(N2+(0,h))-altura(N2-(0,h)))/(2*h); NN=np.stack([-gxh,-gzh,np.ones(len(H))],1); NN/=np.linalg.norm(NN,axis=1)[:,None]; NN[:len(BE)]=V['NORMAL'][BE]
# junto da costura a luz passa de uma malha para a outra sem degrau
db,kb=cKDTree(F2[BE]).query(N2); m=np.maximum(ss(.9,0,db),ss(.2,.37,dist(placa,N2))*ss(1.8,1.,db))[:,None]; NN=NN*(1-m)+V['NORMAL'][BE][kb]*m; NN/=np.linalg.norm(NN,axis=1)[:,None]
# ---- lugar na folha: o maior canto sem nenhuma face
fica=T[~sai]; x0,x1=N2[:,0].min()-.3,N2[:,0].max()+.3; z0,z1=N2[:,1].min()-.3,N2[:,1].max()+.3; lw,la=[2*int(np.ceil(q*DENS/2)) for q in(x1-x0,z1-z0)]; MARG=14; Q=4
oc=raster(V['TEXCOORD_0'][:,0]*R/Q,V['TEXCOORD_0'][:,1]*R/Q,np.zeros(len(P)),fica,R//Q,R//Q)[0]>=0; oc=nd.binary_dilation(oc,iterations=3); S=np.pad(oc.astype(int).cumsum(0).cumsum(1),((1,0),(1,0))); w_,a_=(lw+2*MARG)//Q+1,(la+2*MARG)//Q+1; livre=np.argwhere(S[a_:,w_:]-S[:-a_,w_:]-S[a_:,:-w_]+S[:-a_,:-w_]==0)
assert len(livre),f'não cabe {lw}x{la} na folha'; ly,lx=livre[0]*Q+MARG; print('LOG folha: placa de',lw,'x',la,'em',lx,ly)
UV=np.stack([(lx+(N2[:,0]-x0)*DENS)/R,(ly+(z1-N2[:,1])*DENS)/R],1)
# ---- as imagens da placa
ya,xa=np.mgrid[-MARG:la+MARG,-MARG:lw+MARG]; p=np.stack([x0+(xa+.5)/DENS,z1-(ya+.5)/DENS],-1); ve=lambda M:np.stack([nd.map_coordinates(M[...,c],[(Z1-p[...,1])*DENS-.5,(p[...,0]-X0)*DENS-.5],order=1,mode='nearest') for c in range(M.shape[-1])],-1)
limpo=vis&(dv>.55)&(ocor[...,2]>1.35*ocor[...,0])&(ocor[...,2]>50); limpo=nd.binary_opening(limpo,iterations=2); azul=espalha(ocor,limpo); tr=ocor-nd.gaussian_filter(ocor,(8,8,0)); z_=int((Z1-124.6)*DENS); tira=tr[z_:z_+60,int((4-X0)*DENS):int((14-X0)*DENS)]; tira=np.vstack([tira,tira[::-1]]); tira=np.hstack([tira,tira[:,::-1]]); trama=np.tile(tira,(A//tira.shape[0]+1,L//tira.shape[1]+1,1))[:A,:L]; azul=np.where(limpo[...,None],ocor,azul+trama)
aorm=espalha(oorm,limpo)
GB,BB,lb,ib=abre(BASE); pb_=next(q for q in GB['meshes'][0]['primitives'] if GB['materials'][q['material']]['name']=='M_Dedos'); tb=GB['materials'][pb_['material']]; vb=frente(lb(pb_['attributes']['POSITION']).astype(float),lb(pb_['attributes']['TEXCOORD_0']),lb(pb_['indices']).reshape(-1,3).astype(int),[ib(GB['textures'][tb['pbrMetallicRoughness']['baseColorTexture']['index']]['source'])])[4][0]
po=(p-(.15,125.3))/(SX,SZ)+(CX,125.); luz=nd.map_coordinates(vb.mean(-1),[(Z1-po[...,1])*DENS-.5,(po[...,0]-X0)*DENS-.5],order=1,mode='nearest') # o desenho da peça do Dedos: escamas e filetes
vao=np.minimum.reduce([dist(v,p) for v in vaos]); dO=dist(placa,p); prata=ss(.02,.14,vao)*ss(-.02,-.14,dO); med=np.median(luz[(vao>.25)&(dO<-.25)]); rel=np.clip(luz/med,.45,1.45); rel=1+(rel-1)*prata
vm=np.median(ocor[dentro],0); pr_=np.median(ocor[vis&(dv<-.6)&(ocor.max(-1)<45)],0); print('LOG vermelho',vm,'preto',pr_,'prata do Dedos',med)
verme=vm*(rel[...,None]**np.array([.60,.85,.80])); rng=np.random.default_rng(3); gr_=nd.gaussian_filter(rng.normal(0,1,p.shape[:2]),.8); preto=pr_*(1+.10*gr_[...,None])*(1-.35*ss(-.75,-.2,vao)[...,None])
ehv=ss(-.12,-.02,vao)[...,None]; eha=ss(.24,.31,dO)[...,None]; az=ve(azul)*(1-.38*ss(.9,.25,dO)[...,None]); az=np.where((dist(VELHA,p)>.55)[...,None]&(dO>1)[...,None],ve(azul),az); final=(preto*(1-ehv)+verme*ehv)*(1-eha)+az*eha
ao=1-.45*ss(-.9,-.2,vao)*(vao<0)-.25*ss(.9,.25,dO)*(dO>0); o=ve(aorm); rug=np.median(oorm[dentro],0); rp=np.median(oorm[vis&(dv<-.6)&(ocor.max(-1)<45)],0); pe=(rp*(1-ehv)+rug*ehv)*(1-eha)+o*eha; pe[...,0]=np.clip(255*ao,0,255)*(1-eha[...,0])+np.minimum(pe[...,0],255*ao)*eha[...,0]; pe[...,1]-=14*(rel-1)*prata
fino=(nd.gaussian_filter(luz,.9)-nd.gaussian_filter(luz,7))/med*prata*1.9; nx,ny=-nd.sobel(fino,1)/8,-nd.sobel(fino,0)/8; # o verde desta folha aponta para baixo
nn=np.stack([nx,ny,np.ones_like(nx)],-1); nn/=np.linalg.norm(nn,axis=-1)[...,None]
ys,xs=slice(ly-MARG,ly+la+MARG),slice(lx-MARG,lx+lw+MARG); cor[ys,xs]=np.clip(final,0,255); k=R//orm.shape[0]; peq=pe.reshape(pe.shape[0]//k,k,pe.shape[1]//k,k,3).mean((1,3)); orm[(ly-MARG)//k:(ly-MARG)//k+peq.shape[0],(lx-MARG)//k:(lx-MARG)//k+peq.shape[1]]=np.clip(peq,0,255); nor[ys,xs]=np.clip(127.5+127.5*nn+.5,0,255)
# ---- pesos e o resto de cada ponto novo vêm da malha antiga, no mesmo lugar
iy,ix_=np.clip(((Z1-N2[:,1])*DENS).astype(int),0,A-1),np.clip(((N2[:,0]-X0)*DENS).astype(int),0,L-1); tv=T[fac[iy,ix_]]; wv=W[iy,ix_]; assert vis[iy,ix_].all()
J,w=V['JOINTS_0'],V['WEIGHTS_0']; nj=int(J.max())+1; D=np.zeros((len(N2),nj)); [np.add.at(D,(np.arange(len(N2))[:,None],J[tv[:,c]].astype(int)),w[tv[:,c]]*wv[:,c:c+1]) for c in range(3)]; c4=np.argsort(-D,1,kind='stable')[:,:4]; w4=np.take_along_axis(D,c4,1); w4[w4<.004]=0; w4/=w4.sum(1)[:,None]; c4[w4==0]=0
novo={'POSITION':np.column_stack([N2,H])/100,'NORMAL':NN,'TEXCOORD_0':UV,'JOINTS_0':c4,'WEIGHTS_0':w4}
for k in V:
    if k not in novo: novo[k]=(V[k][tv]*wv[...,None]).sum(1)
    novo[k]=np.asarray(novo[k],V[k].dtype); 
    if k!='TEXCOORD_0': novo[k][:len(BE)]=V[k][BE]
usa,inv=np.unique(fica,return_inverse=True); TT=np.vstack([inv.reshape(-1,3),TN+len(usa)]); VV={k:np.vstack([V[k][usa],novo[k]]) for k in V}
# ---- grava, só com o que ainda é usado
troca={}
def poe(i,a): troca[G['accessors'][i]['bufferView']]=a.tobytes(); x=G['accessors'][i]; x['count']=len(a); x.pop('byteOffset',None); [x.pop(k,None) for k in('min','max')]; return x
for k,i in at.items():
    x=poe(i,VV[k])
    if k=='POSITION': x['min'],x['max']=VV[k].min(0).tolist(),VV[k].max(0).tolist()
poe(pr['indices'],TT.astype(NP[G['accessors'][pr['indices']]['componentType']]).reshape(-1,1))
for i in {i for t in pr['targets'] for i in t.values()}: assert not ler(i).any(),'o corpo tem forma que mexe'; x=poe(i,np.zeros((len(TT)*0+len(VV['POSITION']),3),np.float32)); x['min']=x['max']=[0.]*3
def png(a): b=io.BytesIO(); Image.fromarray(a).save(b,'PNG',compress_level=6); return b.getvalue()
for k,a in zip(ix,(cor,nor,orm)): troca[G['images'][k]['bufferView']]=png(a)
S=bytearray()
for i,v in enumerate(G['bufferViews']):
    b=troca.get(i) or B[v.get('byteOffset',0):v.get('byteOffset',0)+v['byteLength']]; S+=b'\0'*(-len(S)%4); v['byteOffset'],v['byteLength']=len(S),len(b); S+=b
S+=b'\0'*(-len(S)%4); G['buffers'][0]['byteLength']=len(S); G['asset'].setdefault('extras',{})['emblema']='A'; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4)
open(SAI,'wb').write(struct.pack('<4sII',b'glTF',2,28+len(j)+len(S))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(S),b'BIN\0')+bytes(S)); print('LOG',SAI,'pronto:',len(VV['POSITION']),'pontos',len(TT),'faces')

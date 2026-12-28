# fecha as texturas do Mario: o que foi refeito debaixo da capa e dos óculos, os olhos, as sobrancelhas e a pele sem a sombra das lentes; junta sombra, aspereza e metal
# uv run --no-project --with numpy --with scipy --with pillow python 8_texturas.py pasta    (não precisa do Blender: lê rig.npz e uv.npy, que 7_pesos e 6_esqueleto deixam)
import sys,numpy as np
from PIL import Image,ImageDraw,ImageFilter
from scipy import ndimage as nd
from scipy.spatial import cKDTree as KD
S=sys.argv[-1]; P=S+'/bake/'; Z=np.load(S+'/rig.npz'); co=Z['co']-[0,float(Z['DY']),0]; tri,cv,novo=Z['tri'],Z['cv'],Z['novo']; U=np.load(S+'/uv.npy').reshape(-1,3,2).astype(float); rng=np.random.default_rng(4)
K={k:np.load(P+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}; R=K['cor'].shape[0]
fn=np.cross(co[tri[:,1]]-co[tri[:,0]],co[tri[:,2]]-co[tri[:,0]]); fn/=np.linalg.norm(fn,axis=1)[:,None]+1e-20; cen=co[tri].mean(1)
def pontos(fs,res,folga=2.5):
    """os pontos da textura de cada triângulo: linha, coluna, triângulo e pesos dos cantos"""
    L,Cc,F,W=[],[],[],[]
    for f in fs:
        t=U[f]*res-.5; x0,y0=np.floor(t.min(0)-folga).astype(int); x1,y1=np.ceil(t.max(0)+folga).astype(int)+1; xs,ys=np.meshgrid(np.arange(max(x0,0),min(x1,res)),np.arange(max(y0,0),min(y1,res))); xs=xs.ravel(); ys=ys.ravel()
        d=(t[1,0]-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(t[1,1]-t[0,1])
        if abs(d)<1e-9: continue
        a=((xs-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(ys-t[0,1]))/d; b=((t[1,0]-t[0,0])*(ys-t[0,1])-(xs-t[0,0])*(t[1,1]-t[0,1]))/d; e=folga*max(np.linalg.norm(t[1]-t[0]),np.linalg.norm(t[2]-t[1]),np.linalg.norm(t[0]-t[2]))/abs(d); ok=(a>-e)&(b>-e)&(a+b<1+e); fora=np.maximum(np.maximum(-a,-b),a+b-1)[ok]
        w=np.clip(np.stack([1-a-b,a,b],1)[ok],0,1); w/=w.sum(1)[:,None]; L.append(ys[ok]); Cc.append(xs[ok]); F.append(np.full(ok.sum(),f)); W.append(np.c_[w,fora])
    L,Cc,F,W=map(np.concatenate,(L,Cc,F,W)); o=np.argsort(-W[:,3],kind='stable'); return L[o],Cc[o],F[o],W[o,:3] # quem está dentro do triângulo escreve por último
def enche(p):
    a=p[...,3]>.5; _,i=nd.distance_transform_edt(~a,return_indices=True); return p[i[0],i[1],:3]
cor,nor,rm,ao=(enche(K[k]) for k in('cor','nor','rm','ao'))
# ---- o que foi refeito: a cor vem dos vértices, com a trama do pano por cima
mudou=novo[tri].any(1); L,C,F,W=pontos(np.where(mudou)[0],R); pp=np.einsum('ij,ijk->ik',W,co[tri[F]]); c=np.einsum('ij,ijk->ik',W,cv[tri[F]]); p=np.einsum('ij,ij->i',W,novo[tri[F]].astype(float)); sem=K['cor'][L,C,3]<.5; p=np.maximum(np.clip(p*1.6-.3,0,1),sem)
pano=c.max(1)<.35; tr=(np.sin(pp[:,0]*4200+pp[:,2]*2600)*np.sin(pp[:,2]*4200-pp[:,0]*2600))*.010+rng.normal(0,.006,len(p)); c=np.where(pano[:,None],c+tr[:,None],c+rng.normal(0,.008,(len(p),1)))
cor[L,C]=cor[L,C]*(1-p[:,None])+c*p[:,None]; nor[L,C]=nor[L,C]*(1-p[:,None])+np.array([.5,.5,1.])*p[:,None]
l2,c2=L//2,C//2; s=p>.5; pn=pano&s; rm[l2[s],c2[s],2]=0; rm[l2[pn],c2[pn],1]=.86; rm[l2[s&~pano],c2[s&~pano],1]=.62; print('refeito',int(s.sum()))
# ---- riscos escuros entre os dedos (raio que pegou o vão): fica a cor da pele em volta
mh=(abs(co[:,0])>.415)&(co[:,2]<.955); ch=cv.copy(); med=np.median(cv[mh],0); ruim=mh&(cv.max(1)<.62*med.max()); bons=np.where(mh&~ruim)[0]; ch[ruim]=cv[bons][KD(co[bons]).query(co[ruim],k=8)[1]].mean(1); L,C,F,W=pontos(np.where(mh[tri].all(1))[0],R); lim=np.einsum('ij,ijk->ik',W,ch[tri[F]]); e=cor[L,C].max(1)<.62*lim.max(1); cor[L[e],C[e]]=lim[e]+rng.normal(0,.006,(e.sum(),1)); print('riscos',int(e.sum()))
# ---- beira das orelhas: o raio pegou o cabelo de trás
ore=np.where((abs(co[:,0]+.005)>.068)&(co[:,2]>1.585)&(co[:,2]<1.68)&(co[:,1]>-.10)&(co[:,1]<.0))[0]; pl=(cv[ore,0]>1.35*cv[ore,2])&(cv[ore,0]>.33); viz=KD(co[ore]).query_ball_point(co[ore],.006); mai=np.array([pl[v].mean()>.5 for v in viz]); eo=np.zeros(len(co),bool); eo[ore[mai]]=True; so_p=ore[pl]
co_=cv.copy(); co_[ore]=cv[so_p][KD(co[so_p]).query(co[ore],k=6)[1]].mean(1); L,C,F,W=pontos(np.where(eo[tri].all(1))[0],R); lim=np.einsum('ij,ijk->ik',W,co_[tri[F]]); e=cor[L,C].max(1)<.68*lim.max(1); cor[L[e],C[e]]=lim[e]; print('orelha',int(e.sum()))
# ---- manga: nada de branco acima do punho da camisa
uni=np.median(cv[(co[:,2]>1.12)&(co[:,2]<1.35)&(abs(co[:,0])<.2)&(cv.max(1)<.3)],0)
for s in(1,-1):
    a_,b_=np.array([.17*s,.0,1.42]),np.array([.428*s,-.036,1.005]); d_=(b_-a_)/np.linalg.norm(b_-a_); t_=(co-a_)@d_; fs=np.where((t_[tri].min(1)>.30)&(t_[tri].min(1)<.482)&(co[tri][:,:,0].min(1)*s>.27 if s>0 else (-co[tri][:,:,0]).min(1)>.27))[0]
    L,C,F,W=pontos(fs,R); t=((np.einsum('ij,ijk->ik',W,co[tri[F]])-a_)@d_); e=(cor[L,C].min(1)>.16)&(t<.480); cor[L[e],C[e]]=uni+rng.normal(0,.006,(e.sum(),1)); print('manga',int(e.sum()))
# ---- o rosto, visto de frente: tira a sombra das lentes e pinta sobrancelhas e olhos
PX=.00008; XM=-.0063; x0,x1,z0,z1=-.080,.068,1.585,1.695; LX,LZ=int((x1-x0)/PX),int((z1-z0)/PX); ao_px=lambda x,z:((x-x0)/PX,(z1-z)/PX)
fr=np.where((cen[:,1]<-.07)&(cen[:,2]>z0)&(cen[:,2]<z1)&(cen[:,0]>x0)&(cen[:,0]<x1)&(fn[:,1]<-.05))[0]; L,C,F,W=pontos(fr,R); pf=np.einsum('ij,ijk->ik',W,co[tri[F]]); u,v=ao_px(pf[:,0],pf[:,2]); ui,vi=np.clip(u.astype(int),0,LX-1),np.clip(v.astype(int),0,LZ-1)
im=np.zeros((LZ,LX,3)); n=np.zeros((LZ,LX)); np.add.at(im,(vi,ui),cor[L,C]); np.add.at(n,(vi,ui),1); a=n>0; im[a]/=n[a][:,None]; _,i=nd.distance_transform_edt(~a,return_indices=True); im=im[i[0],i[1]]; im=nd.gaussian_filter(im,(1,1,0))
gx,gz=np.meshgrid(x0+(np.arange(LX)+.5)*PX,z1-(np.arange(LZ)+.5)*PX); lado=np.abs(gx-XM) # distância do meio do rosto: os dois olhos são espelhados
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
D=lambda cx,cz,rx,rz:np.hypot((lado-cx)/rx,(gz-cz)/rz)
suja=(D(.036,1.6485,.031,.024)<1)|(lado<.022)&(abs(gz-1.6485)<.013)|(D(.038,1.631,.026,.016)<1)|(D(.0185,1.632,.0085,.013)<1) # onde a lente sombreava e onde a armação passava
# preenche a pele a partir da borda, do grosso para o fino
def preenche(im,m):
    if min(m.shape)<24: 
        f=im.copy(); f[m]=im[~m].mean(0)
    else:
        w=(~m).astype(float); h,l=m.shape[0]//2*2,m.shape[1]//2*2; sw=lambda q:q[:h,:l].reshape(h//2,2,l//2,2,*q.shape[2:]).sum((1,3)); wb=sw(w); ib=sw(im*w[...,None])/np.maximum(wb,1e-9)[...,None]; b=preenche(ib,wb<.5); f=im.copy(); g=np.stack([nd.zoom(b[...,k],(m.shape[0]/b.shape[0],m.shape[1]/b.shape[1]),order=1,mode='nearest',grid_mode=True) for k in range(3)],-1); f[m]=g[m]
    for _ in range(30): t=(np.roll(f,1,0)+np.roll(f,-1,0)+np.roll(f,1,1)+np.roll(f,-1,1))/4; f[m]=t[m]
    return f
base_=np.where(im.max(-1,keepdims=True)<.33,np.nan,im); esc=np.isnan(base_[...,0]); im2=preenche(np.where(esc[...,None],0,im),suja|esc); k=nd.gaussian_filter(suja.astype(float),9)[...,None]; pele=im*(1-k)+im2*k
gr=nd.gaussian_filter(rng.normal(0,1,(LZ,LX)),2.2); gr/=gr.std(); gr2=nd.gaussian_filter(rng.normal(0,1,(LZ,LX)),14); gr2/=gr2.std(); pele=pele*(1+(gr*.012+gr2*.018)[...,None]*k) # poros e manchas leves
pele*=1-.10*np.exp(-(D(.034,1.6455,.018,.0055))**2)[...,None]*np.array([.6,1.,1.1]) # a pálpebra é um pouco mais avermelhada
# sobrancelhas grossas, fio a fio
T=3; tela=Image.new('L',(LX*T,LZ*T),0); dr=ImageDraw.Draw(tela); bx=np.array([.0165,.027,.040,.051,.0615]); bz=np.array([1.6518,1.6556,1.6586,1.6572,1.6520]); bh=np.array([.0062,.0072,.0062,.0045,.0016])
for s in(1,-1):
    for _ in range(1500):
        q=rng.uniform(.0165,.0615); h=np.interp(q,bx,bh); w=rng.uniform(-.5,.5); zc=np.interp(q,bx,bz)+w*h; e=np.interp(q,bx,[1.25,.75,.35,-.15,-.5])-w*.7+rng.normal(0,.13); c=rng.uniform(.0032,.0062)*(.6+.4*h/.007); pts=[]
        for t in np.linspace(0,1,5): an=e-.45*t; pts.append(ao_px(XM+s*(q+np.cos(an)*c*t),zc+np.sin(an)*c*t-h*.12))
        dr.line([(a*T,b*T) for a,b in pts],fill=int(rng.uniform(120,235)),width=2 if rng.random()<.6 else 3)
fio=np.asarray(tela.filter(ImageFilter.GaussianBlur(1.0)).resize((LX,LZ),Image.LANCZOS)).astype(float)/255; fundo=nd.gaussian_filter(fio,9); al=np.clip(fio*.92+fundo*.38,0,.96)[...,None]; pele=pele*(1-al)+np.array([.115,.078,.058])*al
# olho: o recorte das pálpebras medido na malha
ux=np.array([.0193,.0225,.0275,.0335,.0390,.0445,.0480]); uz=np.array([1.6374,1.6400,1.6424,1.6433,1.6425,1.6402,1.6386]); lz_=np.array([1.6370,1.6346,1.6329,1.6324,1.6332,1.6354,1.6382])
from scipy.interpolate import PchipInterpolator as PI
cima,baixo=PI(ux,uz)(np.clip(lado,ux[0],ux[-1])),PI(ux,lz_)(np.clip(lado,ux[0],ux[-1])); dentro=(lado>ux[0])&(lado<ux[-1]); fz=np.where(dentro,np.minimum(cima-gz,gz-baixo),-1.); ab=ss(-.00012,.00022,fz)[...,None]
cx,cz=.0336,1.6389; ri=.0062; dx,dz=lado-cx,gz-cz; r=np.hypot(dx,dz)/ri; an=np.arctan2(dz,dx)
esclera=np.array([.72,.685,.655])*(1-.30*ss(.008,.0145,abs(dx)))[...,None]; esclera=esclera*(1-.05*np.clip(gr2,-1,2)[...,None]*np.array([.2,1,1])); canto=np.exp(-((lado-ux[0]-.0008)/.0016)**2)[...,None]; esclera=esclera*(1-canto*.75)+np.array([.62,.33,.30])*canto*.75
raios=sum(np.sin(an*f+rng.uniform(0,6.3)+np.sin(an*3+f)*.6)*g for f,g in((29,.35),(47,.3),(71,.25),(13,.25))); ouro,verm_=np.array([.74,.44,.11]),np.array([.50,.11,.045]) # íris de brasa: dourada por dentro, vermelha na borda
iris=ouro*(1-ss(.42,.86,r))[...,None]+verm_*ss(.42,.86,r)[...,None]; iris=iris*(1+.16*raios*ss(.33,.5,r)*(1-ss(.85,1,r)))[...,None]; iris*=(1-.78*ss(.84,1.0,r))[...,None]; iris*=(1-.35*ss(-.1,.9,dz/ri))[...,None]; iris*=(1+.35*ss(.1,.9,-dz/ri)*(1-ss(.8,1,r)))[...,None]
pup=(1-ss(.30,.37,r))[...,None]; iris=iris*(1-pup)+np.array([.015,.01,.01])*pup; m_=(1-ss(.96,1.04,r))[...,None]; olho=esclera*(1-m_)+iris*m_
sd=np.sign(gx-XM); br=np.exp(-(((gx-(XM+sd*cx)+.0019)/.00085)**2+((gz-cz-.0021)/.00095)**2))[...,None]+.35*np.exp(-(((gx-(XM+sd*cx)-.0021)/.0007)**2+((gz-cz+.0024)/.0006)**2))[...,None]; olho=olho*(1-np.clip(br,0,1))+np.clip(br,0,1)
olho*=(1-.55*np.exp(-np.clip(cima-gz,0,1)/.0011))[...,None]; olho*=(1-.18*np.exp(-np.clip(gz-baixo,0,1)/.0006))[...,None]; pele=pele*(1-ab)+olho*ab
# contorno das pálpebras: a linha dos cílios em cima, escura e mais grossa por fora; embaixo só um fio; e a dobra da pálpebra
li=np.exp(-np.where(gz>cima,(gz-cima)/.00055,(cima-gz)/.00030)**2)*np.interp(lado,[ux[0]-.0002,ux[0]+.002,.034,.046,ux[-1]+.0022],[0,.55,.92,1,0])*(abs(gz-cima)<.004); lb=np.exp(-((gz-baixo+.0001)/.00032)**2)*np.interp(lado,[ux[0],.028,.044,ux[-1]],[0,.28,.62,.75])*dentro
rab=np.exp(-((gz-(1.6386+(lado-ux[-1])*.35))/.00035)**2)*((lado>ux[-1]-.0004)*(1-ss(0,.0028,lado-ux[-1]))); al=np.clip(np.maximum(np.maximum(li,lb),rab*.8),0,1)[...,None]; pele=pele*(1-al)+np.array([.055,.035,.03])*al
tela=Image.new('L',(LX*T,LZ*T),0); dr=ImageDraw.Draw(tela)
for s in(1,-1):
    for q in np.linspace(ux[0]+.003,ux[-1]+.0008,62):
        q+=rng.normal(0,.00015); zc=float(PI(ux,uz)(min(q,ux[-1]))); c=np.interp(q,[ux[0],.034,.046],[.0010,.0021,.0029])*rng.uniform(.75,1.1); e=np.interp(q,[ux[0],.032,.048],[2.1,1.35,.45]); dr.line([(a*T,b*T) for a,b in(ao_px(XM+s*(q+np.cos(e-.3*t)*c*t),zc+np.sin(e-.1+.35*t)*c*t) for t in(0,.5,1))],fill=215,width=2)
fio=np.asarray(tela.filter(ImageFilter.GaussianBlur(.8)).resize((LX,LZ),Image.LANCZOS)).astype(float)[...,None]/255; pele=pele*(1-fio*.85)+np.array([.05,.03,.025])*fio*.85
dob=np.exp(-((gz-cima-.0024-.0006*np.sin(np.clip((lado-ux[0])/(ux[-1]-ux[0]),0,1)*np.pi))/.00045)**2)*ss(ux[0],.026,lado)*(1-ss(.044,.050,lado)); pele*=(1-.30*dob)[...,None]
Image.fromarray((np.clip(pele,0,1)*255).astype(np.uint8)).save(S+'/rosto.png')
# volta para a textura; fora da área pintada fica a original
pint=np.maximum(nd.gaussian_filter((suja|esc&(D(.036,1.650,.036,.030)<1)).astype(float),7),0); pint=np.clip(pint*1.4,0,1)*(gz>1.60); w=nd.map_coordinates(pint,[v-.5,u-.5],order=1)*ss(.05,.3,-fn[F][:,1]); novo_=np.stack([nd.map_coordinates(pele[...,k],[v-.5,u-.5],order=1) for k in range(3)],1); cor[L,C]=cor[L,C]*(1-w[:,None])+novo_*w[:,None]
ol=nd.map_coordinates(ab[...,0],[v-.5,u-.5],order=1)*(fn[F][:,1]<-.2); nor[L,C]=nor[L,C]*(1-ol[:,None])+np.array([.5,.5,1.])*ol[:,None]; l2,c2=L//2,C//2; rm[l2,c2,1]=np.where(ol>.5,.12,np.where(w>.5,.55,rm[l2,c2,1])); rm[l2[w>.3],c2[w>.3],2]=0; ao[l2[ol>.5],c2[ol>.5]]=np.maximum(ao[l2[ol>.5],c2[ol>.5]],.8)
def grava(p,nome): Image.fromarray((np.clip(p,0,1)[::-1]*255+.5).astype(np.uint8)).save(P+nome+'.png')
metal=np.clip((rm[...,2]-.45)*1.6,0,.9); grava(cor,'T_Mario_Cor'); grava(nor,'T_Mario_Normal'); grava(np.dstack([.25+.75*ao[...,0],np.clip(rm[...,1],.12,1),metal]),'T_Mario_ORM'); print('fim, metal',np.percentile(rm[...,2],[50,90,99]).round(2))

# fecha as texturas do Roveda: o que foi refeito debaixo da capa, a armadura de metal e a pele e o cabelo, que no original vinham pintados como se fossem de metal (era o que deformava o rosto com luz)
# uv run --no-project --with numpy --with scipy --with pillow python 8_texturas.py pasta    (não precisa do Blender: lê rig.npz e uv.npy, que 7_pesos e 6_esqueleto deixam)
import sys,numpy as np
from PIL import Image
from scipy import ndimage as nd
S=sys.argv[-1]; P=S+'/bake/'; Z=np.load(S+'/rig.npz'); co=Z['co']-[0,float(Z['DY']),0]; tri,cv,novo,W_,N=Z['tri'],Z['cv'],Z['novo'],Z['W'],list(Z['N']); U=np.load(S+'/uv.npy').reshape(-1,3,2).astype(float); rng=np.random.default_rng(4)
K={k:np.load(P+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}; R=K['cor'].shape[0]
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
def enche(p): a=p[...,3]>.5; _,i=nd.distance_transform_edt(~a,return_indices=True); return p[i[0],i[1],:3]
cor,nor,rm,ao=(enche(K[k]) for k in('cor','nor','rm','ao')); r2=rm.shape[0]
# ---- o que foi refeito: a cor vem dos vértices, com a trama do pano por cima
L,C,F,W=pontos(np.where(novo[tri].any(1))[0],R); pp=np.einsum('ij,ijk->ik',W,co[tri[F]]); c=np.einsum('ij,ijk->ik',W,cv[tri[F]]); p=np.einsum('ij,ij->i',W,novo[tri[F]].astype(float)); sem=K['cor'][L,C,3]<.5; p=np.maximum(np.clip(p*1.6-.3,0,1),sem)
c=c+((np.sin(pp[:,0]*4200+pp[:,2]*2600)*np.sin(pp[:,2]*4200-pp[:,0]*2600))*.010+rng.normal(0,.006,len(p)))[:,None]; cor[L,C]=cor[L,C]*(1-p[:,None])+c*p[:,None]; nor[L,C]=nor[L,C]*(1-p[:,None])+np.array([.5,.5,1.])*p[:,None]; l2,c2=L//2,C//2; s=p>.5; rm[l2[s],c2[s],2]=0; rm[l2[s],c2[s],1]=.82; print('refeito',int(s.sum()))
# ---- a cabeça: pele e cabelo não são metal
cab=W_[:,N.index('Head')]+W_[:,N.index('Neck')]>.35; quente=(cv[:,2]<.74*cv[:,0])&(cv[:,0]>.12)|(co[:,2]>1.60); cab&=quente&~Z['forro']; L,C,F,W=pontos(np.where(cab[tri].any(1))[0],R); p=np.einsum('ij,ij->i',W,cab[tri[F]].astype(float)); c=cor[L,C]; g=c[:,1]/np.maximum(c[:,0],.01); b=c[:,2]/np.maximum(c[:,0],.01)
pele=(c[:,0]>.36)&(b<.80); k=p*np.where(pele,.75,.35); nor[L,C]=nor[L,C]*(1-k[:,None])+np.array([.5,.5,1.])*k[:,None]; l2,c2=L//2,C//2; s=p>.4; print('metal na cabeça, antes',np.percentile(rm[l2[s],c2[s],2],[50,90,99]).round(2),'aspereza',np.percentile(rm[l2[s],c2[s],1],[1,10,50]).round(2)); rm[l2[s],c2[s],2]=0; rm[l2[s],c2[s],1]=np.where(pele[s],.54,.60)
# ---- a armadura: vinho de metal acetinado, prata polida, grafite; pano sem brilho de metal
c=cor[::R//r2,::R//r2]; mx,mn=c.max(-1),c.min(-1); cabeca=np.zeros((r2,r2),bool); cabeca[l2[s],c2[s]]=True; cabeca=nd.binary_dilation(cabeca,iterations=3)
vinho=(c[...,0]>1.32*c[...,1])&(c[...,0]>.20); prata=(mn>.34)&(mx-mn<.20); ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); k=nd.gaussian_filter((vinho|prata).astype(float),1.2)*~cabeca; m=rm[...,2]; print('metal original',np.percentile(m[~cabeca],[10,50,90]).round(2),'aspereza',np.percentile(rm[...,1][~cabeca],[10,50,90]).round(2))
rm[...,2]=np.where(cabeca,0,np.maximum(np.clip((m-.45)*1.3,0,.75),k*np.where(prata,.92,.72))); rm[...,1]=np.where(cabeca,rm[...,1],np.clip(rm[...,1]*(1-.25*k),np.where(prata,.24,.33),1))
# ---- a beira de dentro da gola: a foto tinha uma franja clara de pele; vira o forro vinho, fosco
gola=(co[:,2]>1.455)&(co[:,2]<1.60)&~cab; L,C,F,W=pontos(np.where(gola[tri].all(1)&Z['forro'][tri].any(1))[0],R); c=cor[L,C]; lz=c@np.array([.3,.59,.11]); e=(lz>.30)&(c[:,2]<.80*c[:,0])|(c.min(1)>.30); e&=Z['forro'][tri[F]].any(1); cor[L[e],C[e]]=np.array([.300,.170,.225])*(.55+.6*lz[e][:,None]); nor[L,C]=nor[L,C]*.35+np.array([.5,.5,1])*.65; rm[L//2,C//2,2]=np.minimum(rm[L//2,C//2,2],.35); rm[L//2,C//2,1]=np.maximum(rm[L//2,C//2,1],.5); print('gola',int(e.sum()))
def grava(p,nome): Image.fromarray((np.clip(p,0,1)[::-1]*255+.5).astype(np.uint8)).save(P+nome+'.png')
grava(cor,'T_Roveda_Cor'); grava(nor,'T_Roveda_Normal'); grava(np.dstack([.25+.75*ao[...,0],rm[...,1],rm[...,2]]),'T_Roveda_ORM'); print('fim')

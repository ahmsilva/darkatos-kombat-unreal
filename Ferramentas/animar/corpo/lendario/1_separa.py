# tira os óculos do Raff transformado e fecha a pele onde a armação encostava. O modelo não tem lente: a pele do rosto existe inteira atrás deles
#   uv run --no-project --with numpy --with scipy --with pillow --with matplotlib python 1_separa.py <original.glb> <pasta de trabalho>
# Deixa na pasta: corpo.npz (a malha sem eles) e fica.npy, que diz a 5_assa.py quais triângulos do original valem
import sys,os,json,struct; sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','mario')); from comum import *; import scipy.sparse as sp, scipy.sparse.csgraph as cg
from scipy.spatial import cKDTree as KD
glb,S=sys.argv[1:3]; rngj=np.random.default_rng(3); os.makedirs(S+'/tex',exist_ok=True); os.makedirs(S+'/bake',exist_ok=True)
f=open(glb,'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n))
for im in G['images']: v=G['bufferViews'][im['bufferView']]; f.seek(28+n+v['byteOffset']); q=im.get('name','').lower(); open(S+'/tex/'+('novo_cor.jpg' if 'basecolor' in q else 'novo_normal.png' if 'normal' in q else 'novo_rm.jpg'),'wb').write(f.read(v['byteLength']))
co,tri,uv=le(glb); nv=len(co); c=cores(tri,uv,nv,S+'/tex/novo_cor.jpg'); E=arestas(tri); N=normais(co,tri); x,y,z=co.T; ax=abs(x); mx=c.max(1)
A=sp.coo_matrix((np.ones(len(E)*2),(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(nv,nv)).tocsr()
verde=(c[:,1]>c[:,0]*1.25)&(c[:,1]>c[:,2]*1.25)
# ---- a armação: o que tem ar entre ele e a pele, e as hastes, escuras, ao lado da cabeça
reg=(z>1.558)&(z<1.612)&(y<.04)&(y>-.10)&(ax<.095)&~verde
m=co[tri].mean(1); ts=co[tri][(m[:,2]>1.54)&(m[:,2]<1.63)&(m[:,1]<.05)&(abs(m[:,0])<.12)]
def raio(P,d,ts,ini,fim):
    a,e1,e2=ts[:,0],ts[:,1]-ts[:,0],ts[:,2]-ts[:,0]; h=np.cross(d,e2); det=(e1*h).sum(1); ok=abs(det)>1e-14; a,e1,e2,h,det=a[ok],e1[ok],e2[ok],h[ok],det[ok]; n=np.zeros(len(P),int)
    for k in range(0,len(P),400):
        s=P[k:k+400,None]-a[None]; u=(s*h).sum(-1)/det; q=np.cross(s,e1[None]); v=(q@d)/det; t=(q*e2).sum(-1)/det; n[k:k+400]=((u>=0)&(v>=0)&(u+v<=1)&(t>ini)&(t<fim)).sum(1)
    return n
oc=np.zeros(nv,bool); v=np.where(reg&(y<-.045))[0]; oc[v[raio(co[v],np.array([0,1.,0]),ts,.0005,.050)>0]]=True
for s in(1,-1): v=np.where(reg&(x*s>.055)&(z>1.585))[0]; oc[v[raio(co[v],np.array([-s*1.,0,0]),ts,.0005,.022)>0]]=True
narina=(z<1.566)&(ax<.020)&(y<-.052); escuro=reg&(mx<.30)&~narina; oc=(oc|escuro)&~narina&~((ax<.0135)&(z<1.578))
def comp(q):
    i=np.where(q)[0]; n,l=cg.connected_components(A[i][:,i],directed=False); L=np.full(nv,-1); L[i]=l; return L
for _ in range(3): k=(A@oc.astype(float))/np.asarray(A.sum(1)).ravel(); oc=np.where(k>.5,True,np.where(k<.28,False,oc))&reg
L=comp(oc); k=np.bincount(L[L>=0]); print('LOG óculos',int(oc.sum()),'pedaços',np.sort(k)[::-1][:6]); oc&=np.isin(L,np.where(k>=80)[0])
for _ in range(2): oc|=(A@oc.astype(float)>0)&(z<1.616)&~verde
print('LOG óculos',co[oc].min(0).round(3),co[oc].max(0).round(3))
fica=~oc[tri].any(1); L=np.full(nv,-1); usa=np.unique(tri[fica]); B=sp.coo_matrix((np.ones(fica.sum()*2),(np.r_[tri[fica][:,0],tri[fica][:,1]],np.r_[tri[fica][:,1],tri[fica][:,2]])),(nv,nv)).tocsr(); nn_,l=cg.connected_components(B,directed=False); k=np.bincount(l); fica&=k[l[tri[:,0]]]>400 # lascas soltas
np.save(S+'/fica.npy',fica); us=np.unique(tri[fica]); mapa=np.full(nv,-1); mapa[us]=np.arange(len(us)); P,T=co[us],mapa[tri[fica]]; print('LOG tirou',int((~fica).sum()),'triângulos de',len(tri))
# ---- fecha os buracos: cada beira é aberta no plano dela e preenchida com pontos a cada 0,9 mm
def beiras(T):
    e=np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]); NB=int(T.max())+1; ch=e[:,0].astype(np.int64)*NB+e[:,1]; so=~np.isin(ch,e[:,1].astype(np.int64)*NB+e[:,0]); prox={}
    for a,b in e[so]: prox.setdefault(b,[]).append(a) # o buraco corre ao contrário dos triângulos em volta
    R=[]
    while prox:
        a=next(iter(prox)); v=[a]
        while True:
            q=prox.get(v[-1])
            if not q: break
            b=q.pop()
            if not q: del prox[v[-1]]
            if b in v: k=v.index(b); R.append(v[k:]); v=v[:k+1]; continue
            v.append(b)
    return [np.array(r) for r in R if len(r)>=3]
from scipy.spatial import Delaunay; from matplotlib.path import Path
rosto=(P[:,2]>1.55)&(P[:,2]<1.62)&(P[:,1]<.05); Pn=[P]; Tn=[T]; tot=len(P); feitos=[]
for r in beiras(T):
    if not rosto[r].all(): continue
    if len(r)<6: Tn.append(np.stack([np.full(len(r)-2,r[0]),r[1:-1],r[2:]],1)); continue
    q=P[r]; c0=q.mean(0); w=np.cross(q-c0,np.roll(q,-1,0)-c0).sum(0); w/=np.linalg.norm(w); u=np.cross(w,[0,0,1.]); u/=np.linalg.norm(u); v=np.cross(w,u); q2=np.stack([(q-c0)@u,(q-c0)@v],1); pol=Path(np.r_[q2,q2[:1]]); g_=[np.arange(q2[:,k].min(),q2[:,k].max(),.0009) for k in(0,1)]; gx,gy=np.meshgrid(*g_); g2=np.stack([gx.ravel()+rngj.normal(0,1e-5,gx.size),gy.ravel()],1); g2=g2[pol.contains_points(g2)] if len(g2) else g2
    if len(g2): g2=g2[KD(q2).query(g2)[0]>.0006]
    t2=np.r_[q2,g2]; D_=Delaunay(t2).simplices; D_=D_[pol.contains_points(t2[D_].mean(1))]; a_,b_=t2[D_[:,1]]-t2[D_[:,0]],t2[D_[:,2]]-t2[D_[:,0]]; s_=a_[:,0]*b_[:,1]-a_[:,1]*b_[:,0]; D_=np.where((s_<0)[:,None],D_[:,::-1],D_)
    dd,jj=KD(q2).query(g2,k=4) if len(g2) else (np.zeros((0,4)),np.zeros((0,4),int)); pe=1/(dd+1e-5); alt=(((q[jj]-c0)@w)*pe).sum(1)/pe.sum(1); Pn.append(c0+g2[:,:1]*u+g2[:,1:]*v+alt[:,None]*w); mp_=np.r_[r,tot+np.arange(len(g2))]; Tn.append(mp_[D_]); tot+=len(g2); feitos.append((len(r),len(g2),c0.round(3).tolist()))
print('LOG buracos',feitos); P2=np.concatenate(Pn); T2=np.concatenate(Tn).astype(int)
for _ in range(3): # frestas que sobraram na beira
    r_=[r for r in beiras(T2) if len(r)<14 and ((P2[r,2]>1.55)&(P2[r,2]<1.62)&(P2[r,1]<.05)).all()]; print('LOG frestas',len(r_))
    if not r_: break
    T2=np.concatenate([T2]+[np.stack([np.full(len(r)-2,r[0]),r[1:-1],r[2:]],1) for r in r_])
novo=np.arange(len(P2))>=len(P); E2=arestas(T2); A2=sp.coo_matrix((np.ones(len(E2)*2),(np.r_[E2[:,0],E2[:,1]],np.r_[E2[:,1],E2[:,0]])),(len(P2),)*2).tocsr(); g=np.maximum(np.asarray(A2.sum(1)).ravel(),1)
sol=novo.copy()
for _ in range(3): sol|=(A2@sol.astype(float)>0)&(P2[:,2]>1.55)&(P2[:,2]<1.62)
i=np.where(sol)[0]; Lp=(sp.diags(1/g)@A2-sp.identity(len(P2))).tocsr(); Bi=(Lp@Lp-.06*Lp).tocsr(); K=Bi[i][:,i].tocsc(); r=np.setdiff1d(np.unique(Bi[i].indices),i); import scipy.sparse.linalg as sl; lu=sl.splu(K); d=-(Bi[i][:,r]@P2[r]); P2=P2.copy(); P2[i]=np.stack([lu.solve(d[:,j]) for j in range(3)],1) # a superfície mais lisa que emenda com a pele em volta
np.savez(S+'/corpo.npz',co=P2,tri=T2,novo=sol)
cor=np.full((len(P2),3),.72); cor[sol]=(.95,.55,.4); foto(P2,T2,cor,S+'/sem_oculos.png',[((0,-.05,1.575),.17,g_,e_) for g_,e_ in((0,0),(40,5),(-60,0),(0,-25))],700)

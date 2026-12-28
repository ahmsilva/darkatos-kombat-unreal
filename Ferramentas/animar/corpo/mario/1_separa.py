# separa o modelo do Mario em corpo e capa, tira os óculos e refaz o uniforme que a capa cobria (ombros, costas e mangas)
#   uv run --no-project --with numpy --with scipy --with pillow --with matplotlib --with pymeshlab python 1_separa.py <original.glb> <pasta de trabalho>
# Deixa na pasta: corpo.npz e capa/folha.npz (as duas malhas), corpo_cor.npz (a cor do que foi refeito) e fica.npy, que diz a 5_assa.py quais triângulos do original valem para cada uma
import sys,os,time,json,struct; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from comum import *; import scipy.sparse as sp, scipy.sparse.csgraph as cg, scipy.sparse.linalg as sl, pymeshlab as pl; from scipy.spatial import cKDTree as KD; from scipy.ndimage import gaussian_filter1d as gf
glb,S=sys.argv[1:3]; t0=time.time(); os.makedirs(S+'/tex',exist_ok=True); os.makedirs(S+'/bake',exist_ok=True); os.makedirs(S+'/capa/bake',exist_ok=True)
f=open(glb,'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n))
for im in G['images']: v=G['bufferViews'][im['bufferView']]; f.seek(28+n+v['byteOffset']); q=im.get('name','').lower(); open(S+'/tex/'+('novo_cor.jpg' if 'basecolor' in q else 'novo_normal.png' if 'normal' in q else 'novo_rm.jpg'),'wb').write(f.read(v['byteLength']))
co,tri,uv=le(glb); nv=len(co); c=cores(tri,uv,nv,S+'/tex/novo_cor.jpg'); E=arestas(tri); N=normais(co,tri); x,y,z=co.T; mx=c.max(1)
A=sp.coo_matrix((np.ones(len(E)*2),(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(nv,nv)).tocsr(); gr=np.asarray(A.sum(1)).ravel()
def maioria(q,v=4):
    for _ in range(v): k=(A@q.astype(float))/gr; q=np.where(k>.55,True,np.where(k<.45,False,q))
    return q
def comp(q,sem=None):
    i=np.where(q)[0]; n,l=cg.connected_components(A[i][:,i],directed=False); 
    if sem is None: L=np.full(nv,-1); L[i]=l; return L
    k=np.argmin(((co[i]-np.array(sem))**2).sum(1)); r=np.zeros(nv,bool); r[i[l==l[k]]]=True; return r
# ---- óculos: na frente do rosto ou ao lado da cabeça, com ar por trás
reg=(z>1.606)&(z<1.668)&(y<.03)&(y>-.21)&(abs(x)<.095)
# ---- capa
ax=abs(x); bolso=(x>.045)&(x<.153)&(y<-.12)&(z>1.353)&(z<1.417)
sat=(c[:,0]-c[:,1:].min(1)); pele=(c[:,0]>.35)&(c[:,2]/np.maximum(c[:,0],.01)>.33)&(c[:,2]/np.maximum(c[:,0],.01)<.72)&(c[:,1]/np.maximum(c[:,0],.01)<.80)
K=comp((mx>.30)&(z<1.53)&(z>.25)&~bolso,(0,.145,1.))
# mãos e punhos: cortados pelo caminho mais curto a partir de sementes
sm=np.array([1.,1,1]); mao=np.zeros(nv,bool)
for s in(1,-1):
    P=np.array([.45*s,-.06,.95]); perto=K&(np.linalg.norm(co-P,axis=1)<.24)&(z<1.10)&(x*s>.3)&(y<.12)
    br=np.array([.17*s,.0,1.42]); pu=np.array([.425*s,-.035,1.01]); d=(pu-br)/np.linalg.norm(pu-br); t=(co-pu)@d; r=np.linalg.norm(co-pu-t[:,None]*d,axis=1)
    if s==1: print('eixo',d.round(2))
    verm=perto&(c[:,0]>.45)&(c[:,2]<.30*c[:,0]); s_m=perto&pele&(t>.0)&~verm; cp=comp(s_m,(.455*s,-.08,.93)); s_c=verm|(perto&(y>.055))
    i=np.where(perto)[0]; B=A[i][:,i].tocoo(); w=np.linalg.norm(co[i[B.row]]-co[i[B.col]],axis=1)+.15*np.linalg.norm(c[i[B.row]]-c[i[B.col]],axis=1); G=sp.coo_matrix((w,(B.row,B.col)),B.shape).tocsr()
    dm=cg.dijkstra(G,indices=np.where(cp[i])[0],min_only=True); dc=cg.dijkstra(G,indices=np.where(s_c[i])[0],min_only=True); mao[i[dm<dc]]=True; print('mao',cp.sum(),s_c.sum(),(dm<dc).sum())
K&=~mao; K=comp(maioria(K),(0,.145,1.))
# buracos escuros (dobras) dentro da capa
L=comp(~K); k=np.bincount(L[L>=0]); 
for i in np.where(k<3000)[0]:
    q=L==i; viz=(A@q.astype(float)>0)&~q
    if K[viz].all() and not (z[q].mean()>1.35 and y[q].mean()<-.1): K[q]=True
print('capa',K.sum(),round(time.time()-t0,1))
# gola dobrada
from matplotlib.path import Path
G_=[(.0966,-.126),(.1385,-.097),(.1397,-.091),(.130,-.049),(.121,-.024),(.100,.0065),(.081,.0237),(.0565,.034),(0,.0397),(-.031,.038),(-.0656,.030),(-.10,.016),(-.121,-.001),(-.136,-.028),(-.144,-.062),(-.1485,-.091),(-.144,-.0996),(-.102,-.126)]
gola=K&(z>1.43)&Path(G_).contains_points(co[:,:2])
# dentro e fora
C=np.stack([np.clip(x,-.2,.2),np.full(nv,-.03),z],1); D=np.linalg.norm(co-C,axis=1)
for s in(1,-1):
    a,b=np.array([.17*s,.0,1.42]),np.array([.45*s,-.04,.965]); t=np.clip((co-a)@(b-a)/((b-a)@(b-a)),0,1); q=a+t[:,None]*(b-a); d=np.linalg.norm(co-q,axis=1); m=d<D; C[m]=q[m]; D[m]=d[m]
ra=co-C; ra/=np.linalg.norm(ra,axis=1)[:,None]+1e-9; fora=(ra*N).sum(1); pano=K&~gola
for _ in range(12): fora=np.where(pano,.5*fora+.5*(A@(fora*pano))/np.maximum(A@pano.astype(float),1),0)

# de que lado: sementes certas e, no resto, o caminho mais curto, que custa a dobrar quinas
i=np.where(pano)[0]; B=A[i][:,i].tocoo(); w=np.linalg.norm(co[i[B.row]]-co[i[B.col]],axis=1)*(1+12*np.clip(1-(N[i[B.row]]*N[i[B.col]]).sum(1),0,2)); G=sp.coo_matrix((w,(B.row,B.col)),B.shape).tocsr()
alto=(z>1.36)
tr=(z<1.2)&(y>.02); sf=pano&((fora>.6)|alto&(fora>.1)|tr&(N[:,1]>.35)); sd=pano&(fora<-.6)&~alto&~(tr&(N[:,1]>-.2))|pano&tr&(N[:,1]<-.35)&(fora<.3)
def maior(q):
    L=comp(q); k=np.bincount(L[L>=0]); return L==k.argmax()
sf=maior(sf); 
df=cg.dijkstra(G,indices=np.where(sf[i])[0],min_only=True); dn=cg.dijkstra(G,indices=np.where(sd[i])[0],min_only=True); F=np.zeros(nv,bool); F[i]=df<=dn; F=maior(maioria(F&pano,6))
for v in range(3): # ilhas do outro lado dentro dela
    L=comp(pano&~F); k=np.bincount(L[L>=0]); 
    for j in np.where(k<1500)[0]: F[L==j]=True
T=KD(co[i]); dupla=np.zeros(nv,bool); f=np.where(F)[0]
for prof in(.008,.012,.016,.022,.03):
    dd,j=T.query(co[f]-N[f]*prof,k=8,distance_upper_bound=.009); ok=(dd<1)&((N[i[np.minimum(j,len(i)-1)]]*N[f][:,None]).sum(-1)<-.25)&~F[i[np.minimum(j,len(i)-1)]]; dupla[f]|=ok.any(1)
dupla|=(z<1.27)&(D>.15)|(z<.97)|((z<1.25)&(y>.075))
dupla=maioria(dupla&F,14)&F; L=comp(F&~dupla); k=np.bincount(L[L>=0]); dupla|=F&(L!=k.argmax()); L=comp(dupla); k=np.bincount(L[L>=0]); 
for j in np.where(k<1500)[0]: dupla[L==j]=False
print('fora',F.sum(),'dentro',(pano&~F).sum(),'dupla',dupla.sum(),'gola',gola.sum(),round(time.time()-t0,1))
# ---- óculos: o que tem ar entre ele e a pele
t3=co[tri]; m=t3.mean(1)
def raio(P,d,ts,ini,fim):
    a,e1,e2=ts[:,0],ts[:,1]-ts[:,0],ts[:,2]-ts[:,0]; h=np.cross(d,e2); det=(e1*h).sum(1); ok=abs(det)>1e-14; a,e1,e2,h,det=a[ok],e1[ok],e2[ok],h[ok],det[ok]; n=np.zeros(len(P),int)
    for k in range(0,len(P),400):
        s=P[k:k+400,None]-a[None]; u=(s*h).sum(-1)/det; q=np.cross(s,e1[None]); v=(q@d)/det; t=(q*e2).sum(-1)/det; n[k:k+400]=((u>=0)&(v>=0)&(u+v<=1)&(t>ini)&(t<fim)).sum(1)
    return n
oc=np.zeros(nv,bool); v=np.where((z>1.606)&(z<1.668)&(y<-.12)&(ax<.092))[0]; ts=t3[(m[:,2]>1.59)&(m[:,2]<1.685)&(m[:,1]<-.05)&(abs(m[:,0])<.12)]; n=raio(co[v],np.array([0,1.,0]),ts,.0006,.045); oc[v[(n>0)]]=True
for s in(1,-1):
    v=np.where((z>1.624)&(z<1.668)&(y<-.088)&(y>-.21)&(x*s>.058))[0]; n=raio(co[v],np.array([-s*1.,0,0]),ts,.0006,.03); oc[v[n>0]]=True
narina=(z<1.612)&(ax<.02); oc&=~narina; L=comp(oc); k=np.bincount(L[L>=0]); print('oculos',oc.sum(),np.sort(k)[::-1][:8]); 
for j in np.where(k<60)[0]: oc[L==j]=False
for _ in range(2): oc|=(A@oc.astype(float)>0)&(z<1.672)
pano=K&~gola; fund=F&~dupla; bom=~pano&~oc; mau=~bom
for _ in range(2): mau|=(A@mau.astype(float)>0)
bom=~mau; Ns=N.copy()
for _ in range(25): Ns=np.where(F[:,None],(A@(Ns*F[:,None]))/np.maximum(A@F.astype(float),1)[:,None],Ns)
Ns/=np.linalg.norm(Ns,axis=1)[:,None]+1e-9; Of=co-Ns*.015
P=[co[bom]]; NP=[N[bom]]
for s in(1,-1):
    a,b=np.array([.17*s,.0,1.42]),np.array([.428*s,-.036,1.005]); d=(b-a)/np.linalg.norm(b-a); u=np.cross(d,[0,1,0]); u/=np.linalg.norm(u); u*=np.sign(u[0]*s); v=np.cross(d,u); v*=np.sign(-v[1]) # u: para fora; v: para a frente
    q=np.where(bom&~mao&(x*s>.17)&(z<1.5)&(z>.95)&(c.max(1)<.35))[0]; r=co[q]-a; t=r@d; X,Y=r@u,r@v; m=(np.hypot(X,Y)<.11)&(t>.05)&(t<.50); q,t,X,Y=q[m],t[m],X[m],Y[m]
    ts=np.arange(.06,.50,.01); ce=[]
    for tt in ts:
        k=abs(t-tt)<.02; M=np.c_[2*X[k],2*Y[k],np.ones(k.sum())]; w=np.ones(k.sum())
        cx,cy,cc=np.linalg.lstsq(M,X[k]**2+Y[k]**2,rcond=None)[0]; ce.append((cx,cy,np.sqrt(max(cc+cx*cx+cy*cy,0)),k.sum(),np.degrees(np.ptp(np.unwrap(np.sort(np.arctan2(Y[k]-cy,X[k]-cx)))))))
    ce=np.array(ce); print('braço',s,'\n',np.c_[ts,ce].round(3)[::5])
    cs=np.stack([gf(np.clip(ce[:,j],*lim),3) for j,lim in((0,(-.03,.03)),(1,(-.03,.03)),(2,(.045,.085)))],1)
    # raio por ângulo: o que se vê; onde não se vê, o meio
    th=np.arctan2(Y-np.interp(t,ts,cs[:,1]),X-np.interp(t,ts,cs[:,0])); rr=np.hypot(Y-np.interp(t,ts,cs[:,1]),X-np.interp(t,ts,cs[:,0])); NT=48; H=np.zeros((len(ts),NT)); W=np.zeros_like(H); ii=np.clip(((t-.055)/.01).astype(int),0,len(ts)-1); jj=((th+np.pi)/(2*np.pi)*NT).astype(int)%NT; np.add.at(H,(ii,jj),rr); np.add.at(W,(ii,jj),1); med=np.array([np.median(rr[abs(t-tt)<.015]) for tt in ts]); vis=W>0
    R_=np.where(vis,H/np.maximum(W,1),np.nan); mm=gf(np.minimum(med,.085),2); 
    Rf=np.where(vis,R_,mm[:,None])
    for _ in range(60): 
        viz=(np.roll(Rf,1,1)+np.roll(Rf,-1,1)+np.vstack([Rf[:1],Rf[:-1]])+np.vstack([Rf[1:],Rf[-1:]]))/4; Rf=np.where(vis,R_,.85*viz+.15*mm[:,None])
    tt,aa=np.meshgrid(ts,(np.arange(NT)+.5)/NT*2*np.pi-np.pi,indexing='ij'); fica=~vis&(tt>.09); dir_=np.cos(aa)[...,None]*u+np.sin(aa)[...,None]*v; pt=a+tt[...,None]*d+np.interp(tt,ts,cs[:,0])[...,None]*u+np.interp(tt,ts,cs[:,1])[...,None]*v+dir_*Rf[...,None]
    # perto da axila a manga não cobre o lado de dentro
    fica&=~((tt<.16)&(np.cos(aa)<.1)); P.append(pt[fica]); NP.append(dir_[fica]); print('manga inventada',fica.sum())
    # ombro: a capa afundada, só até o meio do braço
    f=np.where(fund&(x*s>.15))[0]; r=Of[f]-a; t=r@d; X,Y=r@u,r@v; m=(t<.10)&((Ns[f]@u)>.15)|(t<.03)&(Ns[f][:,2]>.3); P.append(Of[f[m]]); NP.append(Ns[f[m]])
f=fund&(abs(x)<.17)&(z>1.33); P.append(Of[f]); NP.append(Ns[f]); P=np.concatenate(P); NP=np.concatenate(NP); print('amostras',len(P),round(time.time()-t0,1))
ms=pl.MeshSet(); ms.add_mesh(pl.Mesh(P,v_normals_matrix=NP)); ms.generate_surface_reconstruction_screened_poisson(depth=11,samplespernode=1.2,pointweight=8,preclean=False,threads=10); M=ms.current_mesh(); X,T=M.vertex_matrix(),M.face_matrix(); print('poisson',len(X),len(T),round(time.time()-t0,1))
import scipy.sparse.csgraph as cg
_,l=cg.connected_components(sp.coo_matrix((np.ones(len(T)*2),(np.r_[T[:,0],T[:,1]],np.r_[T[:,1],T[:,2]])),(len(X),len(X))),directed=False); k=np.bincount(l); T=T[l[T[:,0]]==k.argmax()]; us=np.unique(T); mp=np.full(len(X),-1); mp[us]=np.arange(len(us)); X,T=X[us],mp[T]; print('pedacos',np.sort(k)[::-1][:5])
# menos triângulos, e o que foi refeito fica liso: a curva mais suave que emenda com o uniforme de verdade
ms=pl.MeshSet(); ms.add_mesh(pl.Mesh(X,T)); ms.meshing_decimation_quadric_edge_collapse(targetfacenum=460000,preservenormal=True,qualitythr=.4); ms.meshing_repair_non_manifold_edges(); ms.meshing_remove_unreferenced_vertices(); M=ms.current_mesh(); X,T=M.vertex_matrix(),M.face_matrix(); print('reduzida',len(X),round(time.time()-t0,1))
n=len(X); arv=KD(co[bom]); dd,j=arv.query(X); e=arestas(T); B=sp.coo_matrix((np.ones(len(e)*2),(np.r_[e[:,0],e[:,1]],np.r_[e[:,1],e[:,0]])),(n,n)).tocsr(); gb=np.asarray(B.sum(1)).ravel(); novo=dd>.0045
for _ in range(6): k=(B@novo.astype(float))/gb; novo=np.where(k>.55,True,np.where(k<.45,False,novo))
livre=novo.copy()
for _ in range(3): livre|=(B@livre.astype(float)>0)
L=(sp.diags(1/gb)@B-sp.eye(n)).tocsr()[np.where((B@livre.astype(float)>0)|livre)[0]]; f=np.where(livre)[0]; fx=np.where(~livre)[0]; w=.008
s=sl.splu((L[:,f].T@L[:,f]+sp.eye(len(f))*w*w).tocsc(),permc_spec='MMD_AT_PLUS_A',options=dict(SymmetricMode=True)); rhs=-(L[:,f].T@(L[:,fx]@X[fx]))+w*w*X[f]; X=X.copy(); X[f]=np.stack([s.solve(rhs[:,k]) for k in range(3)],1); print('liso',len(f),round(time.time()-t0,1))
# a cor do que foi refeito: pano do uniforme; perto do rosto e dos punhos, a do vizinho certo. O vermelho que a capa refletia na pele e no punho também sai
verm=bom&(c[:,0]>2.1*c[:,1])&(z>.7)&(z<1.15)&(ax>.3); novo|=(arv.query(X)[1]>=0)&verm[np.where(bom)[0][j]]; ok=np.where(bom&~verm)[0]; dv,jv=KD(co[ok]).query(X,k=6); viz=(c[ok][jv]/(dv+.002)[...,None]).sum(1)/(1/(dv+.002)).sum(1)[:,None]
pt=X[:,2]; perto_=(pt>1.56)|((pt<1.075)&(abs(X[:,0])>.33)); uni=np.median(c[bom&(z>1.12)&(z<1.4)&(mx<.3)&(ax<.2)],0); k_=np.clip((dv[:,0]-.004)/.04,0,1)[:,None]; cn=np.where(perto_[:,None],viz,viz*(1-k_)+uni*k_)
for s in(1,-1): # o punho branco da camisa dá a volta inteira
    a_,b_=np.array([.17*s,.0,1.42]),np.array([.428*s,-.036,1.005]); d_=(b_-a_)/np.linalg.norm(b_-a_); t_=lambda P:(P-a_)@d_
    br=bom&~verm&(c.min(1)>.42)&(c.max(1)-c.min(1)<.14)&(x*s>.36)&(z<1.08)&(z>.93)&(y<.08); q_=np.percentile(t_(co[br]),[12,88]); u_=novo&(X[:,0]*s>.33)&(pt<1.1); t2=t_(X); cor_=np.median(c[br],0); print('punho',br.sum(),q_.round(3))
    cn[u_&(t2>q_[0])&(t2<q_[1])]=cor_; cn[u_&(t2<=q_[0])]=uni; m_=u_&(t2>=q_[1]); cn[m_]=np.median(c[mao&(c[:,0]>.45)&(c[:,0]<1.7*c[:,1])&(z<.95)],0)
np.savez(S+'/corpo.npz',co=X,tri=T); np.savez(S+'/corpo_cor.npz',co=X,novo=novo,cor=cn)
np.save(S+'/fica.npy',bom[tri].all(1)&~verm[tri].any(1)); C=c[bom][j]; C[novo]=cn[novo]
foto(X,T,C,S+'/corpo.png',[((0,0,1.),1.4,0,0),((0,0,1.),1.4,180,10),((.15,0,1.3),.8,100,10),((0,0,1.35),.8,150,30)],600); foto(X,T,C,S+'/corpo2.png',[((0,-.1,1.64),.22,0,0),((0,-.1,1.64),.22,50,0),((.47,-.09,.92),.24,70,0),((.47,-.09,.92),.24,-90,0)],600)
# a folha da capa: só o lado de fora, abaixo da gola dobrada, que fica no corpo
def limpa(t):
    for _ in range(40):
        e=np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1); u,inv,k=np.unique(e,axis=0,return_inverse=True,return_counts=True); inv=inv.ravel(); b=u[k==1]; g_=np.bincount(b.ravel(),minlength=nv); r=(g_>2)[t].any(1)|((k[inv].reshape(3,-1).T==1).sum(1)>=2)
        if not r.any(): break
        t=t[~r]
    _,l=cg.connected_components(sp.coo_matrix((np.ones(len(t)*2),(np.r_[t[:,0],t[:,1]],np.r_[t[:,1],t[:,2]])),(nv,nv)),directed=False); k=np.bincount(l[t[:,0]]); return t[l[t[:,0]]==k.argmax()]
tc=limpa(tri[F[tri].all(1)]); u=np.unique(tc); mp=np.full(nv,-1); mp[u]=np.arange(len(u)); np.savez(S+'/capa/folha.npz',co=co[u],tri=mp[tc],cor=c[u]); np.save(S+'/capa/fica.npy',F[tri].all(1)); print('folha',len(u),len(tc),round(time.time()-t0,1))

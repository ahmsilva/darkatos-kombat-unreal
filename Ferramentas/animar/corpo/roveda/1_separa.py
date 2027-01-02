# separa o modelo do Roveda em corpo e capa e refaz as costas, os ombros e o saiote que a capa cobria (no original ela vem colada neles)
#   uv run --no-project --with numpy --with scipy --with pillow --with matplotlib --with pymeshlab python 1_separa.py <original.glb> <pasta de trabalho>
# Deixa na pasta: corpo.npz e capa/folha.npz (as duas malhas), corpo_cor.npz (a cor do que foi refeito) e fica.npy, que diz a 5_assa.py quais triângulos do original valem para cada uma
import sys,os,time,json,struct; sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','mario')); from comum import *; import scipy.sparse as sp, scipy.sparse.csgraph as cg, scipy.sparse.linalg as sl, pymeshlab as pl; from scipy.spatial import cKDTree as KD
glb,S=sys.argv[1:3]; t0=time.time(); [os.makedirs(S+p,exist_ok=True) for p in('/tex','/bake','/capa/bake')]
f=open(glb,'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n))
for im in G['images']: v=G['bufferViews'][im['bufferView']]; f.seek(28+n+v['byteOffset']); q=im.get('name','').lower(); open(S+'/tex/'+('novo_cor.jpg' if 'basecolor' in q else 'novo_normal.png' if 'normal' in q else 'novo_rm.jpg'),'wb').write(f.read(v['byteLength']))
co,tri,uv=le(glb); nv=len(co); c=cores(tri,uv,nv,S+'/tex/novo_cor.jpg'); E=arestas(tri); N=normais(co,tri); x,y,z=co.T; ax=abs(x)
A=sp.coo_matrix((np.ones(len(E)*2),(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(nv,nv)).tocsr(); gr=np.asarray(A.sum(1)).ravel()
def maioria(q,v=8):
    for _ in range(v): k=(A@q.astype(float))/gr; q=np.where(k>.55,True,np.where(k<.45,False,q))
    return q
def ilhas(q): i=np.where(q)[0]; _,l=cg.connected_components(A[i][:,i],directed=False); L=np.full(nv,-1); L[i]=l; return L,np.bincount(l)
# ---- a capa: o único vermelho puro do modelo; o resto da armadura é vinho
L,k=ilhas(maioria((c[:,1]<.42*c[:,0])&(c[:,2]<.66*c[:,0])&(c[:,0]>.1))); K=L==k.argmax()
L,k=ilhas(~K); K|=(L>=0)&(k[np.maximum(L,0)]<3000); print('capa',K.sum(),'ilhas',(k<3000).sum(),round(time.time()-t0,1))
# o lado de fora: sementes certas e, no resto, o caminho mais curto, que custa a dobrar quinas
i=np.where(K)[0]; B=A[i][:,i].tocoo(); w=np.linalg.norm(co[i[B.row]]-co[i[B.col]],axis=1)*(1+12*np.clip(1-(N[i[B.row]]*N[i[B.col]]).sum(1),0,2)); G=sp.coo_matrix((w,(B.row,B.col)),B.shape).tocsr()
C=np.stack([np.clip(x,-.1,.1),np.full(nv,-.02),np.minimum(z,1.36)],1); ra=co-C; ra/=np.linalg.norm(ra,axis=1)[:,None]+1e-9; fora=(ra*N).sum(1)
sf=K&((z<1.3)&(N[:,1]>.45)|(z>1.3)&(fora>.45)); sd=K&((z<1.33)&(N[:,1]<-.35)|(z>1.33)&(fora<-.55)); L,k=ilhas(sf); sf=L==k.argmax()
df=cg.dijkstra(G,indices=np.where(sf[i])[0],min_only=True); dn=cg.dijkstra(G,indices=np.where(sd[i])[0],min_only=True); F=np.zeros(nv,bool); F[i]=df<=dn; F=maioria(F&K,6); L,k=ilhas(F); F=L==k.argmax()
L,k=ilhas(K&~F); F|=(L>=0)&(k[np.maximum(L,0)]<1500); print('fora',F.sum(),'dentro',(K&~F).sum(),round(time.time()-t0,1))
# ---- o corpo: o que se vê, e a capa afundada onde ela deita nos ombros e nas costas
mau=K.copy()
for _ in range(3): mau|=(A@mau.astype(float)>0)
bom=~mau; Ns=N.copy(); g_=np.maximum(A@F.astype(float),1)[:,None]
for _ in range(60): Ns=np.where(F[:,None],(A@(Ns*F[:,None]))/g_,Ns)
Ns/=np.linalg.norm(Ns,axis=1)[:,None]+1e-9
# as costas: uma curva só, y pela largura e pela altura, tirada das beiradas que se veem e da capa afundada lá em cima
q=bom&(y>.045)&(ax<.2)&(z>.86)&(z<1.34)&(N[:,1]>.25); t=F&(ax<.2)&(z>1.33)&(z<1.47); P_=np.r_[co[q],(co-Ns*.017)[t]][::4]; B_=lambda x,z:np.stack([(x/.2)**i*((z-1.15)/.3)**j for i in range(7) for j in range(7) if i+j<8],-1)
M_=B_(P_[:,0],P_[:,2]); w=np.ones(len(P_))
for _ in range(15): cf=np.linalg.solve((M_*w[:,None]).T@M_+np.eye(M_.shape[1])*2.,(M_*w[:,None]).T@P_[:,1]); e=P_[:,1]-M_@cf; w=1/(1+(e/.006)**2)
print('curva das costas: erro',np.percentile(abs(e),[50,90]).round(4)); gx,gz=np.meshgrid(np.arange(-.13,.1301,.003),np.arange(.80,1.44,.003)); gx,gz=gx.ravel(),gz.ravel(); gy=B_(gx,np.maximum(gz,.88))@cf
arv=KD(co[bom]); pc=np.stack([gx,gy,gz],1); d=arv.query(pc)[0]; d2=KD(co[bom][:,[0,2]][(y[bom]>.03)&(N[bom][:,1]>.1)]).query(pc[:,[0,2]])[0]; u=(d2>.008); pc=pc[u]; h_=.002
nx=-(B_(pc[:,0]+h_,pc[:,2])@cf-B_(pc[:,0]-h_,pc[:,2])@cf)/(2*h_); nz=-(B_(pc[:,0],pc[:,2]+h_)@cf-B_(pc[:,0],pc[:,2]-h_)@cf)/(2*h_); nc=np.stack([nx,np.ones(len(nx)),nz],1); nc/=np.linalg.norm(nc,axis=1)[:,None]
print('costas',len(pc),'y por altura',[(a,np.median(pc[abs(pc[:,2]-a)<.01][:,1]).round(3)) for a in(.85,.95,1.05,1.15,1.25,1.35)])
# os ombros: a capa afundada, sem a beirada solta da frente
Of=co-Ns*.016; dv=KD(co[bom]).query(Of)[0]; s_=F&(z>1.36)&(ax<.235)&((ax>.12)|(z>1.43))&(dv>.006)
P=np.r_[co[bom],pc,Of[s_]]; NP=np.r_[N[bom],nc,Ns[s_]]; print('amostras',len(P),'ombros',s_.sum(),round(time.time()-t0,1))
ms=pl.MeshSet(); ms.add_mesh(pl.Mesh(P,v_normals_matrix=NP)); ms.generate_surface_reconstruction_screened_poisson(depth=11,samplespernode=1.2,pointweight=8,preclean=False,threads=10); M=ms.current_mesh(); X,T=M.vertex_matrix(),M.face_matrix(); print('poisson',len(X),len(T),round(time.time()-t0,1))
_,l=cg.connected_components(sp.coo_matrix((np.ones(len(T)*2),(np.r_[T[:,0],T[:,1]],np.r_[T[:,1],T[:,2]])),(len(X),len(X))),directed=False); k=np.bincount(l); T=T[l[T[:,0]]==k.argmax()]; us=np.unique(T); mp=np.full(len(X),-1); mp[us]=np.arange(len(us)); X,T=X[us],mp[T]; print('pedacos',np.sort(k)[::-1][:5])
ms=pl.MeshSet(); ms.add_mesh(pl.Mesh(X,T)); ms.meshing_decimation_quadric_edge_collapse(targetfacenum=460000,preservenormal=True,qualitythr=.4); ms.meshing_repair_non_manifold_edges(); ms.meshing_remove_unreferenced_vertices(); M=ms.current_mesh(); X,T=M.vertex_matrix(),M.face_matrix(); print('reduzida',len(X),round(time.time()-t0,1))
# o que foi refeito fica liso: a curva mais suave que emenda com o traje de verdade
n=len(X); dd,j=arv.query(X); e=arestas(T); B=sp.coo_matrix((np.ones(len(e)*2),(np.r_[e[:,0],e[:,1]],np.r_[e[:,1],e[:,0]])),(n,n)).tocsr(); gb=np.asarray(B.sum(1)).ravel(); novo=dd>.0045
for _ in range(6): k=(B@novo.astype(float))/gb; novo=np.where(k>.55,True,np.where(k<.45,False,novo))
livre=novo.copy()
for _ in range(3): livre|=(B@livre.astype(float)>0)
L=(sp.diags(1/gb)@B-sp.eye(n)).tocsr()[np.where((B@livre.astype(float)>0)|livre)[0]]; f=np.where(livre)[0]; fx=np.where(~livre)[0]; w=.012
s=sl.splu((L[:,f].T@L[:,f]+sp.eye(len(f))*w*w).tocsc(),permc_spec='MMD_AT_PLUS_A',options=dict(SymmetricMode=True)); rhs=-(L[:,f].T@(L[:,fx]@X[fx]))+w*w*X[f]; X=X.copy(); X[f]=np.stack([s.solve(rhs[:,k]) for k in range(3)],1); print('liso',len(f),round(time.time()-t0,1))
# a cor do refeito: o pano escuro da manga; perto do que existe, a do vizinho, sem o vermelho que a capa refletia
ok=np.where(bom&~((c[:,1]<.5*c[:,0])&(c[:,2]<.75*c[:,0])))[0]; dv,jv=KD(co[ok]).query(X,k=6); viz=(c[ok][jv]/(dv+.002)[...,None]).sum(1)/(1/(dv+.002)).sum(1)[:,None]; uni=np.median(c[bom&(z>1.1)&(z<1.3)&(ax>.25)],0); k_=np.clip((dv[:,0]-.004)/.03,0,1)[:,None]; cn=viz*(1-k_)+uni*k_; print('pano',uni.round(3))
np.savez(S+'/corpo.npz',co=X,tri=T); np.savez(S+'/corpo_cor.npz',co=X,novo=novo,cor=cn); np.save(S+'/fica.npy',bom[tri].all(1))
def limpa(t):
    for _ in range(40):
        e=np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1); u,inv,k=np.unique(e,axis=0,return_inverse=True,return_counts=True); inv=inv.ravel(); b=u[k==1]; g_=np.bincount(b.ravel(),minlength=nv); r=(g_>2)[t].any(1)|((k[inv].reshape(3,-1).T==1).sum(1)>=2)
        if not r.any(): break
        t=t[~r]
    _,l=cg.connected_components(sp.coo_matrix((np.ones(len(t)*2),(np.r_[t[:,0],t[:,1]],np.r_[t[:,1],t[:,2]])),(nv,nv)),directed=False); k=np.bincount(l[t[:,0]]); return t[l[t[:,0]]==k.argmax()]
tc=limpa(tri[F[tri].all(1)]); u=np.unique(tc); mp=np.full(nv,-1); mp[u]=np.arange(len(u)); np.savez(S+'/capa/folha.npz',co=co[u],tri=mp[tc],cor=c[u]); np.save(S+'/capa/fica.npy',F[tri].all(1)); print('folha',len(u),len(tc),co[u].min(0).round(3),co[u].max(0).round(3),round(time.time()-t0,1))
C=c[bom][j]; C[novo]=cn[novo]; C[novo]+=np.array([0,.06,.12]) # azulado, para ver nas fotos o que é refeito
foto(X,T,C*1.5,S+'/corpo.png',[((0,0,1.),1.5,180,0),((0,0,1.35),.7,180,35),((0,0,1.35),.7,0,20),((0,0,1.1),1.,120,10)],600); foto(co[u],mp[tc],c[u]*1.5,S+'/folha.png',[((0,0,.9),1.7,180,0),((0,0,.9),1.7,0,0),((0,0,1.35),.7,0,20),((0,0,1.35),.7,70,20)],600)

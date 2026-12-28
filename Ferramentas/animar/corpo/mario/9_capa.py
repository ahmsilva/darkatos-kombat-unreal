# a capa do Mario (haori de chamas): uma malha grossa de pano, que é a que se mexe no jogo, e a capa modelada presa nela triângulo a triângulo (DKManto.cpp)
# uv run --no-project --with numpy --with scipy --with pillow --with pymeshlab python 9_capa.py pasta Content/Dados Fonte/Arena
import sys,json,struct,numpy as np,pymeshlab as ml
sys.path.insert(0,__file__.replace('\\','/').rsplit('/',1)[0]); from comum import normais,arestas,foto
from scipy.spatial import cKDTree as KD
import scipy.sparse as sp,scipy.sparse.csgraph as cg
from scipy import ndimage as nd
from PIL import Image
S,dados,arena=sys.argv[-3:]; LADO=.043
R=np.load(S+'/rig.npz'); DY=float(R['DY']); F=np.load(S+'/capa/folha.npz'); fina=np.load(S+'/capa/folha_uv.npz'); D=[0,DY,0]
co,W,Nn,cv=R['co'],R['W'],[str(n) for n in R['N']],R['cv']; J=[str(j) for j in R['J']]; H=dict(zip(J,R['H']))
# ---- pano grosso: a folha sem as dobras, em triângulos iguais
ms=ml.MeshSet(); ms.add_mesh(ml.Mesh(F['co']+D,F['tri'])); ms.meshing_decimation_quadric_edge_collapse(targetfacenum=26000,preserveboundary=True,boundaryweight=2.); ms.apply_coord_laplacian_smoothing(stepsmoothnum=6,boundary=False); g=ms.current_mesh(); P0,T0=g.vertex_matrix(),g.face_matrix().astype(int); n0=len(P0)
u=np.unique(np.sort(np.concatenate([T0[:,[0,1]],T0[:,[1,2]],T0[:,[2,0]]]),1),axis=0,return_counts=True); e0,k0=u; c=np.linalg.norm(P0[e0[:,0]]-P0[e0[:,1]],axis=1)+1e-9; V0=sp.coo_matrix((np.r_[c,c],(np.r_[e0[:,0],e0[:,1]],np.r_[e0[:,1],e0[:,0]])),(n0,n0)).tocsr()
gola=(co[:,2]>1.36)&(cv.min(1)>.30)&(abs(co[:,0])<.21); b0=np.zeros(n0,bool); b0[e0[k0==1].ravel()]=True; dg=KD(co[gola]).query(P0)[0]; linha=np.where(b0&(dg<.018)&(P0[:,2]>1.36))[0]
# sementes: primeiro ao longo da gola, depois sempre o ponto mais longe das que já há; cada uma fica com o pano em volta
sem=[]; dm=np.full(n0,9.); dono=np.zeros(n0,int)
def semeia(i): 
    q=cg.dijkstra(V0,indices=i,limit=.30); v=q<dm; dm[v]=q[v]; dono[v]=len(sem); sem.append(i)
semeia(linha[np.argmin(P0[linha,1])])
while dm[linha].max()>LADO*.75: semeia(linha[np.argmax(dm[linha])])
na_gola=len(sem)
while dm.max()>LADO*.80: semeia(int(np.argmax(dm)))
t=dono[T0]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]; _,i=np.unique(np.sort(t,1),axis=0,return_index=True); T=t[i]; P=P0[sem]; n=len(P)
for _ in range(30): # três folhas na mesma aresta, ou dente solto na barra: tira
    e=np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1); u,inv,k=np.unique(e,axis=0,return_inverse=True,return_counts=True); K3=k[inv.ravel()].reshape(3,-1).T; r=(K3==1).sum(1)>=3
    m3=(K3>2).any(1); r|=m3&((K3==1).any(1)|(np.cumsum(m3)%2==1))
    if not r.any(): break
    T=T[~r]
_,l=cg.connected_components(sp.coo_matrix((np.ones(len(T)*2),(np.r_[T[:,0],T[:,1]],np.r_[T[:,1],T[:,2]])),(n,n)),directed=False); T=T[l[T[:,0]]==np.bincount(l[T[:,0]]).argmax()]
us=np.unique(T); mp=np.full(n,-1); mp[us]=np.arange(len(us)); P=P[us]; T=mp[T]; n=len(P); E=arestas(T); c=np.linalg.norm(P[E[:,0]]-P[E[:,1]],axis=1); print('pano',n,len(T),len(E),'arestas cm',np.percentile(c*100,[0,5,50,95,100]).round(1))
e=np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1); u,k=np.unique(e,axis=0,return_counts=True); borda=np.zeros(n,bool); borda[u[k==1].ravel()]=True; assert k.max()==2
V=sp.coo_matrix((np.r_[c,c],(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(n,n)).tocsr(); Ad=(V>0).astype(float); gr=np.maximum(np.asarray(Ad.sum(1)).ravel(),1)
def alisa(x,v,k=.5):
    for _ in range(v): x=x*(1-k)+(Ad@x)/(gr if x.ndim==1 else gr[:,None])*k
    return x
# ---- presa na linha da gola dobrada
presa=us<na_gola; ip=np.where(presa)[0]; dp=cg.dijkstra(V,indices=ip); d=dp.min(0); pren=ip[dp.argmin(0)]; print('presos',int(presa.sum()),'longe da gola',d.max().round(2),'z dos presos',P[presa,2].min().round(3),P[presa,2].max().round(3))
# ---- mangas e costas: abaixo da axila são pedaços separados; para cima, cada ponto é do pedaço mais perto
bx=P[:,2]<1.17; m2=bx[E].all(1); _,lab=cg.connected_components(sp.coo_matrix((np.ones(m2.sum()),(E[m2,0],E[m2,1])),(n,n)),directed=False); ids=[i for i in np.unique(lab[bx]) if (lab[bx]==i).sum()>12]; print('pedacos',[(int((lab==i).sum()),P[(lab==i)&bx].mean(0).round(2).tolist()) for i in ids])
costas=max(ids,key=lambda i:P[(lab==i)&bx,1].mean()); mangas=[i for i in ids if i!=costas]; ds=np.array([cg.dijkstra(V,indices=np.where((lab==i)&bx)[0],min_only=True) for i in[costas]+mangas]); m_=np.clip((ds[0]-ds[1:].min(0))/.16+.5,0,1); m_=alisa(m_,6)
# ---- quanto cada ponto pode se afastar do lugar em que descansa no corpo
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); manga=.008+.40*np.maximum(0,d-.07)**1.15; atras=.010+5.5*np.maximum(0,d-.08)**2; atras=np.where(d>.55,20,atras); L=np.minimum(manga*m_+atras*(1-m_),20); L[presa]=0
# ---- de que osso: o do corpo embaixo; mãos contam como antebraço; as costas soltas vão com o peito
for i,nome in enumerate(Nn):
    if 'Hand' in nome: k=Nn.index(('Left' if nome[0]=='L' else 'Right')+'ForeArm'); W[:,k]+=W[:,i]; W[:,i]=0
    if nome in('Neck','Head'): W[:,Nn.index('Spine2')]+=W[:,i]; W[:,i]=0
cor=co[:,2]>.93; dist,q=KD(co[cor]).query(P,k=6); w=1/(dist+.004); w/=w.sum(1)[:,None]; G=(W[cor][q]*w[...,None]).sum(1); BR=[i for i,x in enumerate(Nn) if 'Arm' in x or 'UpLeg' in x or x=='Hips']; s=(1-m_)*ss(.10,.30,d); t=G[:,BR]*s[:,None]; G[:,BR]-=t; G[:,Nn.index('Spine2')]+=t.sum(1)
Gs=alisa(G,14); G=np.where(presa[:,None],G,Gs); oq=np.argsort(-G,1)[:,:4]; v=np.take_along_axis(G,oq,1); v[v<.02]=0; v/=v.sum(1)[:,None]
# ---- em centímetros, no jeito do Unreal: X esquerda, Y frente
ue=lambda p:np.stack([p[...,0]*100,-p[...,1]*100,p[...,2]*100],-1); Q=ue(P); vf=fina['co']+np.array(D,np.float32); fv=ue(vf); eixo=lambda a:np.stack([a[...,0],-a[...,1],a[...,2]],-1)
Np=normais(P,T); fora=eixo(Np); print('normal para fora',float((Np*(P-[0,DY-.06,0])*[1,1,0]).sum(1).mean()>0)); assert (Np*(P-[0,DY-.06,0])*[1,1,0]).sum(1).mean()>0
# referência de cada ponto: o vizinho mais para baixo; dá o rumo das tangentes
ref=np.zeros(n,int)
for i in range(n): vz=V.indices[V.indptr[i]:V.indptr[i+1]]; r=P[vz]-P[i]; r=r/np.linalg.norm(r,axis=1)[:,None]; ref[i]=vz[np.argmin(r[:,2]-.0*r[:,0])]
sub=np.where(P[ref,2]>P[:,2])[0] # nas pontas de baixo não há vizinho para baixo: usa o de cima, ao contrário
sinal=np.ones(n); sinal[sub]=-1
def quadro(X): # o mesmo que FDKManto::Quadros
    f=np.cross(X[T[:,2]]-X[T[:,0]],X[T[:,1]]-X[T[:,0]]); N=np.zeros_like(X)
    for k in range(3): np.add.at(N,T[:,k],f)
    N/=np.linalg.norm(N,axis=1)[:,None]; U=(X[ref]-X)*sinal[:,None]; U-=N*(U*N).sum(1)[:,None]; U/=np.linalg.norm(U,axis=1)[:,None]; return np.stack([U,np.cross(N,U),N],1) # linhas: U, B, N
M=quadro(Q); print('normal do jogo bate',((M[:,2]*fora).sum(1)>.5).mean())
# ---- cada ponto da capa modelada no triângulo mais perto (só entre os do mesmo pedaço, pelo lado da normal)
Tc=Q[T]; a_,b_,c_=Tc[:,0],Tc[:,1],Tc[:,2]; cen=Tc.mean(1); nf=eixo(fina['n']); nt=np.cross(c_-a_,b_-a_); nt/=np.linalg.norm(nt,axis=1)[:,None]; _,pertoT=KD(cen).query(fv,k=24)
def bari(p,a,b,c):
    v0,v1,v2=b-a,c-a,p-a; d00,d01,d11=(v0*v0).sum(-1),(v0*v1).sum(-1),(v1*v1).sum(-1); d20,d21=(v2*v0).sum(-1),(v2*v1).sum(-1); q=d00*d11-d01**2; v=(d11*d20-d01*d21)/q; w=(d00*d21-d01*d20)/q; return np.stack([1-v-w,v,w],-1)
B=bari(fv[:,None],a_[pertoT],b_[pertoT],c_[pertoT]); Bc=np.clip(B,0,None); Bc/=Bc.sum(-1,keepdims=True); pe=(Bc[...,None]*Tc[pertoT]).sum(2); dd=np.linalg.norm(fv[:,None]-pe,axis=-1)+ 6*np.clip(.2-(nf[:,None]*nt[pertoT]).sum(-1),0,None); j=dd.argmin(1); r=np.arange(len(fv)); tf=pertoT[r,j]; bf=Bc[r,j]; print('longe do pano cm',np.percentile(dd[r,j],[50,95,99,100]).round(2))
Mi=(bf[...,None,None]*M[T[tf]]).sum(1); inv=np.linalg.inv(Mi) # linha: v = l@Mi
base=(bf[...,None]*Q[T[tf]]).sum(1); sai=np.einsum('ij,ijk->ik',fv-base,inv); sai[:,2]=np.where(sai[:,2]<0,sai[:,2]*.4,sai[:,2]) # a dobra que entra não encosta no corpo
vi=fina['vi']; ch=np.c_[vi,np.round(fina['uv']*8192).astype(np.int64),fina['s']>0]; _,pri,ind=np.unique(ch,axis=0,return_index=True,return_inverse=True); ind=ind.ravel(); vv=vi[pri]
nl=np.einsum('ij,ijk->ik',eixo(fina['n'])[vv],inv[vv]); tl=np.einsum('ij,ijk->ik',eixo(fina['t'])[pri],inv[vv]); uv=fina['uv'][pri]
ind=ind.reshape(-1,3); TT=T[tf][vv]
# ---- corpo: bolas ligadas por cones
tr=co[(W[:,[Nn.index(x) for x in('Hips','Spine','Spine1','Spine2','LeftShoulder','RightShoulder')]].sum(1)>.6)&(abs(co[:,0])<.23)]; bolas=[]; elos=[]
def bola(o,p,r): bolas.append([o]+[round(float(x),2) for x in ue(np.array(p,float))]+[round(float(r)*100,2)]); return len(bolas)-1
ant=None
for z,o in((1.40,'Spine2'),(1.29,'Spine2'),(1.17,'Spine1'),(1.05,'Spine'),(.93,'Hips')):
    s_=tr[abs(tr[:,2]-z)<.02]; y0,y1=np.percentile(s_[:,1],[3,97]); a=np.percentile(abs(s_[:,0]),97); r_=min((y1-y0)/2,.125); x_=max(a-r_,.01); par=[bola(o,(x_*s,(y0+y1)/2,z),r_) for s in(1,-1)]; elos.append(par)
    if ant: elos+=[[ant[0],par[0]],[ant[1],par[1]]]
    ant=par
for s,L_ in((1,'Left'),(-1,'Right')):
    a_=lambda k:np.array(H[L_+k]); seg=lambda a,b,sel:(lambda q:np.linalg.norm(np.cross(q-a,(b-a)/np.linalg.norm(b-a)),axis=1))(co[sel])
    k=0 if s>0 else 1; ultimo=ant[k]
    for z,o in((.80,'UpLeg'),(.62,'UpLeg'),(.48,'Leg'),(.34,'Leg'),(.14,'Leg')):
        q=co[(abs(co[:,2]-z)<.015)&(co[:,0]*s>0)&(abs(co[:,0])<.36)]; c0=(q.min(0)+q.max(0))/2; b=bola(L_+o,(c0[0],c0[1],z),min(np.median(np.linalg.norm(q[:,:2]-c0[:2],axis=1)),.125)); elos.append([ultimo,b]); ultimo=b
    ultimo=None
    for o,a,b,ts in(('Arm','Arm','ForeArm',(.05,.5)),('ForeArm','ForeArm','Hand',(.0,.5,.95)),('Hand','Hand','HandMiddle2',(.6,))):
        A_,B_=a_(a),a_(b); per=W0=R['W'][:,[i for i,x in enumerate(Nn) if x.startswith(L_+o)]].sum(1)
        for t in ts:
            p=A_+(B_-A_)*t; tt=((co-A_)@(B_-A_))/((B_-A_)@(B_-A_)); q=co[(per>.4)&(abs(tt-t)<.12)]; r_=np.median(np.linalg.norm(np.cross(q-A_,(B_-A_)/np.linalg.norm(B_-A_)),axis=1)) if len(q)>8 else .035; b=bola(L_+o,p,min(r_,.085))
            if ultimo is not None: elos.append([ultimo,b])
            ultimo=b
cb=bola('Head',(0,H['Head'][1]-.0,1.68),.115); elos.append([bola('Neck',H['Neck'],.075),cb])
# ---- grava
ossos=sorted({Nn[i] for i in np.unique(oq[v>0])}); A=lambda x,k=2:[round(float(q),k) for q in x]
nos=[A(Q[i])+A(fora[i],3)+[round(float(min(L[i]*100,999)),2),int(ref[i])*int(sinal[i]) if ref[i] else 0,round(float(m_[i]),2),round(float(d[i]*100),2),int(pren[i])]+[x for k in range(4) if v[i,k]>0 for x in(ossos.index(Nn[oq[i,k]]),round(float(v[i,k]),3))] for i in range(n)]
# dobras: os dois pontos que sobram de cada par de triângulos vizinhos
viz={}
for f in range(len(T)):
    for k in range(3): a,b,c3=T[f,k],T[f,(k+1)%3],T[f,(k+2)%3]; viz.setdefault((min(a,b),max(a,b)),[]).append(int(c3))
dob=[q for q in viz.values() if len(q)==2]
j=lambda x:json.dumps(x,separators=(',',':'))
open(dados+'/capa_mario.json','w',encoding='utf8',newline='\n').write('{\n"_leia": "Feito por Ferramentas/animar/corpo/mario/9_capa.py. Em centímetros, na pose de repouso: X é a esquerda do lutador, Y a frente, Z para cima. nos: pontos do pano: lugar, para fora, até onde ele pode se afastar do corpo (0 = preso na gola), vizinho que dá o rumo (negativo: para cima), quanto ele é manga (0 = costas), distância da gola pelo pano e o ponto preso mais perto, depois osso, peso...; tri; dobras: pares que não deixam o pano dobrar em quina; bolas: [osso, x, y, z, raio]; elos: bolas ligadas por um cone que o pano não atravessa; capa_mario.malha: a capa modelada, presa nos triângulos.",\n"ossos": '+j(ossos)+',\n"nos": [\n'+',\n'.join(j(x) for x in nos)+'\n],\n"tri": '+j(T.ravel().tolist())+',\n"dobras": '+j(np.array(dob).ravel().tolist())+',\n"bolas": [\n'+',\n'.join(j(x) for x in bolas)+'\n],\n"elos": '+j([[int(a),int(b)] for a,b in elos])+'\n}\n')
# as pontas dos triângulos e, por ponto: pesos, saída, normal, tangente, sinal e uv
X=np.c_[bf[vv],sai[vv],nl,tl,fina['s'][pri],uv[:,0],1-uv[:,1]].astype('<f4'); open(dados+'/capa_mario.malha','wb').write(b'DKM1'+struct.pack('<3i',n,len(vv),ind.size)+TT.astype('<i4').tobytes()+X.tobytes()+ind.astype('<i4').tobytes()); print('malha',len(vv),len(ind),X.shape,'dobras',len(dob),'bolas',len(bolas))
# ---- texturas
def enche(p): _,i=nd.distance_transform_edt(p[...,3]<=.5,return_indices=True); return p[i[0],i[1],:3]
K={k:np.load(S+'/capa/bake/'+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}; meia=lambda p:p.reshape(p.shape[0]//2,2,p.shape[1]//2,2,-1).mean((1,3)); grava=lambda p,nome:Image.fromarray((np.clip(p,0,1)[::-1]*255+.5).astype(np.uint8)).save(arena+'/'+nome+'.png')
rm,ao=enche(K['rm']),enche(K['ao']); grava(meia(enche(K['cor'])),'T_Capa_Mario'); grava(meia(enche(K['nor'])),'T_Capa_Mario_N'); grava(np.dstack([.3+.7*ao[...,0],np.clip(rm[...,1],.5,1),0*rm[...,2]]),'T_Capa_Mario_ARM')
c3=np.stack([m_,np.clip(L/.4,0,1),presa*1.],1); foto(P,T,c3,S+'/capa/pano.png',[((0,DY,1.),1.3,0,0),((0,DY,1.),1.3,180,0),((.1,DY,1.),1.3,90,0),((0,DY,1.1),1.1,0,89)],500); print('fim')

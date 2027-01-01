# carne elastica: grade de tetraedros dentro do corpo, presa nos ossos; conserva volume e contrai musculos
import numpy as np, scipy.sparse as sp; from scipy.sparse.linalg import splu; from scipy.ndimage import label,distance_transform_edt; from scipy.spatial import cKDTree
from numba import njit,prange
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,float)-a)/(b-a),0,1))
@njit(parallel=True,cache=True)
def projeta(Q,T,B,A,mu,ka,V,out):
    for t in prange(len(T)):
        F=np.zeros((3,3))
        for k in range(4):
            for i in range(3):
                for j in range(3): F[i,j]+=Q[T[t,k],i]*B[t,k,j]
        U,s,Vt=np.linalg.svd(F)
        if np.linalg.det(U)*np.linalg.det(Vt)<0:
            s[2]=-s[2]
            for i in range(3): U[i,2]=-U[i,2]
        Rr=U@Vt; d=np.zeros(3) # projeta no volume certo
        al=A[t,0,0]*(A[t,1,1]*A[t,2,2]-A[t,1,2]*A[t,2,1])-A[t,0,1]*(A[t,1,0]*A[t,2,2]-A[t,1,2]*A[t,2,0])+A[t,0,2]*(A[t,1,0]*A[t,2,1]-A[t,1,1]*A[t,2,0])
        z=np.maximum(s,.15)
        for _ in range(4):
            c=z[0]*z[1]*z[2]-al; g=np.array([z[1]*z[2],z[0]*z[2],z[0]*z[1]]); n=g@g+1e-9; z=np.maximum(z-g*c/n,.1)
        D=mu*(Rr@A[t])+ka*(U@np.diag(z)@Vt)
        for i in range(3):
            for j in range(3): out[t,i,j]=D[i,j]*V[t]
TET=np.array([[0,1,3,5],[0,3,2,6],[0,5,4,6],[3,5,6,7],[0,3,5,6]])
class Carne:
    def __init__(s,c,h=1.7):
        I=c.I; s.c=c; P=c.P[c.um]; W=c.W[c.um]; n=len(c.N); s.h=h
        fora=sum(W[:,I[x]] for x in c.N if any(k in x for k in('Head','Eye','Leg','Foot','Toe','Aba','Faixa','Bainha','Espada'))); ok=(fora<.3)&(P[:,2]>c.H[I['Spine']][2]-6)
        s.ok=ok; t=c.ju[c.T]; t=t[ok[t].all(1)]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
        am=[P[ok]]; a,b,d=P[t[:,0]],P[t[:,1]],P[t[:,2]]; L=np.maximum(np.maximum(np.linalg.norm(a-b,axis=1),np.linalg.norm(b-d,axis=1)),np.linalg.norm(a-d,axis=1)); m=int(min(12,np.ceil(L.max()/h*2)))
        for i in range(m+1):
            for j in range(m+1-i): am.append((a*i+b*j+d*(m-i-j))/m)
        am=np.concatenate(am); s.o=am.min(0)-2*h; dim=np.ceil((am.max(0)-s.o)/h).astype(int)+3; k=((am-s.o)/h).astype(int); casca=np.zeros(dim,bool); casca[tuple(k.T)]=True
        lb,_=label(~casca); cheio=lb!=lb[0,0,0]
        # o lado de baixo (cintura) e o pescoco ficam abertos: fecha fatia por fatia
        for z in range(dim[2]):
            l2,_=label(~casca[:,:,z]); cheio[:,:,z]|=(l2!=l2[0,0])
        s.cheio=cheio; cel=np.argwhere(cheio); cc=s.o+(cel+.5)*h
        # axila: a celula que junta pele do braco e do tronco e cortada
        arv=cKDTree(P[ok]); wb=sum(W[:,I[l+x]] for l in('Left','Right') for x in('Arm','ForeArm','Hand','ArmTwist','ForeArmTwist') if l+x in I)[ok]; viz=arv.query_ball_point(cc,h*.95); q=c.P[c.um]; tt=c.ju[c.T]; nf=np.cross(q[tt[:,1]]-q[tt[:,0]],q[tt[:,2]]-q[tt[:,0]]); Nv=np.zeros_like(q); [np.add.at(Nv,tt[:,j],nf) for j in range(3)]; Nv/=np.linalg.norm(Nv,axis=1)[:,None]+1e-12; Nv=Nv[ok]
        def vao(v): # duas peles que se olham, uma que anda com o braco e outra com o tronco
            if len(v)<2: return False
            a,b_=v[np.argmax(wb[v])],v[np.argmin(wb[v])]; return wb[a]-wb[b_]>.25 and Nv[a]@Nv[b_]<-.15
        corta=np.array([vao(v) for v in viz]); cel=cel[~corta]; s.cortadas=int(corta.sum())
        no=lambda q:np.ravel_multi_index(q.T,dim+1); off=np.array([[i>>0&1,i>>1&1,i>>2&1] for i in range(8)]); N8=np.stack([no(cel+o) for o in off],1)
        par=cel.sum(1)%2==0; T=[]
        for tt in TET: a=N8[par][:,tt]; T.append(a); esp=tt^1; b=N8[~par][:,esp]; T.append(b[:,[1,0,2,3]])
        T=np.concatenate(T); u,T=np.unique(T,return_inverse=True); T=T.reshape(-1,4); X=s.o+np.stack(np.unravel_index(u,dim+1),1)*h
        # so o pedaco grande
        g=sp.coo_matrix((np.ones(len(T)*3),(np.repeat(T[:,0],3),T[:,1:].ravel())),(len(X),)*2); from scipy.sparse.csgraph import connected_components as cc_; _,l=cc_(g,False); big=np.bincount(l).argmax(); T=T[l[T[:,0]]==big]; u,T=np.unique(T,return_inverse=True); T=T.reshape(-1,4); X=X[u]
        s.X=X; s.T=T; D=np.stack([X[T[:,k]]-X[T[:,0]] for k in(1,2,3)],2); det=np.linalg.det(D); vira=det<0; T[vira]=T[vira][:,[0,2,1,3]]; D=np.stack([X[T[:,k]]-X[T[:,0]] for k in(1,2,3)],2); s.V=np.linalg.det(D)/6; Bi=np.linalg.inv(D); s.B=np.concatenate([-Bi.sum(1)[:,None],Bi],1)
        d,i=arv.query(X,12); w=1/(d+.6)**2; s.Wn=(W[ok][i]*w[...,None]).sum(1)/w.sum(1)[:,None]; fundo=distance_transform_edt(np.pad(cheio,1))[1:-1,1:-1,1:-1]*h; ix=np.clip(((X-s.o)/h).astype(int),0,np.array(dim)-1); s.fundo=fundo[tuple(ix.T)]
        s.ossos(); s.monta()
    def ossos(s):
        c,I,X=s.c,s.c.I,s.X; n=len(X); s.preso=np.full(n,-1); H=c.H; lb=-np.ones(n,int)
        larg=H[I['LeftArm']][0]; zt=H[I['LeftArm']][2]; zb=H[I['Spine']][2]; yc=np.array([np.median(X[(abs(X[:,0])<larg*.5)&(abs(X[:,2]-z)<2.5)][:,1]) if ((abs(X[:,0])<larg*.5)&(abs(X[:,2]-z)<2.5)).any() else 0 for z in np.arange(zb-10,zt+12)]); y0=np.interp(X[:,2],np.arange(zb-10,zt+12),yc)
        zc=zt-20; e=(X[:,0]/(larg*.68))**2+((X[:,1]-y0)/8.5)**2+((X[:,2]-zc)/np.where(X[:,2]>zc,23,40))**2; s.lbs=(e<1)&(s.fundo>2.2)
        s.lbs|=(X[:,2]<zb+3)|(s.Wn[:,I['Neck']]+s.Wn[:,I['Head']]>.45)&(X[:,2]>zt+2)
        s.lbs|=sum(s.Wn[:,I[x]] for x in c.N if 'Hand' in x)>.3
        if c.emblema: s.lbs|=(abs(X[:,0])<larg*.66)&(X[:,1]>y0+2)&(X[:,2]>zt-27)&(X[:,2]<zt+4) # o escudo do peito e duro
        for l in('Left','Right'):
            a,b,f,m=[H[I[l+x]] for x in('Shoulder','Arm','ForeArm','Hand')]
            def seg(p,q,r0,r1,osso,ini=0,fim=0):
                d=q-p; L=np.linalg.norm(d); d=d/L; t=(X-p)@d; r=np.linalg.norm(X-p-np.clip(t,ini,L-fim)[:,None]*d,axis=1); v=(t>ini)&(t<L-fim)&(r<r0+(r1-r0)*np.clip(t/L,0,1))&~s.lbs; lb[v]=I[osso]
            seg(a,b,2.4,2.4,l+'Shoulder',1,5); seg(b,f,2.3,2.3,l+'Arm',-1.5,3); seg(f,m,2.3,2.,l+'ForeArm',2.5,0)
        s.osso=lb; s.fixo=s.lbs|(lb>=0); s.livre=np.nonzero(~s.fixo)[0]
    def monta(s,mu=1.,ka=2.5):
        s.mu,s.ka=mu,ka; n,m=len(s.X),len(s.T); r=np.repeat(np.arange(m),4); s.G=[sp.csr_matrix((s.B[:,:,j].ravel(),(r,s.T.ravel())),(m,n)) for j in range(3)]; Vd=sp.diags(s.V*(mu+ka)); K=sum(g.T@Vd@g for g in s.G).tocsc(); fx=np.nonzero(s.fixo)[0]; s.fx=fx; s.Kl=K[s.livre][:,fx]; s.lu=splu(K[s.livre][:,s.livre],permc_spec='MMD_AT_PLUS_A',options=dict(SymmetricMode=True),diag_pivot_thresh=0.)
    def musculos(s,at):
        """quanto cada tetraedro encolhe na fibra: at = lista de (ponto a, ponto b, raio, contracao), no repouso"""
        A=np.tile(np.eye(3),(len(s.T),1,1)); C=s.X[s.T].mean(1); forte=np.zeros(len(C))
        for a,b,r,k in at:
            d=b-a; L=np.linalg.norm(d); d=d/L; t=(C-a)@d; q=np.linalg.norm(C-a-np.clip(t,0,L)[:,None]*d,axis=1); f=(1-ss(r*.55,r,q))*ss(-.05,.2,t/L)*(1-ss(.8,1.05,t/L)); l=1-k*f; M=l[:,None,None]*np.outer(d,d)+(1/np.sqrt(l))[:,None,None]*(np.eye(3)-np.outer(d,d)); u=abs(k)*f>forte; A[u]=M[u]; forte=np.maximum(forte,abs(k)*f)
        return A
    def resolve(s,poses,ativa=None,it=10,fim=45):
        """poses: lista de (G,L) do repouso ao fim; ativa: musculos no fim"""
        Q=s.X.copy(); out=np.zeros((len(s.T),3,3)); Id=np.tile(np.eye(3),(len(s.T),1,1)); At=Id if ativa is None else s.musculos(ativa); ant=None
        for k,(G,L) in enumerate(poses):
            alvo=s.c.pele(G,L,s.X,s.Wn); 
            for o in np.unique(s.osso[s.osso>=0]): q=s.osso==o; alvo[q]=(s.X[q]-s.c.H[o])@G[o].T+L[o]
            if ant is not None: Q[s.livre]+=(alvo-ant)[s.livre]*.9
            ant=alvo; Q[s.fx]=alvo[s.fx]; u=(k+1)/len(poses); A=Id*(1-u)+At*u; bf=s.Kl@Q[s.fx]
            for _ in range(fim if k==len(poses)-1 else it):
                projeta(Q,s.T,s.B,A,s.mu,s.ka,s.V,out); b=sum(s.G[j].T@out[:,:,j] for j in range(3)); Q[s.livre]=s.lu.solve(b[s.livre]-bf)
        return Q
    def leva(s,Q,P,W,k=28):
        """do tetraedro para a pele: ajuste afim local, liso; no da mesma parte do corpo pesa mais"""
        arv=cKDTree(s.X); d,i=arv.query(P,k); w=np.exp(-(d/(1.35*s.h))**2); br=[j for j,n in enumerate(s.c.N) if 'Arm' in n or 'Hand' in n]; wb=W[:,br].sum(1); nb=s.Wn[:,br].sum(1); w=w*(1-ss(.45,.9,abs(nb[i]-wb[:,None])))+1e-7*np.exp(-d); w/=w.sum(1)[:,None]
        Xm=(s.X[i]*w[...,None]).sum(1); Qm=(Q[i]*w[...,None]).sum(1); dx=s.X[i]-Xm[:,None]; dq=Q[i]-Qm[:,None]; C=np.einsum('nk,nki,nkj->nij',w,dx,dx)+np.eye(3)*.02*s.h**2; M=np.einsum('nk,nki,nkj->nij',w,dq,dx)
        # regulariza para a rotacao local, nao para zero
        M0=np.einsum('nk,nki,nkj->nij',w,dq,dx); U,sg,Vt=np.linalg.svd(M0); dt=np.sign(np.linalg.det(U@Vt)); U[:,:,2]*=dt[:,None]; M+=U@Vt*.02*s.h**2; F=M@np.linalg.inv(C); return Qm+np.einsum('nij,nj->ni',F,P-Xm),F

import sys,json,struct,io,numpy as np
from numba import njit
TIPO={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
R=np.radians
def rx(g): c,s=np.cos(R(g)),np.sin(R(g)); return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def ry(g): c,s=np.cos(R(g)),np.sin(R(g)); return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def rz(g): c,s=np.cos(R(g)),np.sin(R(g)); return np.array([[c,-s,0],[s,c,0],[0,0,1]])
def entre(a,b):
    a=a/np.linalg.norm(a); b=b/np.linalg.norm(b); v=np.cross(a,b); c=a@b; K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]); return np.eye(3)+K+K@K/(1+c)
class Corpo:
    """espaco do jogo em cm: X esquerda do lutador, Y frente, Z cima (glb: x, y cima, z frente)"""
    def __init__(s,arq):
        s.emblema='Dedos' in arq or 'Soberano' in arq
        b=open(arq,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; s.G=G=json.loads(b[20:20+n]); s.B=b[28+n:]
        s.N=[G['nodes'][j]['name'] for j in G['skins'][0]['joints']]; s.I={n:i for i,n in enumerate(s.N)}
        ib=s.ler(G['skins'][0]['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype(float); s.H=np.array([np.linalg.inv(m)[:3,3] for m in ib])[:,[0,2,1]]*100
        P,W,T,M,U=[],[],[],[],[]; o=0
        for p in G['meshes'][0]['primitives']:
            a=p['attributes']; q=s.ler(a['POSITION']).astype(float)[:,[0,2,1]]*100; J=s.ler(a['JOINTS_0']).astype(int); w=s.ler(a['WEIGHTS_0']).astype(float)
            if s.G['accessors'][a['WEIGHTS_0']]['componentType']!=5126: w/=w.sum(1)[:,None]
            X=np.zeros((len(q),len(s.N)),np.float32); np.add.at(X,(np.arange(len(q))[:,None],J),w); P.append(q); W.append(X); U.append(s.ler(a['TEXCOORD_0']).astype(float)); t=s.ler(p['indices']).reshape(-1,3).astype(int); T.append(t[:,::-1]+o); M.append(np.full(len(t),p.get('material',0))); o+=len(q)
        s.P=np.concatenate(P); s.W=np.concatenate(W); s.W/=s.W.sum(1)[:,None]; s.T=np.concatenate(T); s.M=np.concatenate(M); s.U=np.concatenate(U)
        s.pai={}
        for nd in G['nodes']:
            for c in nd.get('children',[]): s.pai[G['nodes'][c]['name']]=nd['name']
        _,s.um,s.ju=np.unique(np.round(s.P*1e3),axis=0,return_index=True,return_inverse=True); s.ju=s.ju.ravel()
    def ler(s,i): a=s.G['accessors'][i]; v=s.G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(s.B,TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
    def cor(s):
        from PIL import Image; C=np.full((len(s.P),3),.55); 
        for k,m in enumerate(s.G['materials']):
            t=m.get('pbrMetallicRoughness',{}).get('baseColorTexture'); 
            if not t: continue
            im=s.G['images'][s.G['textures'][t['index']]['source']]; v=s.G['bufferViews'][im['bufferView']]; o=v.get('byteOffset',0); A=np.array(Image.open(io.BytesIO(s.B[o:o+v['byteLength']])).convert('RGB'))/255.
            q=np.unique(s.T[s.M==k]); h,w=A.shape[:2]; C[q]=A[np.clip((s.U[q,1]%1*h).astype(int),0,h-1),np.clip((s.U[q,0]%1*w).astype(int),0,w-1)]
        return C
    def pose(s,l=None,**k):
        """como FDKEsqueleto::Resolver. bracos: dict lado->(sobe,frente,bF,bA,bT,cot). Devolve giro e lugar de cada osso"""
        n=len(s.N); G=[np.eye(3)]*n; L=s.H.copy(); feito=set(); br=k['b']; ritmo=k.get('ritmo'); ordem=[]
        def prof(x): return 0 if x not in s.pai or s.pai[x] not in s.I else 1+prof(s.pai[x])
        for nm in sorted(s.N,key=prof):
            i=s.I[nm]; p=s.I.get(s.pai.get(nm,''),-1)
            if p>=0: L[i]=L[p]+G[p]@(s.H[i]-s.H[p]); G[i]=G[p]
            for lado,sg in(('Left',1),('Right',-1)):
                if not nm.startswith(lado) or lado not in br: continue
                so,fr,bf,ba,bt,co=br[lado]
                if nm==lado+'Shoulder':
                    alto=max(0,max(abs(bf),ba)-70); G[i]=G[p]@rz(sg*fr)@ry(-sg*(so+alto*.22)) if ritmo is None else G[p]@ritmo(sg,so,fr,bf,ba,bt)
                up=rx(bf)@ry(-sg*ba)@rz(sg*bt); A=lambda a,b:entre(s.H[s.I[lado+b]]-s.H[s.I[lado+a]],np.array([0,0,-1.]))
                if nm==lado+'Arm': G[i]=G[s.I['Spine2']]@up@A('Arm','ForeArm')
                if nm==lado+'ForeArm': G[i]=G[s.I['Spine2']]@up@rx(co)@A('ForeArm','Hand')
                if nm==lado+'ArmTwist': G[i]=G[s.I['Spine2']]@up@rz(-sg*bt*.62)@A('Arm','ForeArm')
        return np.array(G),L
    def pele(s,G,L,P=None,W=None):
        P=s.P if P is None else P; W=s.W if W is None else W; Q=np.zeros_like(P)
        for i in range(len(s.N)):
            q=np.nonzero(W[:,i]>0)[0]
            if len(q): Q[q]+=W[q,i][:,None]*((P[q]-s.H[i])@G[i].T+L[i])
        return Q
@njit(cache=True)
def raster(X,Y,Z,T,S,w,h,C):
    D=np.full((h,w),-1e9); O=np.zeros((h,w,3))+.12
    for t in range(len(T)):
        a,b,c=T[t]; x0,y0,x1,y1,x2,y2=X[a],Y[a],X[b],Y[b],X[c],Y[c]; d=(x1-x0)*(y2-y0)-(x2-x0)*(y1-y0)
        if d==0: continue
        for y in range(max(0,int(min(y0,y1,y2))),min(h,int(max(y0,y1,y2))+2)):
            for x in range(max(0,int(min(x0,x1,x2))),min(w,int(max(x0,x1,x2))+2)):
                u=((x-x0)*(y2-y0)-(x2-x0)*(y-y0))/d; v=((x1-x0)*(y-y0)-(x-x0)*(y1-y0))/d
                if u<-1e-6 or v<-1e-6 or u+v>1+1e-6: continue
                z=Z[a]*(1-u-v)+Z[b]*u+Z[c]*v
                if z>D[y,x]:
                    D[y,x]=z
                    for k in range(3): O[y,x,k]=(C[a,k]*(1-u-v)+C[b,k]*u+C[c,k]*v)*(S[a]*(1-u-v)+S[b]*u+S[c]*v)
    return O
def normais(s,Q):
    q=Q[s.um]; t=s.ju[s.T]; n=np.cross(q[t[:,1]]-q[t[:,0]],q[t[:,2]]-q[t[:,0]]); N=np.zeros_like(q); [np.add.at(N,t[:,k],n) for k in range(3)]; N/=np.linalg.norm(N,axis=1)[:,None]+1e-12; return N[s.ju]
def foto(s,Q,C,gira=0,centro=(0,0,150),larg=110,w=420,h=420):
    N=normais(s,Q); V=(Q-np.array(centro))@rz(gira).T; n=N@rz(gira).T; k=w/larg # camera na frente (+Y), olhando para -Y; a esquerda dele fica na direita da foto
    luz=np.array([-.45,.65,.6]); luz/=np.linalg.norm(luz); S=.28+.85*np.clip(n@luz,0,1)+.18*np.clip(n@np.array([.8,.3,-.2]),0,1)
    return raster(w/2+V[:,0]*k,h/2-V[:,2]*k,V[:,1],s.T,S,w,h,C)
def grava(fs,arq,col):
    from PIL import Image; w=[np.concatenate(fs[i:i+col],1) for i in range(0,len(fs),col)]; A=np.concatenate(w,0); Image.fromarray((np.clip(A,0,1)**.8*255).astype(np.uint8)).save(arq)

# As capas acompanham a musculatura: a gola, o lugar em que o pano descansa nos ombros e a pele que ele nao atravessa tem de subir com o deltoide, senao o ombro cheio fura o pano.
#   uv run --no-project --with numpy --with scipy --with numba --with pillow python Ferramentas/animar/musculos/capas.py [Dedos Soberano Mario Roveda]
# Rode depois de gerar.py desses lutadores ou de refazer a capa (Ferramentas/animar/capa.mjs). Sai Content/Dados/musculos/capa_<quem>.json: por ponto da capa, na ordem do arquivo dela, os pesos novos e quanto cada forma o leva; quem le e FDKMusculoCapa (DKMusculo.cpp)
import os; os.environ.setdefault('NUMBA_NUM_THREADS','2'); os.environ.setdefault('OPENBLAS_NUM_THREADS','2')
import sys,json,struct,numpy as np; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from gerar import *; from scipy.spatial import cKDTree
CAPAS={'Dedos':'capa','Soberano':'capa_soberano','Mario':'capa_mario','Roveda':'capa_roveda'}
def ler_musculos(q,n):
    b=open(f'Fonte/Musculos/{q}.bin','rb').read(); k=struct.unpack('<I',b[4:8])[0]; cab=json.loads(b[8:8+k]); o=8+k; N=cab['pontos']
    def pega(t,m):
        nonlocal o; a=np.frombuffer(b,t,m,o); o+=a.nbytes; return a
    P=pega('<f4',N*3).reshape(-1,3).astype(float); ib=pega('u1',N*4).reshape(-1,4); vb=pega('u1',N*4).reshape(-1,4); pega('u1',N); F={}
    for f in cab['formas']: i=pega('<u4',f['n']); D=np.zeros((N,3)); D[i]=pega('<i2',f['n']*3).reshape(-1,3)*f['escala']; pega('<i2',f['n']*3); F[f['nome']]=D
    assert o==len(b); W=np.zeros((N,n+2)); np.add.at(W,(np.arange(N)[:,None],ib),vb/255); return P,W,F
def pontos(c,q):
    """os pontos presos na pele, na ordem em que DKCapa.cpp e DKManto.cpp os leem: lugar, lado de fora e pesos"""
    J=json.load(open(f'Content/Dados/{CAPAS[q]}.json',encoding='utf-8')); L,N,W=[],[],[]
    if q=='Mario': linhas=[(x[:3],x[3:6],[(J['ossos'][int(a)],b) for a,b in zip(x[k::2],x[k+1::2])]) for lista,k in((J['nos'],11),(J['pele'],6)) for x in lista]
    else: linhas=[(x[0],x[1],x[2:]) for lista in('gola','pele','costas','ombros') for x in J[lista]]
    for l,f,p in linhas:
        w=np.zeros(len(c.N)); [w.__setitem__(c.I[o],w[c.I[o]]+v) for o,v in p]; L.append(l); N.append(f); W.append(w/w.sum())
    return np.array(L,float),np.array(N,float),np.array(W,np.float32)
if __name__=='__main__':
    for q in sys.argv[1:] or CAPAS:
        c=Corpo(f'Fonte/Modelos/SK_{q}.glb'); P,W,F=ler_musculos(q,len(c.N)); L,Nf,Wc=pontos(c,q); Wn,ib,vb=novos_pesos(c,L,Wc); H=np.concatenate([c.H,c.H[[c.I['LeftArm'],c.I['RightArm']]]])
        # cada ponto anda como a pele embaixo dele que olha para o mesmo lado e segue os mesmos ossos; longe da pele, cada vez menos
        nv=np.zeros_like(P); ar=cKDTree(c.P); nv=normais(c,c.P)[ar.query(P)[1]]; d,i=cKDTree(P).query(L,24); w=np.exp(-((d-d[:,:1])/1.6)**2)*(np.einsum('nkj,nj->nk',nv[i],Nf)>-.1)*np.maximum(1-abs(W[i]-Wn[:,None]).sum(2)*.5,.02)+1e-9*np.exp(-d); w/=w.sum(1)[:,None]; some=1-ss(4,12,d[:,0]); D={n:(f[i]*w[...,None]).sum(1)*some[:,None] for n,f in F.items() if 'Ombro' in n}
        J=json.load(open(f'Content/Dados/musculos/{q}.json')); O=c.N+['LeftDeltoide','RightDeltoide']
        for pose in CONFERE[:3]:
            G,Lo=caminho(c,pose+(40,))[-1]; Go,Lp=ossos(c,G,Lo); De,Dc=np.zeros_like(P),np.zeros_like(L)
            for s in('Left','Right'):
                for k,x in enumerate(pesos_das_formas(np.array(J['contas'][s]),np.array(J['amostras'][s]),do_braco(c,G,s))[1:]): De+=F[f'Musculo_Ombro{k}_{s}']*x; Dc+=D[f'Musculo_Ombro{k}_{s}']*x
            pele=veste(H,Go,Lp,P+De,W)[0]; A=veste(c.H,G,Lo,L,Wc)[0]; B,M=veste(H,Go,Lp,L+Dc,Wn); n=np.einsum('nij,nj->ni',M,Nf); n/=np.linalg.norm(n,axis=1)[:,None]+1e-9; perto=d[:,0]<4; f=lambda Y:[round(float(x),1) for x in np.percentile((((pele[i[:,0]]-Y)*n).sum(1)-((P[i[:,0]]-L)*Nf).sum(1))[perto],[50,90,99])]; print(q,pose,'a pele passa do ponto da capa (metade, 90%, 99%): antes',f(A),'cm, agora',f(B),'cm')
        usa=sorted(set(ib[vb>0].tolist())); sai=dict(ossos=[O[x] for x in usa],pesos=[[x for a,b in zip(ib[k],vb[k]) if b for x in(usa.index(a),int(b))] for k in range(len(L))],formas={n:[x for k in np.nonzero(np.linalg.norm(v,axis=1)>.05)[0] for x in(int(k),*(round(float(y),2) for y in v[k]))] for n,v in D.items()})
        json.dump(sai,open(f'Content/Dados/musculos/capa_{q}.json','w'),separators=(',',':')); print(q,len(L),'pontos,',round(os.path.getsize(f'Content/Dados/musculos/capa_{q}.json')/1e3),'kB',flush=True)

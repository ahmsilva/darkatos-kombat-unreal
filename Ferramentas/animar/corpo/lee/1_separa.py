# separa a pele do cabelo na cabeça do Marcão do Mal, que veio numa casca só. A cor da foto decide; sobrancelha, olho, cílio e narina são escuros mas contam como pele
#   1_separa.py SK_Lee_velho.glb pasta
import sys,os,numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import glb
A=glb.Abre(sys.argv[1]); T=sys.argv[2]; p=A.G['meshes'][0]['primitives'][1]; at=p['attributes']; P=glb.vira(A.ler(at['POSITION'])); U=A.ler(at['TEXCOORD_0']).astype(float); I=A.ler(p['indices']).reshape(-1,3).astype(int); W=A.pesos(at)
F=A.imagem(4)/255.; R=F.shape[0]; q=np.clip((U*R).astype(int),0,R-1); C=F[q[:,1],q[:,0]]
_,um,ju=np.unique(np.round(P*1e5),axis=0,return_index=True,return_inverse=True); ju=ju.ravel(); n=len(um); X=P[um]; t=ju[I]; bom=(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,2]!=t[:,0]); I,t=I[bom],t[bom]
uc=(U[I[:,0]]+U[I[:,1]]+U[I[:,2]])/3; q=np.clip((uc*R).astype(int),0,R-1); ct=(F[q[:,1],q[:,0]]+C[I].sum(1))/4; pele=((ct@np.array([.3,.59,.11])>.20)&(ct[:,0]-ct[:,2]>.09)).astype(float); c=X[t].mean(1)
rosto=(abs(c[:,0])<.075)&(c[:,2]<1.664)&(c[:,1]<-.02); pele[rosto]=1
# votação entre vizinhos: tira as ilhotas de cor
E=np.concatenate([np.sort(t[:,[a,b]],1) for a,b in((0,1),(1,2),(2,0))]); dono=np.tile(np.arange(len(t)),3); o=np.lexsort((E[:,1],E[:,0])); E,dono=E[o],dono[o]; ig=(E[1:]==E[:-1]).all(1); viz=np.stack([dono[:-1][ig],dono[1:][ig]],1); gr=np.bincount(viz.ravel(),minlength=len(t))
for _ in range(12): s=np.bincount(viz[:,0],pele[viz[:,1]],len(t))+np.bincount(viz[:,1],pele[viz[:,0]],len(t)); pele=((s+pele*1.2)/(gr+1.2)>.5).astype(float)
pele[rosto]=1
def ilhas(v): e=viz[(pele[viz[:,0]]==v)&(pele[viz[:,1]]==v)]; k,l=connected_components(coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(len(t),)*2),False); return l,np.bincount(l)
for v,mini in((1,250),(0,60)): l,tam=ilhas(v); pele[(pele==v)&(tam[l]<mini)]=1-v
pele[((c[:,1]>.02)&(abs(c[:,0])<.076)&(c[:,2]>1.56))|((c[:,1]>.02)&(c[:,2]>1.655))|(c[:,2]>1.712)]=0 # o couro cabeludo entre os cachos vai com o cabelo, que o material escurece
print('LOG pele',int(pele.sum()),'cabelo',int((1-pele).sum()),'triângulos; pontos soldados',n)
np.savez(T+'/cabeca.npz',P=X,I=t,U=U[I].reshape(-1,2),W=W[um],pele=pele)

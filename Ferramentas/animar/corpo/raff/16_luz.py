# Blender: a última passada do Raff e do Mario (DK_QUEM), depois de 15_cabelo.py. Mede a luz na cabeça e enxuga o arquivo:
#   blender -b --factory-startup -P Ferramentas/animar/corpo/raff/16_luz.py -- SK_Raff_cabelo.glb saida.glb
# No corpo (M_Raff ou M_Mario), TEXCOORD_1 passa a dizer: x = quanto a luz atravessa ali (orelha e asa do nariz são finas); y = o quanto o lugar é fechado (0 aberto, 1 fundo). Quem usa é materiais/vivo_*.hlsl
# As expressões só mexem uns poucos pontos do corpo: ele vai em dois pedaços, com o mesmo material, e o que não mexe repete sempre os mesmos zeros. O jogo junta os dois.
import sys,os,copy,numpy as np
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','lee')); from glb import Abre,Grava,vira
from mathutils.bvhtree import BVHTree; from mathutils import Vector
ENTRA,SAI=sys.argv[-2:]; A=Abre(ENTRA); G=A.G; ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); prs=G['meshes'][0]['primitives']; nome=lambda p:G['materials'][p['material']]['name']
corpo=next(p for p in prs if nome(p)=='M_'+os.environ.get('DK_QUEM','Raff')); at=corpo['attributes']; P=vira(A.ler(at['POSITION'])); N=vira(A.ler(at['NORMAL'])); I=A.ler(corpo['indices']).reshape(-1,3).astype(int); oculos=(A.ler(at['TEXCOORD_3'])==0).all(1)&(P[:,2]>1.59)&(P[:,2]<1.68)
# ---- raios lançados na própria cabeça
_,g=np.unique(np.round(P*2e5),axis=0,return_inverse=True); g=g.ravel(); n=g.max()+1; Q=np.zeros((n,3)); Q[g]=P; NQ=np.zeros((n,3)); np.add.at(NQ,g,N); NQ/=np.maximum(np.linalg.norm(NQ,axis=1),1e-9)[:,None]; oq=np.zeros(n,bool); oq[g]=oculos
T=g[I]; T=T[(Q[T][:,:,2]>1.42).any(1)]; pele=BVHTree.FromPolygons(Q.tolist(),T[~oq[T].any(1)].tolist()); tudo=BVHTree.FromPolygons(Q.tolist(),T.tolist())
r=np.random.default_rng(3).normal(size=(16,3)); r/=np.linalg.norm(r,axis=1)[:,None]; fino=np.zeros(n); fecha=np.zeros(n); quais=np.where((Q[:,2]>1.45)&~oq)[0]
for i in quais:
    m,p=NQ[i],Q[i]; d=[]; s=0.
    for q in r[:6]: v=-m*1.5+q*.5; h=pele.ray_cast(Vector(p-m*.0008),Vector(v/np.linalg.norm(v)),.06); d.append(h[3] if h[0] is not None else .06)
    for q in r: v=m*1.05+q; h=tudo.ray_cast(Vector(p+m*.0012),Vector(v/np.linalg.norm(v)),.04); s+=1. if h[0] is None else h[3]/.04
    fino[i]=np.exp(-max(np.median(d)-.002,0)/.0075); fecha[i]=1-s/len(r)
E=np.unique(np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1),axis=0); E=E[E[:,0]!=E[:,1]]; gr=np.bincount(E.ravel(),minlength=n)
for _ in range(2): # a média com os vizinhos tira o granulado dos raios
    for x in(fino,fecha): k=np.zeros(n); np.add.at(k,E[:,0],x[E[:,1]]); np.add.at(k,E[:,1],x[E[:,0]]); x[:]=.5*x+.5*np.where(gr>0,k/np.maximum(gr,1),x)
so=ss(1.45,1.50,Q[:,2])*~oq; fino*=so; fecha*=so; LUZ=np.stack([fino[g],fecha[g]],1); print('LOG pontos finos',int((fino>.5).sum()),'fechados',int((fecha>.5).sum()),'de',len(quais))
# ---- grava de novo, só com o que é usado
W=Grava(); feito={}; zeros={}
def leva(i): # acessor sem mudança
    if i not in feito: a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; feito[i]=W.poe(A.ler(i),a['type'],a['componentType'],v.get('target'),'min' in a)
    return feito[i]
def zero(n):
    if n not in zeros: zeros[n]=W.poe(np.zeros((n,3)),'VEC3',mm=True)
    return zeros[n]
def parte(p,tri,muda={},curta=False): # um pedaço da peça, só com os pontos dele; curta: a normal do fio não precisa mudar com a expressão
    us=np.unique(tri); de=np.full(us.max()+1,-1); de[us]=np.arange(len(us)); o={'material':p['material'],'mode':4,'attributes':{},'targets':[]}
    for k,i in p['attributes'].items(): a=G['accessors'][i]; x=muda.get(k,A.ler(i))[us]; o['attributes'][k]=W.poe(x,a['type'],a['componentType'],mm=k=='POSITION')
    for t in p['targets']:
        q={}
        for k in('POSITION','NORMAL'): x=A.ler(t[k])[us]; q[k]=zero(len(us)) if not x.any() or (curta and k=='NORMAL') else W.poe(x,'VEC3',mm=k=='POSITION')
        o['targets'].append(q)
    o['indices']=W.poe(de[tri].reshape(-1,1),'SCALAR',5125,34963); print('LOG',nome(p),len(us),'pontos',len(tri),'triângulos',len({i for t in o['targets'] for i in t.values()}),'listas'); return o
nova=[]
for p in prs:
    tri=A.ler(p['indices']).reshape(-1,3).astype(int); m=np.zeros(len(A.ler(p['attributes']['POSITION'])),bool)
    for t in p['targets']:
        for k in('POSITION','NORMAL'): m|=(A.ler(t[k])!=0).any(1)
    if p is corpo and os.environ.get('DK_QUEM')=='Roveda': # o cabelo esculpido, que some quando o capacete fecha (DKLutador esconde a peça M_Couro): tudo o que fica dentro dele e não se vê pela abertura
        c=P[tri].mean(1); some=(c[:,2]>1.56)&~((np.abs(c[:,0])<.088)&(c[:,1]<-.03)&(c[:,2]<1.700)); couro=dict(p,material=len(G['materials'])); G['materials'].append(dict(G['materials'][p['material']],name='M_Couro')); resto=tri[~some]; mexe=m[resto].any(1); nova+=[parte(p,resto[mexe],{'TEXCOORD_1':LUZ}),parte(p,resto[~mexe],{'TEXCOORD_1':LUZ}),parte(couro,tri[some],{'TEXCOORD_1':LUZ})]; continue
    if p is corpo: mexe=m[tri].any(1); nova+=[parte(p,tri[mexe],{'TEXCOORD_1':LUZ}),parte(p,tri[~mexe],{'TEXCOORD_1':LUZ})]
    elif nome(p)=='M_Pelo': alto=vira(A.ler(p['attributes']['POSITION']))[tri][:,:,2].min(1)>1.61; nova+=[parte(p,t,curta=True) for t in(tri[alto],tri[~alto]) if len(t)] # os da testa e dos olhos, e os da barba
    else: nova.append(parte(p,tri))
assert sum(W.ACC[p['indices']]['count'] for p in nova)==sum(G['accessors'][p['indices']]['count'] for p in prs)
G['meshes'][0]['primitives']=nova
for s in G['skins']: s['inverseBindMatrices']=leva(s['inverseBindMatrices'])
for a in G.get('animations',[]):
    for s in a['samplers']: s['input'],s['output']=leva(s['input']),leva(s['output'])
for k,im in enumerate(G['images']): im['bufferView']=W.bruto(A.bytes_da_imagem(k))
print('LOG',SAI,round(W.fecha(G,SAI),1),'MB')

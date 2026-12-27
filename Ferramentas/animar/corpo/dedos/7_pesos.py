# limpa os pesos: dedos, cabeça, gola do traje, cada lado só no seu lado; guarda rig.npz
import bpy,sys,os,numpy as np,heapq
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from medidas import M
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/rig0.blend'); o=bpy.data.objects['Body']; m=o.data; arm=bpy.data.objects['Armature']
Z=np.load(S+'/pesos0.npz'); W=Z['W']; N=list(Z['N']); co=Z['co']; I={n:i for i,n in enumerate(N)}; nv=len(co)
pos={b.name:np.array(b.head_local[:]) for b in arm.data.bones}; pai={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}
E=np.array([e.vertices[:] for e in m.edges]); viz=[[] for _ in range(nv)]
for a,b in E: d=np.linalg.norm(co[a]-co[b]); viz[a].append((b,d)); viz[b].append((a,d))
tri=np.array([p.vertices[:] for p in m.polygons]); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2)
C=np.load(S+'/bake/cor.npy').astype(np.float32); R=C.shape[0]; cv=np.zeros((nv,3)); cv[tri.ravel()]=C[np.clip((U[:,1]*R).astype(int),0,R-1),np.clip((U[:,0]*R).astype(int),0,R-1),:3]
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); x,y,z=co.T
def geo(src,ok):
    D=np.full(nv,99.); D[src]=0; Q=[(0,int(s)) for s in src]
    while Q:
        d,a=heapq.heappop(Q)
        if d>D[a]: continue
        for b,w in viz[a]:
            if ok[b] and d+w<D[b]: D[b]=d+w; heapq.heappush(Q,(d+w,b))
    return D
# --- dedos: do vão para a ponta, cada ponto é só do seu dedo (quem está mais perto da ponta dele andando pela pele)
PONTA={k:M['PONTA'][f'Hand{k}3'] for k in('Index','Middle','Ring','Pinky')}; PX0,PX1,PZ=M['POLEGAR']
for L,s in(('Left',1),('Right',-1)):
    solto=(x*s>M['DEDO_X'])&(z<.8605); DD=[]
    for k,p in PONTA.items(): i=np.argmin(((co-np.array((p[0]*s,p[1],p[2])))**2).sum(1)); DD.append(geo([i],solto))
    DD=np.array(DD); dono=DD.argmin(0); tem=solto&(DD.min(0)<9)
    for q,k in enumerate(PONTA):
        meus=[I[f'{L}Hand{k}{j}'] for j in(1,2,3)]; v=tem&(dono==q); t=W[np.ix_(v,meus)]; r=t.sum(1); t[r<.02]=(1,0,0); W[v]=0; W[np.ix_(v,meus)]=t/t.sum(1)[:,None]
    pol=(x*s>PX0)&(x*s<PX1)&(z<PZ); meus=[I[f'{L}HandThumb{j}'] for j in(1,2,3)]; t=W[np.ix_(pol,meus)]; t[t.sum(1)<.02]=(0,0,1); W[pol]=0; W[np.ix_(pol,meus)]=t/t.sum(1)[:,None]
    print('LOG dedos',L,[int((tem&(dono==q)).sum()) for q in range(4)],'polegar',pol.sum())
# --- cabeça dura do queixo para cima; o pescoço passa aos poucos
cab=(abs(x)<.13)&(z>1.47); pele=cab&(cv[:,0]-cv[:,2]>.05)&(cv[:,1]>.45*cv[:,0])|(z>1.53)|cab&(z>1.505)&(y<M['CABECA']-.085); r=ss(1.505,1.575,z+np.clip(M['CABECA']-y-.03,0,.08)*.95); q=pele&cab&(z>1.505); base=W[q].copy(); base[:,I['Head']]=0; base/=base.sum(1)[:,None]+1e-9; vaz=base.sum(1)<.5; base[vaz,I['Neck']]=1; W[q]=base*(1-r[q])[:,None]; W[q,I['Head']]+=r[q]
# --- gola e pregas do traje: vão com o peito e os ombros, quase nada com o pescoço
traje=(z>1.40)&(z<1.53)&(abs(x)<.17)&~pele&~((cv[:,0]-cv[:,2]>.05)&(cv[:,1]>.45*cv[:,0]))
for _ in range(3):
    c=np.zeros(nv); n_=np.zeros(nv); np.add.at(c,E[:,0],traje[E[:,1]]); np.add.at(c,E[:,1],traje[E[:,0]]); np.add.at(n_,E.ravel(),1); traje=np.where(c/n_>.6,True,np.where(c/n_<.3,False,traje))
k=W[:,I['Head']]+W[:,I['Neck']]*.8; W[traje,I['Spine2']]+=k[traje]; W[traje,I['Head']]=0; W[traje,I['Neck']]*=.2; print('LOG gola',traje.sum(),'pele do pescoço',q.sum())
# --- cada lado só no seu lado
for n,i in I.items():
    if n.startswith('Left') and 'Shoulder' not in n: W[x<-.004,i]=0
    if n.startswith('Right') and 'Shoulder' not in n: W[x>.004,i]=0
# --- cintura firme: a coxa não puxa o cinto
k=ss(.99,1.04,z)
for n in('LeftUpLeg','RightUpLeg'): W[:,I['Hips']]+=W[:,I[n]]*k; W[:,I[n]]*=1-k
# --- tronco longe da axila não sobe com o braço
BR=[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]; tor=np.where((abs(x)<.205)&(z<1.34)&(z>.96)&(W[:,BR].sum(1)<.6))[0]; f=1-ss(1.18,1.33,z[tor]); t=W[np.ix_(tor,BR)]*f[:,None]; W[np.ix_(tor,BR)]-=t; W[tor,I['Spine1']]+=t.sum(1); print('LOG tronco solto do braço',(t.sum(1)>.02).sum())
# --- alisa (menos nos dedos e na cabeça)
W/=W.sum(1)[:,None]+1e-12; grau=np.zeros(nv); np.add.at(grau,E.ravel(),1); dedo=W[:,[i for n,i in I.items() if n[-1] in '123' and 'Hand' in n]].sum(1)
kk=np.where(dedo>.02,.22,.5)
for _ in range(4): a=np.zeros_like(W); np.add.at(a,E[:,0],W[E[:,1]]); np.add.at(a,E[:,1],W[E[:,0]]); W=W+(a/grau[:,None]-W)*kk[:,None]
# --- só 4 ossos por ponto
c=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,c,1); v[v<.01]=0; v/=v.sum(1)[:,None]; W=np.zeros_like(W); np.put_along_axis(W,c,v,1)
np.savez(S+'/rig.npz',W=W,N=np.array(N),co=co,E=E,tri=tri,J=np.array(list(pos)),P=np.array([pai[n] or '' for n in pos]),H=np.array([pos[n] for n in pos]),cv=cv); print('LOG ok')

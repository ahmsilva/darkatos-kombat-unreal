# limpa os pesos: dedos, armadura dura, ombreiras e abas nos ossos delas, cabeça, luvas e botas; guarda rig.npz
import bpy,sys,numpy as np,heapq
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/rig0.blend'); o=bpy.data.objects['Body']; m=o.data; arm=bpy.data.objects['Armature']
Z=np.load(S+'/pesos0.npz'); N=list(Z['N']); co=Z['co']; nv=len(co); EXTRA=['LeftOmbreira','RightOmbreira','LeftAba','RightAba','AbaFrente','AbaTras']; W=np.concatenate([Z['W'],np.zeros((nv,len(EXTRA)))],1); N+=EXTRA; I={n:i for i,n in enumerate(N)}
pos={b.name:np.array(b.head_local[:]) for b in arm.data.bones}; pai={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}
E=np.array([e.vertices[:] for e in m.edges]); viz=[[] for _ in range(nv)]
for a,b in E: d=np.linalg.norm(co[a]-co[b]); viz[a].append((b,d)); viz[b].append((a,d))
tri=np.array([p.vertices[:] for p in m.polygons]); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2)
C=np.load(S+'/bake/cor.npy').astype(np.float32); R=C.shape[0]; cv=np.zeros((nv,3)); cv[tri.ravel()]=C[np.clip((U[:,1]*R).astype(int),0,R-1),np.clip((U[:,0]*R).astype(int),0,R-1),:3]
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); x,y,z=co.T; ax=abs(x)
def geo(src,ok):
    D=np.full(nv,99.); D[src]=0; Q=[(0,int(s)) for s in src]
    while Q:
        d,a=heapq.heappop(Q)
        if d>D[a]: continue
        for b,w in viz[a]:
            if ok[b] and d+w<D[b]: D[b]=d+w; heapq.heappush(Q,(d+w,b))
    return D
def maioria(q,vezes=3): # tapa buraquinhos
    n=np.zeros(nv); np.add.at(n,E.ravel(),1)
    for _ in range(vezes): c=np.zeros(nv); np.add.at(c,E[:,0],q[E[:,1]]); np.add.at(c,E[:,1],q[E[:,0]]); q=np.where(c/n>.6,True,np.where(c/n<.3,False,q))
    return q
def so(q,onde,peso): W[q]=0; W[np.ix_(np.where(q)[0],[I[k] for k in onde])]=np.stack([np.broadcast_to(p,nv)[q] for p in peso],1)
tudo=np.ones(nv,bool); W/=W.sum(1)[:,None]+1e-12
# --- dedos: cada ponto depois do corte é só do seu dedo (quem está mais perto da ponta dele andando pela pele)
PONTA={'Index':(.4835,-.1330,.8520),'Middle':(.4955,-.1080,.8430),'Ring':(.4960,-.0800,.8480),'Pinky':(.4965,-.0510,.8610)}
d=np.array([.28,-.25,-.92]); d/=np.linalg.norm(d); C0=np.array([.466,-.076,.905])
for L,s in(('Left',1),('Right',-1)):
    t_=(co*np.array([s,1,1])-C0)@d; solto=(x*s>.44)&(t_>.0025); DD=[]
    for k,p in PONTA.items(): i=np.argmin(((co-np.array((p[0]*s,p[1],p[2])))**2).sum(1)); DD.append(geo([i],solto))
    DD=np.array(DD); dono=DD.argmin(0); tem=solto&(DD.min(0)<9); print('LOG dedos',L,[int((tem&(dono==q)).sum()) for q in range(4)],'soltos sem dono',int((solto&~tem).sum()),'com dois donos',int((tem&((DD<9).sum(0)>1)).sum()))
    for q,k in enumerate(PONTA):
        meus=[I[f'{L}Hand{k}{j}'] for j in(1,2,3)]; v=tem&(dono==q); t=W[np.ix_(v,meus)]; r=t.sum(1); t[r<.02]=(1,0,0); W[v]=0; W[np.ix_(v,meus)]=t/t.sum(1)[:,None]
    pol=(x*s>.38)&(x*s<.434)&(z<.925); meus=[I[f'{L}HandThumb{j}'] for j in(1,2,3)]; t=W[np.ix_(pol,meus)]; t[t.sum(1)<.02]=(0,0,1); W[pol]=0; W[np.ix_(pol,meus)]=t/t.sum(1)[:,None]; print('LOG polegar',pol.sum())
# --- o que é de quê, pela cor: malha azul, couro branco ou dourado
azul=maioria(cv[:,2]>cv[:,0]*1.25+.01); OUT=[i for n,i in I.items() if any(k in n for k in('Arm','Hand','Shoulder'))]; BRA=[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]
# --- ombreiras: casca solta do braço de x=.195 para fora; para dentro, passa aos poucos para o peito
omb=np.zeros(nv,bool)
for s in(1,-1):
    fora=(x*s>.197); Dp=geo([np.argmax(np.where((x*s>.2)&(z>1.44),x*s,-9))],fora); Db=geo([np.argmin(((co-np.array((.30*s,.026,1.187)))**2).sum(1))],fora); q=fora&(Dp<9); print('LOG ombreira',int(q.sum()),'separada do braço',bool(Db[np.where(q)[0]].min()>9)); omb|=q
bra=(ax>.197)&~omb
queixo=(ax<.075)&(y<-.04)&(z>1.485); dura=(~azul)&(z>1.17)&(ax<=.197)&(z<1.53)&~((np.hypot(x,y-.018)<.082)&(z>1.44))&~queixo; dura=maioria(dura)&(ax<=.197)&~queixo|omb
q=dura; base=W[q].copy(); base[:,OUT]=0; base[:,[I['Head'],I['Neck']]]=0; r=base.sum(1); base[r<.05]=0; base[r<.05,I['Spine2']]=1; base/=base.sum(1)[:,None]
k=(ss(.095,.215,ax)*np.maximum(ss(.165,.205,ax),ss(1.33,1.43,z)))[q]; W[q]=base*(1-k)[:,None]
for L,s in(('Left',1),('Right',-1)): l=np.where(q)[0][(x[q]*s>0)]; W[l,I[L+'Ombreira']]+=k[x[q]*s>0]
print('LOG armadura dura',dura.sum(),'pontos de braço',bra.sum())
# --- malha azul debaixo do peito: só mexe com o braço perto da cava
q=azul&(ax<.13)&(z>1.17)&(z<1.53); f=ss(.07,.13,ax[q]); t=W[np.ix_(np.where(q)[0],OUT)]*(1-f)[:,None]; W[np.ix_(np.where(q)[0],OUT)]-=t; W[q,I['Spine2']]+=t.sum(1)
# --- abas: soltas abaixo da cintura; de lá para cima vale a mais próxima andando pela superfície
SEM={'AbaFrente':(0,-.155,.75),'AbaTras':(0,.172,.80),'LeftAba':(.235,-.02,.785),'RightAba':(-.235,-.02,.785)}; baixo=(z<1.088)&(ax<.27)&(z>.70)
DA=np.array([geo([np.argmin(((co-np.array(p))**2).sum(1))],baixo) for p in SEM.values()]); DC=geo(np.where(baixo&(z<.72))[0],baixo); qual=DA.argmin(0); aba=baixo&(DA.min(0)<DC-.0)&(DA.min(0)<.62); aba=aba&~((z<1.0)&azul)
for i,(k,z1) in enumerate((('AbaFrente',1.073),('AbaTras',1.078),('LeftAba',1.06),('RightAba',1.06))): q=aba&(qual==i); w=1-ss(.99,z1,z); so(q,(k,'Hips'),(w,1-w)); print('LOG',k,q.sum(),co[q].min(0).round(3),co[q].max(0).round(3))
# --- cabeça dura do queixo para cima; o pescoço passa aos poucos; o que está dentro da gola vai com o peito
pesc=(np.hypot(x,y-.012)<.085)&(z>1.44)&(z<1.53)&~azul&~dura|((z>=1.53)&(ax<.14))|queixo; r=ss(1.505,1.575,z+np.clip(-y-.03,0,.08)*.95); alto=pesc&(z>1.455)
W[alto]=0; g=ss(1.455,1.50,z); W[alto,I['Head']]=r[alto]; W[alto,I['Neck']]=((1-r)*g)[alto]; W[alto,I['Spine2']]=((1-r)*(1-g))[alto]; print('LOG pescoço',alto.sum())
q=azul&(z>1.42)&(z<1.53)&(ax<.11); k=(W[q,I['Head']]+W[q,I['Neck']]*.75); W[q,I['Head']]=0; W[q,I['Neck']]*=.25; W[q,I['Spine2']]+=k
# --- cinto firme no quadril, e a coxa não puxa a cintura
tor=(ax<.24)&(z>1.0)&(z<1.19)&~aba; h=1-ss(1.09,1.18,z); so(tor,('Hips','Spine'),(h,1-h)); k=ss(1.0,1.05,z)
for n in('LeftUpLeg','RightUpLeg'): W[:,I['Hips']]+=W[:,I[n]]*k; W[:,I[n]]*=1-k
# --- luva dura no antebraço, bota dura na canela
q=(~azul)&(ax>.30)&(z>1.02)&(z<1.17); so(q,('LeftForeArm','RightForeArm'),((x>0)*1.,(x<0)*1.)); q=(z>.17)&(z<.385)&(~azul); so(q,('LeftLeg','RightLeg'),((x>0)*1.,(x<0)*1.))
# --- cada lado só no seu lado
for n,i in I.items():
    if n.startswith('Left') and 'Shoulder' not in n: W[x<-.004,i]=0
    if n.startswith('Right') and 'Shoulder' not in n: W[x>.004,i]=0
q=(ax<.197)&(z<1.17)&(z>.6)&(ax<.24); W[np.ix_(np.where(q)[0],BRA)]=0
vaz=W.sum(1)<1e-6; print('LOG sem peso',vaz.sum()); W[vaz,I['Spine2']]=1
# --- alisa (pouco nos dedos; peças soltas quase nada)
W/=W.sum(1)[:,None]+1e-12; grau=np.zeros(nv); np.add.at(grau,E.ravel(),1); dedo=W[:,[i for n,i in I.items() if n[-1] in '123' and 'Hand' in n]].sum(1)
kk=np.where(dedo>.02,.22,np.where(aba|dura,.3,.5))
for _ in range(4): a=np.zeros_like(W); np.add.at(a,E[:,0],W[E[:,1]]); np.add.at(a,E[:,1],W[E[:,0]]); W=W+(a/grau[:,None]-W)*kk[:,None]
q=np.where((z>1.44)&(z<1.57)&(np.hypot(x,y-.012)<.09))[0] # o pescoço torce mais macio
for _ in range(12): a=np.zeros_like(W); np.add.at(a,E[:,0],W[E[:,1]]); np.add.at(a,E[:,1],W[E[:,0]]); W[q]+=(a[q]/grau[q][:,None]-W[q])*.5
# --- só 4 ossos por ponto
c=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,c,1); v[v<.01]=0; v/=v.sum(1)[:,None]; W=np.zeros_like(W); np.put_along_axis(W,c,v,1)
np.savez(S+'/rig.npz',W=W,N=np.array(N),co=co,E=E,tri=tri,J=np.array(list(pos)),P=np.array([pai[n] or '' for n in pos]),H=np.array([pos[n] for n in pos]),cv=cv,azul=azul,solta=aba|omb,dura=dura); print('LOG ok')

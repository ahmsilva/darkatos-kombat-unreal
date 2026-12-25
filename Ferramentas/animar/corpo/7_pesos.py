# limpa os pesos: saia, cinto, gola, cabeça, mangas
# acerta os pesos: saiote, gola, cabeça, mãos; guarda rig.npz
import os,bpy,sys,numpy as np,heapq
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/rig0.blend'); o=bpy.data.objects['Body']; m=o.data; arm=bpy.data.objects['Armature']
Z=np.load(S+'/pesos0.npz'); W=Z['W']; N=list(Z['N']); co=Z['co']; rem=Z['rem']; I={n:i for i,n in enumerate(N)}; nv=len(co)
pos={b.name:np.array(b.head_local[:]) for b in arm.data.bones}; pai={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}
E=np.array([e.vertices[:] for e in m.edges]); viz=[[] for _ in range(nv)]
for a,b in E: d=np.linalg.norm(co[a]-co[b]); viz[a].append((b,d)); viz[b].append((a,d))
tri=np.array([p.vertices[:] for p in m.polygons]); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2)
C=np.load(S+'/bake/cor.npy').astype(np.float32); R=C.shape[0]; cv=np.zeros((nv,3)); cv[tri.ravel()]=C[np.clip((U[:,1]*R).astype(int),0,R-1),np.clip((U[:,0]*R).astype(int),0,R-1),:3]
def geo(src):
    D=np.full(nv,99.); D[src]=0; Q=[(0,int(s)) for s in src]
    while Q:
        d,a=heapq.heappop(Q)
        if d>D[a]: continue
        for b,w in viz[a]:
            if d+w<D[b]: D[b]=d+w; heapq.heappush(Q,(d+w,b))
    return D
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
# --- saiote: mais perto da barra do que da boca da calça, andando pela superfície
z,x,y=co[:,2],co[:,0],co[:,1]
barra=np.where((z<.56)&(y>.12)&(abs(x)<.2))[0]; boca=np.where((z>.33)&(z<.4))[0]; Db,Dc=geo(barra),geo(boca); sai=(Db<Dc)&(z>.48)&(z<1.04)&(abs(x)<.3)&~((abs(x)>.27))
bracos=W[:,[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]].sum(1)>.5; sai&=~bracos; print('LOG saiote',sai.sum(),co[sai].min(0).round(2),co[sai].max(0).round(2))
t=1-ss(.79,1.03,z); larg=np.where(y<0,.05,.10); e=ss(-larg,larg,x); w=np.zeros((nv,len(N))); w[:,I['LeftUpLeg']]=t*e; w[:,I['RightUpLeg']]=t*(1-e); w[:,I['Hips']]=1-t
cint=ss(1.0,1.09,z); w[:,I['Spine']]=cint*w[:,I['Hips']]; w[:,I['Hips']]*=1-cint
W[sai]=w[sai]
# cintura (corda e faixa) firme, sem puxar pelas pernas acima da corda
f=(z>1.0)&(z<1.2)&~bracos; k=ss(1.0,1.04,z)*f
for n in ('LeftUpLeg','RightUpLeg'): W[:,I['Hips']]+=W[:,I[n]]*k; W[:,I[n]]*=1-k
# --- gola branca: vai com o peito e o pescoço, nunca com a cabeça
branca=(cv.min(1)>.45)&(cv.max(1)-cv.min(1)<.16); gola=(z>1.42)&(z<1.60)&(abs(x)<.16)&branca
for _ in range(3): # tapa buraquinhos
    c=np.zeros(nv); n_=np.zeros(nv); np.add.at(c,E[:,0],gola[E[:,1]]); np.add.at(c,E[:,1],gola[E[:,0]]); np.add.at(n_,E.ravel(),1); gola=np.where(c/n_>.6,True,np.where(c/n_<.3,False,gola))
pes=ss(1.46,1.58,z)*.55; q=gola&(z>1.44); print('LOG gola',q.sum())
tira=W[:,I['Head']]+W[:,I['Neck']]; W[q]*=np.where(True,1,1); W[q,I['Head']]=0; W[q,I['Neck']]=0; s=W[q].sum(1)[:,None]; s[s<1e-6]=1
base=W[q]/s; vaz=W[q].sum(1)<1e-6; base[vaz]=0; base[vaz,I['Spine2']]=1; W[q]=base*(1-pes[q])[:,None]; W[q,I['Neck']]+=pes[q]
# cabeça dura do queixo para cima
q=(z>1.63)&(abs(x)<.14); W[q]=0; W[q,I['Head']]=1; pele=~gola&(z>1.545)&(z<=1.63)&(abs(x)<.1); r=ss(1.535,1.6,z+np.clip(-y-.03,0,.06)*.8)[pele]; W[pele]=0; W[pele,I['Head']]=r; W[pele,I['Neck']]=1-r
# --- pé e cada lado só no seu lado
for n,i in I.items():
    if n.startswith('Left') and 'Shoulder' not in n: W[x<-.005 if 'UpLeg' not in n else (x<-.12),i]=0
    if n.startswith('Right') and 'Shoulder' not in n: W[x>.005 if 'UpLeg' not in n else (x>.12),i]=0
BR_=[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]; q=(z<1.2)&(abs(x)<.18); k=W[q][:,BR_].sum(1); W[np.ix_(np.where(q)[0],BR_)]=0; W[q,I['Spine1']]+=k; print('LOG faixa solta do braço',(k>.01).sum())
# --- lado do tronco não sobe com o braço: quem está mais perto da cintura do que da barra da manga, pela superfície
cam=np.where((abs(z-1.13)<.012)&(abs(x)<.18)&branca)[0]; dm=np.array([.4,.06,-.9]); dm/=np.linalg.norm(dm); tb=np.zeros(nv); rb=np.zeros(nv)
for s in(1,-1): q=x*s>0; r_=np.stack([x*s,y,z],1)[q]-np.array([.172,.012,1.428]); a_=r_@dm; tb[q]=a_; rb[q]=np.linalg.norm(r_-a_[:,None]*dm,axis=1)
man=np.where((tb>.17)&(tb<.2)&(rb<.085)&(rb>.045))[0]; Dt,Dm=geo(cam),geo(man); tor=(Dt<Dm)&(z>1.05)&(z<1.42)&(abs(x)<.2); fk=1-ss(1.25,1.40,z)
BRq=[i for n,i in I.items() if ('Arm' in n or 'Hand' in n)]; q=np.where(tor)[0]; tir=W[np.ix_(q,BRq)]*fk[q][:,None]; W[np.ix_(q,BRq)]-=tir; W[q,I['Spine2']]+=tir.sum(1); print('LOG tronco',len(cam),len(man),len(q))
# --- braço escondido dentro da manga: afina para não furar o pano
q=(tb>-.03)&(tb<.2)&(rb<.047)&(z<1.44); enc=.32*(1-ss(.13,.19,tb))*ss(-.03,.03,tb)
for s in(1,-1):
    k=q&(x*s>0); b_=np.array([.172*s,.012,1.428]); d_=dm*np.array([s,1,1]); eixo=b_+tb[k][:,None]*d_; co[k]=co[k]+(eixo-co[k])*enc[k][:,None]
print('LOG braço escondido',q.sum())
# --- alisa (menos nos dedos)
W/=W.sum(1)[:,None]+1e-12
grau=np.zeros(nv); np.add.at(grau,E.ravel(),1)
dedo=W[:,[i for n,i in I.items() if n[-1] in '123' and 'Hand' in n]].sum(1)
def alisa(W,k,vezes):
    for _ in range(vezes):
        A=np.zeros_like(W); np.add.at(A,E[:,0],W[E[:,1]]); np.add.at(A,E[:,1],W[E[:,0]]); W=W+(A/grau[:,None]-W)*k[:,None]
    return W
kk=np.where(dedo>.02,.25,.5)*np.where(gola,.4,1); W=alisa(W,kk,4)
# --- só 4 ossos por ponto
c=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,c,1); v[v<.01]=0; v/=v.sum(1)[:,None]; W=np.zeros_like(W); np.put_along_axis(W,c,v,1)
np.savez(S+'/rig.npz',W=W,N=np.array(N),co=co,rem=rem,E=E,tri=tri,J=np.array(list(pos)),P=np.array([pai[n] or '' for n in pos]),H=np.array([pos[n] for n in pos]),cv=cv,gola=gola,sai=sai); print('LOG ok')

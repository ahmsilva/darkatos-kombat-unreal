# limpa os pesos: dedos, saia (a tira da frente, os lados e as costas), cabeça, colar, braceletes e caneleiras duros; guarda rig.npz
import bpy,sys,numpy as np,heapq
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/rig0.blend'); o=bpy.data.objects['Body']; m=o.data; arm=bpy.data.objects['Armature']
Z=np.load(S+'/pesos0.npz'); N=list(Z['N']); co=Z['co']; nv=len(co); EXTRA=['LeftOmbreira','RightOmbreira','LeftAba','RightAba','AbaFrente','AbaTras']; W=np.concatenate([Z['W'],np.zeros((nv,len(EXTRA)))],1); N+=EXTRA; I={n:i for i,n in enumerate(N)}
pos={b.name:np.array(b.head_local[:]) for b in arm.data.bones}; pai={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}
E=np.array([e.vertices[:] for e in m.edges]); viz=[[] for _ in range(nv)]
for a,b in E: d=np.linalg.norm(co[a]-co[b]); viz[a].append((b,d)); viz[b].append((a,d))
tri=np.array([p.vertices[:] for p in m.polygons]); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2); nor=np.empty(nv*3); m.vertices.foreach_get('normal',nor); nor=nor.reshape(-1,3)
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
W/=W.sum(1)[:,None]+1e-12
# --- o que é de quê, pela cor: pano vermelho, ouro (com as pedras azuis) e o resto
red=maioria((cv[:,1]<cv[:,0]*.5)&(cv[:,2]>cv[:,1]*1.05)&(z<1.15)&(ax<.38)); verde=maioria((cv[:,1]>cv[:,0]*1.2)&(cv[:,1]>cv[:,2]*1.3)&(z>1.40)); ouro=maioria((cv[:,2]<cv[:,1]*.62)&(cv[:,1]>cv[:,0]*.62)&~verde|(cv[:,2]>cv[:,0]*1.4)&(cv[:,2]>.15))
print('LOG vermelho',red.sum(),'ouro',ouro.sum(),'verde',verde.sum())
# --- dedos: do vão para a ponta, cada ponto é só do seu dedo (quem está mais perto da ponta dele andando pela pele)
d=np.array([.53,-.25,-.81]); d/=np.linalg.norm(d); C0=np.array([.504,-.0975,.935]); la=np.array([.0088,.079,-.0134]); la-=d*(la@d); la/=np.linalg.norm(la); pa=np.cross(d,la); pa*=-np.sign(pa[0])
PONTA={'Index':(.5470,-.1630,.8640),'Middle':(.5600,-.1210,.8480),'Ring':(.5585,-.0785,.8500),'Pinky':(.5490,-.0390,.8630)}; vao=lambda q:np.interp(((np.array(q)-C0)@la)*1000,VL,VT)
VAOS=[(.525,-.112,.924),(.525,-.0828,.910),(.525,-.052,.924)]; VL=[((np.array(q)-C0)@la)*1000 for q in VAOS]; VT=[((np.array(q)-C0)@d)*1000+4 for q in VAOS] # onde cada vão entre os dedos termina
for L,s in(('Left',1),('Right',-1)):
    r=(co*np.array([s,1,1])-C0)*1000; t_,l_=r@d,r@la; mao=(x*s>.415)&(z<1.005)&(z>.8); solto=mao&(t_>np.interp(l_,VL,VT))&(x*s>.488); DD=[]
    for k,p in PONTA.items(): i=np.argmin(((co*np.array([s,1,1])-np.array(p))**2).sum(1)+1e6*~mao); DD.append(geo([i],solto))
    DD=np.array(DD); dono=DD.argmin(0); tem=solto&(DD.min(0)<9); print('LOG dedos',L,[int((tem&(dono==q)).sum()) for q in range(4)],'soltos sem dono',int((solto&~tem).sum()))
    for q,k in enumerate(PONTA):
        meus=[I[f'{L}Hand{k}{j}'] for j in(1,2,3)]; v=tem&(dono==q); t=W[np.ix_(v,meus)]; r_=t.sum(1); t[r_<.02]=(1,0,0); W[v]=0; W[np.ix_(v,meus)]=t/t.sum(1)[:,None]
    pol=mao&(t_<24)&(l_<-34)&(x*s<.482)&(co[:,1]<-.126); meus=[I[f'{L}HandThumb{j}'] for j in(1,2,3)]; t=W[np.ix_(pol,meus)]; t[t.sum(1)<.02]=(0,0,1); W[pol]=0; W[np.ix_(pol,meus)]=t/t.sum(1)[:,None]; print('LOG polegar',pol.sum())
# --- tronco longe da axila não sobe com o braço
BRA=[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]; tor=np.where((ax<.23)&(z<1.34)&(z>.6)&(W[:,BRA].sum(1)<.6))[0]; f=1-ss(1.18,1.33,z[tor]); t=W[np.ix_(tor,BRA)]*f[:,None]; W[np.ix_(tor,BRA)]-=t; W[tor,I['Spine1']]+=t.sum(1)
q=(ax<.36)&(z<1.06)&(z>.5)&~((ax>.345)&(z>.94)); W[np.ix_(np.where(q)[0],BRA)]=0
# --- cintura: faixa e fivela firmes no quadril, e a coxa não puxa
cin=(ax<.25)&(z>.99)&(z<1.14); h=1-ss(1.08,1.17,z); so(cin,('Hips','Spine'),(h,1-h)); k=ss(1.0,1.05,z)
for n in('LeftUpLeg','RightUpLeg'): W[:,I['Hips']]+=W[:,I[n]]*k; W[:,I[n]]*=1-k
# --- a tira que pende na frente: o contorno dela visto de frente; a parte de trás do pano, sem cor certa, é de quem estiver mais perto pela superfície
esq=np.interp(z,(.52,.64,.75,.861,.92,.99,1.01),(-.215,-.210,-.192,-.168,-.119,-.060,-.02)); dir_=np.interp(z,(.52,.70,.891,.95,1.01),(.127,.106,.079,.048,.012))
dom=(x>esq-.012)&(x<dir_+.012)&(y<-.055)&(z<1.01)&(z>.50); A_=dom&red&(x>esq)&(x<dir_)&(nor[:,1]<.1); B_=dom&~red&(nor[:,1]<-.2)|dom&red&((x<esq-.006)|(x>dir_+.006)); Da=geo(np.where(A_)[0],dom); Db=geo(np.where(B_)[0],dom); tira=maioria(A_|dom&~B_&(Da<Db))
# atrás dela não há nada, só o vão: por isso ela não descola. Vai da perna direita, numa beira, à esquerda, na outra, e abre como cortina
w=1-ss(.86,1.03,z); e=np.clip((x-esq)/(dir_-esq),0,1); so(tira,('Hips','LeftUpLeg','RightUpLeg'),(1-w,w*e,w*(1-e))); print('LOG tira da frente',tira.sum(),co[tira].min(0).round(3),co[tira].max(0).round(3))
# --- o resto da saia: na frente vai com a coxa, que passa por baixo; para os lados e para trás pende cada vez mais solta
saia=red&(z<1.04)&(z>.54)&~tira&(ax<.36); az=np.degrees(np.arctan2(ax,-(y-.01))); coxa=np.interp(az,(0,60,100,150,180),(1,1,.65,.4,.35)); lado=1-ss(85,120,az); desce=1-ss(.86,1.03,z); e=ss(-.055,.055,x); LW=ss(-.02,.02,x)
so(saia,('Hips','LeftUpLeg','RightUpLeg','LeftAba','RightAba','AbaTras'),(1-desce,desce*coxa*e,desce*coxa*(1-e),desce*(1-coxa)*lado*LW,desce*(1-coxa)*lado*(1-LW),desce*(1-coxa)*(1-lado))); print('LOG saia',saia.sum(),co[saia].min(0).round(3),co[saia].max(0).round(3))
# --- a calça escondida debaixo da saia anda junto com ela, para não furar o pano; da barra para baixo volta a ser só da perna
from mathutils.kdtree import KDTree
qs=np.where(saia)[0]; kd=KDTree(len(qs)); [kd.insert(co[i],k) for k,i in enumerate(qs)]; kd.balance()
bins=np.clip((np.degrees(np.arctan2(x,-(y-.01)))+180)//15,0,23).astype(int); barra=np.array([co[qs][bins[qs]==b,2].min() if (bins[qs]==b).any() else 9. for b in range(24)]); esconde=~saia&~tira&~ouro&(z<1.0)&(z>.58)&(ax<.36); f=np.zeros(nv); novo=W.copy()
for i in np.where(esconde)[0]:
    L_=kd.find_n(co[i],4); p_=np.array([1/(d_+.004) for _,_,d_ in L_]); novo[i]=(W[qs[[k for _,k,_ in L_]]]*p_[:,None]).sum(0)/p_.sum(); f[i]=(1-ss(.05,.10,L_[0][2]))
f*=ss(0,.07,z-barra[bins])*esconde; W=W*(1-f)[:,None]+novo*f[:,None]; print('LOG calça debaixo da saia',int((f>.5).sum()))
# --- cabeça dura do queixo para cima; o pescoço passa aos poucos; o colar vai com o peito
colar=ouro&(z>1.37)&(z<1.53)&(np.hypot(x,y-.04)<.18)&(cv.max(1)>.1); queixo=(ax<.075)&(y<.0)&(z>1.483); colar&=~queixo
pesc=((np.hypot(x,y-.045)<.088)&(z>1.435)|(z>1.535)|queixo)&~colar&~verde; r=ss(1.470,1.540,z+np.clip(-y,0,.08)*.95); g=ss(1.430,1.480,z); so(pesc,('Head','Neck','Spine2'),(r,(1-r)*g,(1-r)*(1-g)))
baixo=.30*(1-ss(1.45,1.56,z)); so(verde,('Head','Neck'),(1-baixo,baixo)) # o cabelo é um bloco só com a cabeça; as mechas da nuca cedem um pouco
n_=.35*ss(1.42,1.50,z); so(colar,('Spine2','Neck'),(1-n_,n_)); print('LOG pescoço',pesc.sum(),'colar',colar.sum())
# --- bracelete duro no antebraço, caneleira dura na canela
q=(ouro&(z>.985)&(z<1.17)|(z>1.030)&(z<1.125))&(ax>.33)&~red; so(q,('LeftForeArm','RightForeArm'),((x>0)*1.,(x<0)*1.)); print('LOG bracelete',q.sum()); q=(z>.182)&(z<.392)&~((cv.min(1)>.35)); so(q,('LeftLeg','RightLeg'),((x>0)*1.,(x<0)*1.)); print('LOG caneleira',q.sum())
# --- cada lado só no seu lado
for n,i in I.items():
    if any(k in n for k in('Shoulder','UpLeg','Aba')): continue
    if n.startswith('Left'): W[x<-.004,i]=0
    if n.startswith('Right'): W[x>.004,i]=0
q=~saia; W[q&(x<-.02),I['LeftUpLeg']]=0; W[q&(x>.02),I['RightUpLeg']]=0
vaz=W.sum(1)<1e-6; print('LOG sem peso',vaz.sum()); W[vaz&(z>1.1),I['Spine2']]=1; W[vaz&(z<=1.1)&(x>0),I['LeftUpLeg']]=1; W[vaz&(z<=1.1)&(x<=0),I['RightUpLeg']]=1
# --- alisa (pouco nos dedos e na tira; peça dura não amolece)
W/=W.sum(1)[:,None]+1e-12; grau=np.zeros(nv); np.add.at(grau,E.ravel(),1); grau=np.maximum(grau,1); dedo=W[:,[i for n,i in I.items() if n[-1] in '123' and 'Hand' in n]].sum(1)
kk=np.where(dedo>.02,.22,np.where(colar,.15,.5))
for _ in range(4): a=np.zeros_like(W); np.add.at(a,E[:,0],W[E[:,1]]); np.add.at(a,E[:,1],W[E[:,0]]); W=W+(a/grau[:,None]-W)*kk[:,None]
q=np.where(((z>1.41)&(z<1.545)&(np.hypot(x,y-.045)<.105)&~colar&~verde)|(saia&(z>.6)))[0] # o pescoço torce mais macio, e a saia não faz degrau
for _ in range(12): a=np.zeros_like(W); np.add.at(a,E[:,0],W[E[:,1]]); np.add.at(a,E[:,1],W[E[:,0]]); W[q]+=(a[q]/grau[q][:,None]-W[q])*.5
# --- só 4 ossos por ponto
c=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,c,1); v[v<.01]=0; v/=v.sum(1)[:,None]; W=np.zeros_like(W); np.put_along_axis(W,c,v,1)
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); b_=bpy.data.objects['b']; v_=b_.data; n_=bpy.data.meshes.new('b'); n_.from_pydata(co.tolist(),[],tri.tolist()); n_.uv_layers.new(name='UV'); n_.uv_layers[0].data.foreach_set('uv',U.ravel()); [setattr(p,'use_smooth',True) for p in n_.polygons]; assert (np.array([p.vertices[:] for p in n_.polygons])==tri).all()
b_.data=n_; bpy.ops.wm.save_as_mainfile(filepath=S+'/baixauv.blend'); E=np.array([e.vertices[:] for e in n_.edges])
np.savez(S+'/rig.npz',W=W,N=np.array(N),co=co,E=E,tri=tri,J=np.array(list(pos)),P=np.array([pai[n] or '' for n in pos]),H=np.array([pos[n] for n in pos]),cv=cv); print('LOG ok')

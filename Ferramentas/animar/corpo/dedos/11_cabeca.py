# põe no Soberano a cabeça e o pescoço do Dedos de sempre, com o cabelo dos lados e o bigode grisalhos: é o mesmo homem, mais velho
# blender -b --factory-startup -P 11_cabeca.py -- corpo.glb SK_Dedos.glb saida.glb T_Rosto_Soberano.png    corpo.glb é o Soberano como sai de 9_junta.py, com a cabeça que veio no modelo
# O corte é um plano inclinado no meio do pescoço, onde só há pele nos dois. O pescoço de cima engorda ou afina até a grossura do de baixo, e perto da emenda pega dele a cor, a luz e os pesos.
# No .glb a cabeça é a segunda peça, com material próprio: o rosto usa a foto nova e o relevo do Dedos, sem perder detalhe numa folha só para tudo
import bpy,sys,json,struct,heapq,numpy as np
corpo,dedos,sai,foto=sys.argv[sys.argv.index('--')+1:]
Z0,INCL,DY=1.55,.30,-.030 # o plano: z = Z0 + INCL*y; DY: o Soberano leva a cabeça 3 cm mais à frente
def abre(p): b=open(p,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; return json.loads(b[20:20+n]),b[28+n:]
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def ler(M,i): G,B=M; a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(B,TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1).astype('<f4')
CAMPOS=('POSITION','NORMAL','TEXCOORD_0','TEXCOORD_1','TEXCOORD_2')
def pele(M):
    G=M[0]; assert len(G['meshes'][0]['primitives'])==1,'este corpo já teve a cabeça trocada: use o que sai de 9_junta.py'
    p=G['meshes'][0]['primitives'][0]; A=p['attributes']; d={k:ler(M,A[k]).astype(float) for k in CAMPOS}; d['POSITION'],d['NORMAL']=vira(d['POSITION']),vira(d['NORMAL'])
    nomes=[G['nodes'][i]['name'] for i in G['skins'][0]['joints']]; J,W=ler(M,A['JOINTS_0']),ler(M,A['WEIGHTS_0']); w=np.zeros((len(J),len(nomes))); np.add.at(w,(np.arange(len(J))[:,None],J),W); return d,w,nomes,ler(M,p['indices']).reshape(-1,3).astype(int)
S,D=abre(corpo),abre(dedos); s,sw,sn,sI=pele(S); d,dw,dn,dI=pele(D); assert set(sn)==set(dn); dw=dw[:,[dn.index(n) for n in sn]]
rosto=d['POSITION'].copy(); d['POSITION'][:,1]+=DY; alto=lambda P:(P[:,2]-Z0-INCL*P[:,1])/np.hypot(1,INCL)
def imagem(M,k): # a foto de número k do .glb, em 0..1
    G,B=M; v=G['bufferViews'][G['images'][k]['bufferView']]; im=bpy.data.images.new('x',1,1); im.pack(data=B[v['byteOffset']:v['byteOffset']+v['byteLength']],data_len=v['byteLength']); im.source='FILE'; im.colorspace_settings.name='Non-Color'; L,A=im.size; q=np.empty(L*A*4,np.float32); im.pixels.foreach_get(q); bpy.data.images.remove(im); return q.reshape(A,L,4)[::-1,:,:3].copy() # linha 0 em cima, como o v do .glb
def amostra(F,uv): R=F.shape[0]; q=np.clip((uv*R).astype(int),0,R-1); return F[q[:,1],q[:,0]]
def no_pescoco(P,h,I): q=P[I]; return (abs(q[...,0]).max(1)<.14)&(abs(q[...,1]).max(1)<.15)&(q[...,2].min(1)>1.4)
def beira(a,w,I): # os pontos em que as arestas furam o plano, com tudo o que eles carregam
    P=a['POSITION']; h=alto(P); T=I[no_pescoco(P,h,I)]; T=T[(h[T].min(1)<0)&(h[T].max(1)>=0)]; r={k:[] for k in(*CAMPOS,'w')}
    for x,y in((0,1),(1,2),(2,0)):
        i,j=T[:,x],T[:,y]; m=(h[i]<0)!=(h[j]<0); i,j=i[m],j[m]; t=(h[i]/(h[i]-h[j]))[:,None]
        for k in CAMPOS: r[k].append(a[k][i]*(1-t)+a[k][j]*t)
        r['w'].append(w[i]*(1-t)+w[j]*t)
    return {k:np.concatenate(v) for k,v in r.items()}
def refina(a,w,I,ate): # parte ao meio as arestas compridas perto do plano: com faces grandes a emenda corta caminho nas quinas do pescoço
    for _ in range(3):
        P=a['POSITION']; h=alto(P); z=(abs(h[I]).min(1)<.009)&(abs(P[I][...,0]).max(1)<.14)&(P[I][...,2].min(1)>1.4); E=np.sort(np.concatenate([I[z][:,[0,1]],I[z][:,[1,2]],I[z][:,[2,0]]]),1); E=np.unique(E,axis=0); E=E[np.linalg.norm(P[E[:,0]]-P[E[:,1]],axis=1)>ate]
        # a mesma aresta aparece duas vezes nas costuras da foto: as duas têm de partir, e o tamanho igual garante isso só se as duas faces estiverem na zona
        ch=lambda x:tuple(np.round(P[x],6)); geo={tuple(sorted((ch(i),ch(j)))) for i,j in E}; meio={}; novos=[]; saida=[]; n=len(P)
        perto=(abs(h[I]).min(1)<.03)&(abs(P[I][...,0]).max(1)<.17)&(P[I][...,2].min(1)>1.35)
        def m_(i,j):
            k=(min(i,j),max(i,j))
            if k not in meio: meio[k]=n+len(novos); novos.append(k)
            return meio[k]
        for i,j,k in I[perto]:
            c=[tuple(sorted((ch(x),ch(y)))) in geo for x,y in((i,j),(j,k),(k,i))]
            while sum(c) in(1,2) and not c[0] or(sum(c)==2 and not c[1]): i,j,k=j,k,i; c=c[1:]+c[:1]
            if not any(c): saida.append((i,j,k)); continue
            p=m_(i,j)
            if sum(c)==1: saida+=[(i,p,k),(p,j,k)]; continue
            q=m_(j,k)
            if sum(c)==2: saida+=[(p,j,q),(i,p,q),(i,q,k)]; continue
            r=m_(k,i); saida+=[(i,p,r),(p,j,q),(r,q,k),(p,q,r)]
        if not novos: break
        N_=np.array(novos); a={k:np.concatenate([v,(v[N_[:,0]]+v[N_[:,1]])/2]) for k,v in a.items()}; w=np.concatenate([w,(w[N_[:,0]]+w[N_[:,1]])/2]); I=np.concatenate([I[~perto],np.array(saida,int)])
    return a,w,I
d['rosto']=rosto; d,dw,dI=refina(d,dw,dI,.0022); rosto=d.pop('rosto')
bs,bd=beira(s,sw,sI),beira(d,dw,dI); C=np.array([0,(bs['POSITION'][:,1].min()+bs['POSITION'][:,1].max())/2]); GR=np.arange(0,360,3.)
polar=lambda P:(np.degrees(np.arctan2(P[:,0]-C[0],-(P[:,1]-C[1])))%360,np.hypot(P[:,0]-C[0],P[:,1]-C[1]))
def volta_inteira(b,v,largo): # v em cada direção em volta do pescoço, alisado
    a,_=polar(b['POSITION']); dif=abs((a[None]-GR[:,None]+180)%360-180); k=np.exp(-(dif/largo)**2)+1e-9; return k@v/k.sum(1)[:,None]
def em(tab,a): x=a/3.; i=np.floor(x).astype(int); f=(x-i)[:,None]; return tab[i%len(GR)]*(1-f)+tab[(i+1)%len(GR)]*f
def contorno(b): # o raio exato em cada meio grau
    a,r=polar(b['POSITION']); o=np.argsort(a); return np.interp(FINO,np.concatenate([a[o]-360,a[o],a[o]+360]),np.concatenate([r[o]]*3))
FINO=np.arange(0,360,.5); exato=contorno(bs)-contorno(bd); exato=np.max([np.roll(exato,x) for x in(-3,-2,-1,0,1,2,3)],0); raio=lambda b:volta_inteira(b,polar(b['POSITION'])[1][:,None],4); dif=raio(bs)-raio(bd); print('LOG emenda: diferença de grossura, em mm',(dif.min()*1000).round(1),(dif.max()*1000).round(1))
# ---- quanto cada ponto da cabeça está longe da emenda, andando pela pele
P=d['POSITION']; h=alto(P); _,ig=np.unique(np.round(P,6),axis=0,return_inverse=True); ig=ig.ravel(); ng=ig.max()+1; Pg=np.zeros((ng,3)); Pg[ig]=P; fica=(h[dI].max(1)>-.007)&(P[dI][...,2].min(1)>1.44)&(abs(P[dI][...,0]).max(1)<.16)
T=dI[fica]; viz=[set() for _ in range(ng)]
for a,b,c in ig[T]: viz[a]|={b,c}; viz[b]|={a,c}; viz[c]|={a,b}
G_=np.full(ng,9.); hg=alto(Pg); usa=np.unique(ig[T]); q=[]
for v in usa:
    if abs(hg[v])<.006 and abs(Pg[v,0])<.14: G_[v]=max(hg[v],0); q.append((G_[v],int(v)))
heapq.heapify(q)
while q:
    x,v=heapq.heappop(q)
    if x>G_[v]: continue
    for u in viz[v]:
        n=x+np.linalg.norm(Pg[u]-Pg[v])
        if n<G_[u]: G_[u]=n; heapq.heappush(q,(n,int(u)))
# só o que está ligado à cabeça: ombros e gola que passam do plano ficam de fora
pai=np.arange(ng)
def r_(x):
    while pai[x]!=x: pai[x]=pai[pai[x]]; x=pai[x]
    return x
for a,b,c in ig[T]: pai[r_(a)]=r_(b); pai[r_(b)]=r_(c)
topo=r_(ig[T[np.argmax(P[T][...,2].max(1))]][0]); raiz=np.array([r_(x) for x in ig[T[:,0]]]); olhos=np.unique(raiz[(P[T][...,2].mean(1)>1.56)]); T=T[np.isin(raiz,np.append(olhos,topo))]
g=np.where(h<0,0,G_[ig]); ang,rr=polar(P); perto=1-ss(0,.050,g)
# ---- o pescoço de cima encontra o de baixo
novo=P.copy(); certo=1-ss(0,.012,g); largo=em(dif,ang)[:,0]; f=((largo+(np.interp(ang,np.append(FINO,360),np.append(exato,exato[0]))-largo)*certo)*perto-.0012*ss(.0005,.005,-h))/np.maximum(rr,.02); novo[:,:2]+=(P[:,:2]-C)*f[:,None]; d['POSITION']=novo
k=(1-ss(0,.030,g))[:,None]; n=d['NORMAL']*(1-k)+em(volta_inteira(bs,bs['NORMAL'],5),ang)*k; d['NORMAL']=n/np.linalg.norm(n,axis=1)[:,None]
k=(1-ss(.002,.045,g))[:,None]; dw=dw*(1-k)+em(volta_inteira(bs,bs['w'],6),ang)*k
# ---- o corpo, cortado rente ao plano
hs=alto(s['POSITION']); Q=s['POSITION'][sI]; zona=no_pescoco(s['POSITION'],hs,sI)|((Q[...,2].min(1)>1.5)&(abs(Q[...,0]).max(1)<.14)); acima=zona&(hs[sI].min(1)>=0); fura=zona&(hs[sI].min(1)<0)&(hs[sI].max(1)>=0)
acima|=Q[...,2].min(1)>1.57; nov={k:[s[k]] for k in CAMPOS}; nw=[sw]; tot=len(sw); mais=[]
for t in sI[fura]:
    pol=[]
    for i,j in zip(t,np.roll(t,-1)):
        if hs[i]<0: pol.append(int(i))
        if (hs[i]<0)!=(hs[j]<0):
            u=hs[i]/(hs[i]-hs[j])
            for c in CAMPOS: nov[c].append((s[c][i]*(1-u)+s[c][j]*u)[None])
            nw.append((sw[i]*(1-u)+sw[j]*u)[None]); pol.append(tot); tot+=1
    mais+=[(pol[0],pol[x],pol[x+1]) for x in range(1,len(pol)-1)]
s={k:np.concatenate(v) for k,v in nov.items()}; sw=np.concatenate(nw); sI=np.concatenate([sI[~acima&~fura],np.array(mais,int)]); s['TEXCOORD_2']*=0 # no corpo não há mais rosto para esquentar
# o que ficou solto (pontas da barba e do cabelo que passavam por baixo do plano)
_,js=np.unique(np.round(s['POSITION'],6),axis=0,return_inverse=True); js=js.ravel(); pai=np.arange(js.max()+1)
for a,b,c in js[sI]: pai[r_(a)]=r_(b); pai[r_(b)]=r_(c)
raiz=np.array([r_(x) for x in js[sI[:,0]]]); ids,cont=np.unique(raiz,return_counts=True); solto=ids[(cont<400)&np.array([s['POSITION'][sI[raiz==i]][...,2].min()>1.44 for i in ids])]; sI=sI[~np.isin(raiz,solto)]; print('LOG corpo',len(sI),'faces, cabeça',len(T),'pedaços soltos tirados',len(solto))
# ---- a foto do rosto
F=imagem(D,0); N=F.shape[0]; Fs=imagem(S,0); lum=lambda c:c@np.array([.3,.59,.11],np.float32); base=F.copy()
cs,cd=volta_inteira(bs,amostra(Fs,bs['TEXCOORD_0']),14),volta_inteira(bd,amostra(F,bd['TEXCOORD_0']),14); ganho=np.clip(cs/np.maximum(cd,.02),.6,1.6); print('LOG pele de baixo',cs.mean(0).round(3),'de cima',cd.mean(0).round(3))
L=lum(F); med=L.copy() # brilho em volta: separa o fio claro do fio escuro
for ax in(0,1):
    c=np.cumsum(np.pad(med,[(13,12) if x==ax else (0,0) for x in(0,1)],mode='edge'),ax); med=(np.take(c,range(25,25+N),ax,mode='clip')-np.take(c,range(0,N),ax))/25
fio=np.clip(L/np.maximum(med,.02),.4,1.9); rng=np.random.default_rng(5); U=d['TEXCOORD_0']*N; cinza=np.zeros((N,N),np.float32); mecha=np.ones((N,N),np.float32); GRAO=rng.random((256,256)).astype(np.float32); cor_=np.ones((N,N,3),np.float32)
def fios(a,b): # riscos compridos: a atravessa o fio, b corre com ele
    i,j=np.floor(a).astype(int),np.floor(b).astype(int); x,y=a-i,b-j; x,y=x*x*(3-2*x),y*y*(3-2*y); q=lambda m,n:GRAO[(i+m)%256,(j+n+(i+m)*7)%256]; return (q(0,0)*(1-x)+q(1,0)*x)*(1-y)+(q(0,1)*(1-x)+q(1,1)*x)*y
for t in T:
    u=U[t]; lo=np.maximum(np.floor(u.min(0)-3),0).astype(int); hi=np.minimum(np.ceil(u.max(0)+3),N).astype(int); A=np.array([[u[0,0]-u[2,0],u[1,0]-u[2,0]],[u[0,1]-u[2,1],u[1,1]-u[2,1]]]); det=A[0,0]*A[1,1]-A[0,1]*A[1,0]
    if abs(det)<1e-6 or (hi<=lo).any(): continue
    pt=rosto[t]; mb=pt[:,1].min()<-.05 and abs(pt[:,0]).max()<.06 and pt[:,2].min()>1.545 and pt[:,2].max()<1.612; ml=abs(pt[:,0]).max()>.040 and pt[:,2].max()>1.575; mp=g[t].min()<.06
    if not(mb or ml or mp): continue
    Y,X=np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]; a=X+.5-u[2,0]; b=Y+.5-u[2,1]; w0=(A[1,1]*a-A[0,1]*b)/det; w1=(A[0,0]*b-A[1,0]*a)/det; w=np.stack([w0,w1,1-w0-w1],-1); dentro=w.min(-1)>-3/np.sqrt(abs(det))
    if not dentro.any(): continue
    sl=(slice(lo[1],hi[1]),slice(lo[0],hi[0])); w=np.clip(w,0,1); w/=w.sum(-1,keepdims=True); p=w@pt
    if mp: gg=w@g[t]; e=dentro&(gg<.06); a_=(w@np.where(ang[t]-ang[t].min()>180,ang[t]-360,ang[t]))%360; f_=(1-ss(.004,.06,gg))[...,None]; z=1+(em(ganho,a_.ravel()).reshape(*a_.shape,3)-1)*f_; cor_[sl][e]=z[e]
    if mb or ml:
        x,y,z=abs(p[...,0]),p[...,1],p[...,2]; m=np.zeros(x.shape); v=np.ones(x.shape)
        if ml: # têmporas, costeletas e em volta das orelhas; em cima e atrás continua castanho, e a passagem é de fio em fio
            a=(z+.35*y)*900; v=.6*fios(a,y*70)+.4*fios(a*2.3+9,y*150); r=(v-.5)*1.5; m=ss(.048,.064,x)*(1-ss(1.672,1.732,z+.016*r))*(1-ss(.022,.100,y+.030*r))*ss(1.605,1.614,z+.8*np.maximum(y-.034,0)*(y>.034))
        if mb: a=(z+.45*x)*1500; v=.6*fios(a,x*160+p[...,0]*0)+.4*fios(a*2.1+5,x*260); m=np.maximum(m,(1-ss(.012,.017,abs(z-(1.5845-6*x*x))))*(1-ss(.043,.050,x)))
        e=dentro&(m>cinza[sl]); cinza[sl][e]=m[e]; mecha[sl][e]=v[e]
def alisa(q,r):
    for ax in(0,1): c=np.cumsum(np.pad(q,[(r+1,r) if x==ax else (0,0) for x in(0,1)],mode='edge'),ax); q=(np.take(c,range(2*r+1,2*r+1+N),ax,mode='clip')-np.take(c,range(0,N),ax))/(2*r+1)
    return q
pelo=1-ss(.27,.37,alisa(L,3)) # só o que é pelo: pele, lábio e barba rala são mais claros
k=(cinza*pelo*ss(.10,.62,cinza*.75+mecha*.5-.12))[...,None]; prata=np.clip(((.27+.22*fio)*(.58+.85*mecha))[...,None]*np.array([1.,.985,.96],np.float32),0,.80); F=np.clip((F*(1-k)+prata*k)*cor_,0,1); print('LOG grisalho em',round(float((k>.5).mean()*100),2),'% da foto')
im=bpy.data.images.new('T',N,N,alpha=False); im.colorspace_settings.name='Non-Color'; q=np.ones((N,N,4),np.float32); q[...,:3]=F[::-1]; im.pixels.foreach_set(q.ravel()); im.filepath_raw=foto; im.file_format='PNG'; im.save()
# ---- grava: os dados antigos ficam como estão, a pele nova entra no fim
G,B=S; B=bytearray(B)
def poe(a,tipo,comp=5126,alvo=None,mm=False):
    B.extend(b'\0'*(-len(B)%4)); G['bufferViews'].append({'buffer':0,'byteOffset':len(B),'byteLength':a.nbytes,**({'target':alvo} if alvo else {})}); B.extend(a.tobytes()); G['accessors'].append({'bufferView':len(G['bufferViews'])-1,'componentType':comp,'count':len(a),'type':tipo,**({'min':np.atleast_1d(a.min(0)).tolist(),'max':np.atleast_1d(a.max(0)).tolist()} if mm else {})}); return len(G['accessors'])-1
def peca(a,w,I,mat):
    us,inv=np.unique(I,return_inverse=True); o=np.argsort(-w[us],axis=1)[:,:4]; pw=np.take_along_axis(w[us],o,1); pw[pw<.004]=0; pw=(pw/pw.sum(1)[:,None]).astype('<f4'); jj=o.astype('<u2'); jj[pw==0]=0; A={}
    for c in CAMPOS: v=a[c][us]; v=volta(v) if c in CAMPOS[:2] else v.astype('<f4'); A[c]=poe(v,'VEC3' if c in CAMPOS[:2] else 'VEC2',alvo=34962,mm=c=='POSITION')
    A['JOINTS_0']=poe(jj,'VEC4',5123,34962); A['WEIGHTS_0']=poe(pw,'VEC4',alvo=34962); return {'attributes':A,'mode':4,'material':mat,'indices':poe(inv.ravel().astype('<u4'),'SCALAR',5125,34963)}
G['materials'][0]['name']='M_Soberano'; G['materials'].append({'name':'M_Rosto_Soberano','pbrMetallicRoughness':{'baseColorFactor':[.7,.5,.4,1],'metallicFactor':0,'roughnessFactor':.6}})
G['meshes'][0]['primitives']=[peca(s,sw,sI,0),peca(d,dw,T,1)]
# os olhos mudam de lugar: é deles que sai a visão de calor
no={x['name']:i for i,x in enumerate(G['nodes'])}; dono={x['name']:x for x in D[0]['nodes']}; paiN={c:i for i,x in enumerate(G['nodes']) for c in x.get('children',[])}
def lugar(i): x=np.array(G['nodes'][i].get('translation',(0,0,0)),float); return x+lugar(paiN[i]) if i in paiN else x
paiD={c:i for i,x in enumerate(D[0]['nodes']) for c in x.get('children',[])}; idD={x['name']:i for i,x in enumerate(D[0]['nodes'])}
def lugarD(i): x=np.array(D[0]['nodes'][i].get('translation',(0,0,0)),float); return x+lugarD(paiD[i]) if i in paiD else x
ibm=ler(S,G['skins'][0]['inverseBindMatrices']).copy()
for n in('LeftEye','RightEye'):
    i=no[n]; k=G['skins'][0]['joints'].index(i); assert np.allclose(ibm[k].reshape(4,4)[3,:3],-lugar(i),atol=1e-4),n; q=lugarD(idD[n])+np.array([0,0,-DY]); G['nodes'][i]['translation']=list(map(float,q-lugar(paiN[i]))); ibm[k].reshape(4,4)[3,:3]=-q
G['skins'][0]['inverseBindMatrices']=poe(ibm.astype('<f4'),'MAT4')
# joga fora o que ninguém mais usa
usados=sorted({a for p in G['meshes'][0]['primitives'] for a in(*p['attributes'].values(),p['indices'])}|{x for a in G['animations'] for y in a['samplers'] for x in(y['input'],y['output'])}|{G['skins'][0]['inverseBindMatrices']}); na={a:i for i,a in enumerate(usados)}
for p in G['meshes'][0]['primitives']: p['attributes']={k:na[v] for k,v in p['attributes'].items()}; p['indices']=na[p['indices']]
for a in G['animations']:
    for y in a['samplers']: y['input'],y['output']=na[y['input']],na[y['output']]
G['skins'][0]['inverseBindMatrices']=na[G['skins'][0]['inverseBindMatrices']]; G['accessors']=[G['accessors'][a] for a in usados]; bv=sorted({a['bufferView'] for a in G['accessors']}|{i['bufferView'] for i in G['images']}); nb={b:i for i,b in enumerate(bv)}; fora=bytearray(); vs=[]
for b in bv: v=dict(G['bufferViews'][b]); o=v.get('byteOffset',0); fora.extend(b'\0'*(-len(fora)%4)); v['byteOffset'],z=len(fora),B[o:o+v['byteLength']]; fora.extend(z); vs.append(v)
for a in(*G['accessors'],*G['images']): a['bufferView']=nb[a['bufferView']]
fora.extend(b'\0'*(-len(fora)%4)); G['bufferViews']=vs; G['buffers']=[{'byteLength':len(fora)}]; t=json.dumps(G,separators=(',',':')).encode(); t+=b' '*(-len(t)%4); open(sai,'wb').write(b'glTF'+struct.pack('<II',2,28+len(t)+len(fora))+struct.pack('<I',len(t))+b'JSON'+t+struct.pack('<I',len(fora))+b'BIN\0'+fora); print('LOG gravado',len(fora)>>20,'MB')

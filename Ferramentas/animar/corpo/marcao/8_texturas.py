# fecha as texturas: preenche o que o raio não achou, limpa os vãos dos dedos e junta sombra, aspereza e metal
import bpy,sys,numpy as np
S=sys.argv[-1]; P=S+'/bake/'
def imagem(p,nome):
    p=np.clip(p,0,1); A,L=p.shape[:2]; im=bpy.data.images.new(nome,L,A,alpha=False); im.colorspace_settings.name='Non-Color'; q=np.ones((A,L,4),np.float32); q[...,:3]=p; im.pixels.foreach_set(q.ravel()); im.filepath_raw=P+nome+'.png'; im.file_format='PNG'; im.save(); bpy.data.images.remove(im)
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); m=bpy.data.objects['b'].data; Z=np.load(S+'/rig.npz'); co,E,tri,cv=Z['co'],Z['E'],Z['tri'],Z['cv']; nv=len(co)
U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,3,2)
K={k:np.load(P+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}
for k,v in K.items(): print('LOG',k,v.shape,'média',v[v[...,3]>.5][:,:3].mean(0).round(3))
q=K['rm'][K['rm'][...,3]>.5]; print('LOG metal',np.percentile(q[:,2],[5,50,90,99]).round(2),'aspereza',np.percentile(q[:,1],[5,50,95]).round(2))
# riscos escuros entre os dedos (raio que pegou o vão): fica a cor da pele em volta
rng=np.random.default_rng(1); mh=(abs(co[:,0])>.40)&(co[:,2]<.94); cs=cv.copy(); cs[mh&(cv.max(1)<.6*np.median(cv[mh].max(1)))]=np.median(cv[mh],0); eh=E[mh[E].all(1)]; gh=np.zeros(nv); np.add.at(gh,eh.ravel(),1)
for _ in range(8): a=np.zeros_like(cs); np.add.at(a,eh[:,0],cs[eh[:,1]]); np.add.at(a,eh[:,1],cs[eh[:,0]]); v_=mh&(gh>0); cs[v_]=.5*cs[v_]+.5*a[v_]/gh[v_,None]
R=K['cor'].shape[0]; tot=0; fs=np.where(mh[tri].all(1))[0]; cen=co[tri].mean(1)
for f in fs:
    t=U[f]*R; x0,y0=np.floor(t.min(0)-3).astype(int); x1,y1=np.ceil(t.max(0)+3).astype(int); q=K['cor'][max(y0,0):y1,max(x0,0):x1]; lim=cs[tri[f]].mean(0); e=(q[...,:3].max(-1)<(.8 if cen[f,2]<.935 and abs(cen[f,0])>.44 else .62)*lim.max())&(q[...,3]>.5)
    if e.any(): q[e,:3]=lim+rng.normal(0,.006,(e.sum(),1)); tot+=e.sum()
r_=K['ao'].shape[0]
for f in fs: # nem a sombra assada escurece o vão: com a mão aberta ele fica à luz
    if cen[f,2]<.935 and abs(cen[f,0])>.44: t=U[f]*r_; x0,y0=np.floor(t.min(0)-2).astype(int); x1,y1=np.ceil(t.max(0)+2).astype(int); q=K['ao'][max(y0,0):y1,max(x0,0):x1]; q[...,:3]=np.maximum(q[...,:3],.7)
print('LOG riscos nos dedos',tot,'de',len(fs),'faces')
# forro: o que só aparece quando o corpo estica (dentro da cava, com o braço no alto, e debaixo das abas) vira malha azul, lisa
N=list(Z['N']); W=Z['W']; H=dict(zip(Z['J'],Z['H'])); x,y,z=co.T; ax=abs(x); azul,solta,dura=Z['azul'],Z['solta'],Z['dura']
def estica(eixo,g): # quanto cada aresta cresce com o braço girado no ombro
    a=np.radians(g); e=np.array(eixo,float); K_=np.array([[0,-e[2],e[1]],[e[2],0,-e[0]],[-e[1],e[0],0]]); R_=np.eye(3)+np.sin(a)*K_+(1-np.cos(a))*K_@K_; p=np.zeros_like(co)
    for s,L in((1,'Left'),(-1,'Right')):
        M_=np.diag([s,1,1.]); r_=M_@R_@M_; c=H[L+'Arm']; b=W[:,[i for i,n in enumerate(N) if n.startswith(L) and ('Arm' in n or 'Hand' in n)]].sum(1); l=x*s>0; q=co+b[:,None]*((co-c)@r_.T+c-co); p[l]=q[l]
    return np.linalg.norm(p[E[:,0]]-p[E[:,1]],axis=1)/(np.linalg.norm(co[E[:,0]]-co[E[:,1]],axis=1)+1e-9)
cresce=np.maximum(estica((0,-1,0),110),estica((1,0,0),-110)); mx=np.zeros(nv); np.maximum.at(mx,E[:,0],cresce); np.maximum.at(mx,E[:,1],cresce)
cava=(ax>.10)&(ax<.26)&(z>1.17)&(z<1.44)&(mx>1.4)&~solta; quadril=(z>.80)&(z<1.085)&(ax<.25)&~solta&(cv[:,2]-cv[:,0]<.12); forro=(cava|quadril)&~solta; print('LOG forro',cava.sum(),quadril.sum())
seguro=azul&(ax>.2)&(z>1.2)&(z<1.35); tom=np.median(cv[seguro],0); asp=.72; print('LOG azul',tom.round(3)); fm=forro.astype(float); FT=np.where(forro[tri].any(1))[0]
def pinta(img,valor,ruido):
    R=img.shape[0]
    for f in FT:
        t=U[f]*R; x0,y0=np.maximum(np.floor(t.min(0)-3).astype(int),0); x1,y1=np.ceil(t.max(0)+3).astype(int); xs,ys=np.meshgrid(np.arange(x0,min(x1,R)),np.arange(y0,min(y1,R))); px,py=xs+.5,ys+.5
        d=(t[1,0]-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(t[1,1]-t[0,1])
        if abs(d)<1e-9: continue
        w1=((px-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(py-t[0,1]))/d; w2=((t[1,0]-t[0,0])*(py-t[0,1])-(px-t[0,0])*(t[1,1]-t[0,1]))/d; w0=1-w1-w2; ok=(w0>-.03)&(w1>-.03)&(w2>-.03)
        if not ok.any(): continue
        k=np.clip(np.stack([w0,w1,w2],-1)[ok]@fm[tri[f]]*2,0,1)[:,None]; img[ys[ok],xs[ok],:3]=img[ys[ok],xs[ok],:3]*(1-k)+(np.array(valor)+rng.normal(0,ruido,(ok.sum(),1)))*k; img[ys[ok],xs[ok],3]=1
pinta(K['cor'],tom,.005); pinta(K['nor'],(.5,.5,1.),0); pinta(K['rm'],(0,asp,0),0); pinta(K['ao'],(.8,.8,.8),0)
def enche(p):
    a=p[...,3]>.5; c=p[...,:3]*a[...,None]
    for _ in range(24):
        if a.all(): break
        s=np.zeros_like(c); n=np.zeros(a.shape,np.float32)
        for d,ax in((1,0),(-1,0),(1,1),(-1,1)): s+=np.roll(c,d,ax); n+=np.roll(a,d,ax)
        q=(~a)&(n>0); c[q]=s[q]/n[q][:,None]; a|=q
    if not a.all(): c[~a]=c[a].mean(0)
    return c
cor=enche(K['cor']); nor=enche(K['nor']); rm=enche(K['rm']); ao=enche(K['ao'])
imagem(cor,'T_Marcao_Cor'); imagem(nor,'T_Marcao_Normal'); imagem(np.dstack([.25+.75*ao[...,0],np.clip(rm[...,1],.32,1),rm[...,2]*0]),'T_Marcao_ORM'); print('LOG fim')

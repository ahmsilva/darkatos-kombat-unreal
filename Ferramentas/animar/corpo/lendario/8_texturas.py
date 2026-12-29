# fecha as texturas: preenche o que o raio não achou, limpa os vãos dos dedos e junta sombra, aspereza e metal (só o ouro brilha como metal)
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
R=K['cor'].shape[0]; tot=0; fs=np.where(mh[tri].all(1))[0]
for f in fs:
    t=U[f]*R; x0,y0=np.floor(t.min(0)-3).astype(int); x1,y1=np.ceil(t.max(0)+3).astype(int); q=K['cor'][max(y0,0):y1,max(x0,0):x1]; lim=cs[tri[f]].mean(0); e=(q[...,:3].max(-1)<.62*lim.max())&(q[...,3]>.5)
    if e.any(): q[e,:3]=lim+rng.normal(0,.006,(e.sum(),1)); tot+=e.sum()
print('LOG riscos nos dedos',tot,'de',len(fs),'faces')
# onde estavam os óculos a foto tem o reflexo da lente, a haste e a sombra dela: a cor vem da pele em volta, e o relevo e o brilho ficam lisos
x,y,z=co.T; verde=(cv[:,1]>cv[:,0]*1.12)&(z>1.40); lente=~verde&(z>1.562)&(z<1.6135)&(y<-.012)&(abs(x)<.066)|~verde&(z>1.580)&(z<1.614)&(y<.050)&(abs(x)>.052)&(abs(x)<.085)&~((y>.018)&(z<1.586)); narina=~verde&(abs(x)<.020)&(z>1.547)&(z<1.570)&(y<-.040)
boa=~verde&(z>1.50)&(z<1.66)&(y<.055)&~lente&~narina&(cv@np.array([.3,.59,.11])>.42)&(cv[:,0]-cv[:,2]>.13); ruim=lente|narina; cs=cv.copy(); cs[ruim]=np.median(cv[boa],0); viz=E[(ruim[E]).any(1)&(~verde[E]).all(1)]
for _ in range(600): a=np.zeros_like(cs); g=np.zeros(nv); q=boa|ruim; e=viz[q[viz].all(1)] if _==0 else e; np.add.at(a,e[:,0],cs[e[:,1]]); np.add.at(a,e[:,1],cs[e[:,0]]); np.add.at(g,e.ravel(),1); v_=ruim&(g>0); cs[v_]=a[v_]/g[v_,None]
RR=K['rm'].shape[0]; n_=0
for f in np.where(ruim[tri].any(1)&~verde[tri].any(1))[0]:
    for k,RS in(('cor',R),('nor',K['nor'].shape[0]),('rm',RR)):
        t=U[f]*RS; x0,y0=np.maximum(np.floor(t.min(0)-1).astype(int),0); x1,y1=np.ceil(t.max(0)+1).astype(int); det=(t[0,0]-t[2,0])*(t[1,1]-t[2,1])-(t[1,0]-t[2,0])*(t[0,1]-t[2,1])
        if abs(det)<1e-9: continue
        xx,yy=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5); a=((t[1,1]-t[2,1])*(xx-t[2,0])+(t[2,0]-t[1,0])*(yy-t[2,1]))/det; c=((t[2,1]-t[0,1])*(xx-t[2,0])+(t[0,0]-t[2,0])*(yy-t[2,1]))/det; w=np.stack([a,c,1-a-c],-1); d=w.min(-1)>-.35; p=np.clip(w@ruim[tri[f]].astype(float),0,1)[...,None]*d[...,None]; q=K[k][y0:y1,x0:x1]; p=p[:q.shape[0],:q.shape[1]]; w=w[:q.shape[0],:q.shape[1]]
        novo=w@cs[tri[f]]+rng.normal(0,.006,q.shape[:2]+(1,)) if k=='cor' else np.array([.5,.5,1.]) if k=='nor' else np.array([1.,.62,0.]); q[...,:3]=q[...,:3]*(1-p)+novo*p
    n_+=1
print('LOG óculos apagados da foto:',n_,'faces')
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
c2=cor[::2,::2] if cor.shape[0]==2*rm.shape[0] else cor; ouro=((c2[...,2]<c2[...,1]*.66)&(c2[...,1]>c2[...,0]*.60)&(c2[...,1]<c2[...,0]*1.15))|((c2[...,2]>c2[...,0]*1.4)&(c2[...,2]>.15)); rm[...,2]*=ouro # metal, só o ouro e as pedras: na pele o modelo trazia manchas dele
imagem(cor,'T_Lendario_Cor'); imagem(nor,'T_Lendario_Normal'); imagem(np.dstack([.25+.75*ao[...,0],np.clip(rm[...,1],.32,1),np.clip((rm[...,2]-.3)*1.1,0,.7)]),'T_Lendario_ORM'); print('LOG fim')

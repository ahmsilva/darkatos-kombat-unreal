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
imagem(cor,'T_Raff_Cor'); imagem(nor,'T_Raff_Normal'); imagem(np.dstack([.25+.75*ao[...,0],np.clip(rm[...,1],.32,1),np.clip((rm[...,2]-.3)*1.1,0,.7)]),'T_Raff_ORM'); print('LOG fim')

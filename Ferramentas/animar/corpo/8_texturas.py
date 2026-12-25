# fecha as texturas: remendo da pele, aspereza e relevo
import os,bpy,sys,numpy as np
S=sys.argv[-1]; P=S+'/bake/'
def imagem(p,nome):
    p=np.clip(p,0,1); A,L=p.shape[:2]; im=bpy.data.images.new(nome,L,A,alpha=False); im.colorspace_settings.name='Non-Color'; q=np.ones((A,L,4),np.float32); q[...,:3]=p; im.pixels.foreach_set(q.ravel()); im.filepath_raw=P+nome+'.png'; im.file_format='PNG'; im.save(); bpy.data.images.remove(im)
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); m=bpy.data.objects['b'].data; Z=np.load(S+'/rig.npz'); rem,E,tri=Z['rem'],Z['E'],Z['tri']; cv=Z['cv'].copy(); nv=len(rem)
U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,3,2)
K={k:np.load(P+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}
for k,v in K.items(): print('LOG',k,v.shape,'sem cor',round(float((v[...,3]<.5).mean()),3),'media',v[v[...,3]>.5][:,:3].mean(0).round(3))
mv=K['rm'][...,2]; print('LOG metal',np.percentile(mv,[50,90,99,99.9]).round(2),'asp',np.percentile(K['rm'][...,1],[5,50,95]).round(2))
# remendo: cor por ponto, tirada da pele em volta
co=Z['co']; escuro=(abs(co[:,0])>.43)&(co[:,2]<.925)&(np.sqrt((abs(co[:,0])-.484)**2+(co[:,1]-.006)**2+(co[:,2]-.889)**2)<.045)&(cv.max(1)<.42); print('LOG escuros',escuro.sum()); rem=np.where(escuro,1.,rem)
for _ in range(2): x=rem.copy(); np.maximum.at(x,E[:,0],rem[E[:,1]]*.7); np.maximum.at(x,E[:,1],rem[E[:,0]]*.7); rem=x
dm=np.array([.4,.06,-.9]); dm/=np.linalg.norm(dm); r_=np.stack([abs(co[:,0]),co[:,1],co[:,2]],1)-np.array([.172,.012,1.428]); tb=r_@dm; rb=np.linalg.norm(r_-tb[:,None]*dm,axis=1); pano=(tb>-.02)&(tb<.185)&(rb>.049)&(rb<.09)&(co[:,2]<1.46)&(cv[:,0]-cv[:,2]>.10); print('LOG pele na manga',pano.sum()); rem=np.where(pano,1.,rem)
for _ in range(1): x=rem.copy(); np.maximum.at(x,E[:,0],pano[E[:,1]]*.7); np.maximum.at(x,E[:,1],pano[E[:,0]]*.7); rem=x
dentro=np.where(rem>.25)[0]; ini=~(rem>.25); grau=np.zeros(nv); np.add.at(grau,E.ravel(),1); cv[dentro]=cv[ini&(rem>0)].mean(0)
sel=(rem[E]>0).any(1); e=E[sel]
for _ in range(600):
    a=np.zeros_like(cv); np.add.at(a,e[:,0],cv[e[:,1]]); np.add.at(a,e[:,1],cv[e[:,0]]); cv[dentro]=a[dentro]/grau[dentro,None]
fs=np.where((rem[tri]>0).any(1))[0]; print('LOG faces remendo',len(fs)); rng=np.random.default_rng(1)
def pinta(img,fn):
    R=img.shape[0]
    for f in fs:
        t=U[f]*R; x0,y0=np.floor(t.min(0)-2).astype(int); x1,y1=np.ceil(t.max(0)+2).astype(int); xs,ys=np.meshgrid(np.arange(max(x0,0),min(x1,R)),np.arange(max(y0,0),min(y1,R))); px,py=xs+.5,ys+.5
        d=(t[1,0]-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(t[1,1]-t[0,1])
        if abs(d)<1e-9: continue
        w1=((px-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(py-t[0,1]))/d; w2=((t[1,0]-t[0,0])*(py-t[0,1])-(px-t[0,0])*(t[1,1]-t[0,1]))/d; w0=1-w1-w2; ok=(w0>-.02)&(w1>-.02)&(w2>-.02)
        if not ok.any(): continue
        b=np.stack([w0,w1,w2],-1)[ok]; k=np.clip((b@rem[tri[f]])*1.6,0,1)[:,None]; img[ys[ok],xs[ok],:3]=img[ys[ok],xs[ok],:3]*(1-k)+fn(f,b)*k; img[ys[ok],xs[ok],3]=1
pinta(K['cor'],lambda f,b:b@cv[tri[f]]+rng.normal(0,.006,(len(b),1))); pinta(K['nor'],lambda f,b:np.array([.5,.5,1.])); pinta(K['rm'],lambda f,b:np.array([0,.62,0.])); pinta(K['ao'],lambda f,b:np.array([.95]*3))
# riscos escuros nos dedos (raio que pegou o vão entre eles): fica a cor da pele em volta
mh=(abs(co[:,0])>.405)&(co[:,2]<.935)&(co[:,2]>.7); cs=cv.copy(); cs[mh&(cv.max(1)<.45)]=np.median(cv[mh],0); eh=E[mh[E].all(1)]; gh=np.zeros(nv); np.add.at(gh,eh.ravel(),1)
for _ in range(8): a=np.zeros_like(cs); np.add.at(a,eh[:,0],cs[eh[:,1]]); np.add.at(a,eh[:,1],cs[eh[:,0]]); v_=mh&(gh>0); cs[v_]=.5*cs[v_]+.5*a[v_]/gh[v_,None]
fs=np.where(mh[tri].all(1))[0]; R=K['cor'].shape[0]; tot=0
for f in fs:
    t=U[f]*R; x0,y0=np.floor(t.min(0)-3).astype(int); x1,y1=np.ceil(t.max(0)+3).astype(int); q=K['cor'][max(y0,0):y1,max(x0,0):x1]; lim=cs[tri[f]].mean(0); esc_=(q[...,:3].max(-1)<.72*lim.max())&(q[...,3]>.5)
    if esc_.any(): q[esc_,:3]=lim+rng.normal(0,.006,(esc_.sum(),1)); tot+=esc_.sum()
print('LOG riscos nos dedos',tot,'de',len(fs),'faces')
# buracos (raio que não achou nada): cresce a cor dos vizinhos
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
imagem(cor,'T_Boris_Cor'); imagem(cor[::2,::2],'olhar'); imagem(nor,'T_Boris_Normal'); imagem(np.dstack([.25+.75*ao[...,0],np.clip(rm[...,1],.35,1),np.zeros(ao.shape[:2])]),'T_Boris_ORM'); print('LOG fim')

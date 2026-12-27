# fecha as texturas: preenche o que o raio não achou, limpa os vãos dos dedos e junta sombra, aspereza e metal
import bpy,sys,os,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from medidas import M
S=sys.argv[-1]; P=S+'/bake/'; QUEM=os.environ.get('DK_QUEM','Dedos')
def imagem(p,nome):
    p=np.clip(p,0,1); A,L=p.shape[:2]; im=bpy.data.images.new(nome,L,A,alpha=False); im.colorspace_settings.name='Non-Color'; q=np.ones((A,L,4),np.float32); q[...,:3]=p; im.pixels.foreach_set(q.ravel()); im.filepath_raw=P+nome+'.png'; im.file_format='PNG'; im.save(); bpy.data.images.remove(im)
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); m=bpy.data.objects['b'].data; Z=np.load(S+'/rig.npz'); co,E,tri,cv=Z['co'],Z['E'],Z['tri'],Z['cv']; nv=len(co)
U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,3,2)
K={k:np.load(P+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}
for k,v in K.items(): print('LOG',k,v.shape,'média',v[v[...,3]>.5][:,:3].mean(0).round(3))
q=K['rm'][K['rm'][...,3]>.5]; print('LOG metal',np.percentile(q[:,2],[5,50,90,99]).round(2),'aspereza',np.percentile(q[:,1],[5,50,95]).round(2))
# riscos escuros entre os dedos (raio que pegou o vão): fica a cor da pele em volta
rng=np.random.default_rng(1); mh=(abs(co[:,0])>.40)&(co[:,2]<M['PUNHO']); cs=cv.copy(); cs[mh&(cv.max(1)<.6*np.median(cv[mh].max(1)))]=np.median(cv[mh],0); eh=E[mh[E].all(1)]; gh=np.zeros(nv); np.add.at(gh,eh.ravel(),1)
for _ in range(8): a=np.zeros_like(cs); np.add.at(a,eh[:,0],cs[eh[:,1]]); np.add.at(a,eh[:,1],cs[eh[:,0]]); v_=mh&(gh>0); cs[v_]=.5*cs[v_]+.5*a[v_]/gh[v_,None]
R=K['cor'].shape[0]; tot=0; fs=np.where(mh[tri].all(1))[0]
for f in fs:
    t=U[f]*R; x0,y0=np.floor(t.min(0)-3).astype(int); x1,y1=np.ceil(t.max(0)+3).astype(int); q=K['cor'][max(y0,0):y1,max(x0,0):x1]; lim=cs[tri[f]].mean(0); e=(q[...,:3].max(-1)<.62*lim.max())&(q[...,3]>.5)
    if e.any(): q[e,:3]=lim+rng.normal(0,.006,(e.sum(),1)); tot+=e.sum()
print('LOG riscos nos dedos',tot,'de',len(fs),'faces')
# embaixo da capa modelada sobrou pele e pano pela metade: dali para cima vira manto vermelho, dali para baixo vira o traje
if M.get('MANTO') and not os.path.exists(S+'/manto.npy'):
    barra,cinto=M['MANTO']; nm=np.cross(co[tri[:,1]]-co[tri[:,0]],co[tri[:,2]]-co[tri[:,0]]); c=co[tri].mean(1); quais=np.where((c[:,2]>cinto-.01)&(c[:,2]<1.56)&(abs(c[:,0])<.29)&(c[:,1]>-.02)&((nm[:,1]>0)|(abs(c[:,0])>.17)))[0]
    q=K['cor'][K['cor'][...,3]>.5][:,:3][::7]; verm=lambda p:(p[...,0]>.18)&(p[...,1]<.32*p[...,0])&(p[...,2]<.42*p[...,0]); azul=lambda p:p[...,2]>1.5*p[...,0]
    cv_,ca=np.median(q[verm(q)&(q[:,0]>.5)],0),np.median(q[azul(q)],0); print('LOG manto',cv_.round(3),ca.round(3)); tot=0
    for f in quais:
        t=U[f]*R; x0,y0=np.maximum(np.floor(t.min(0)-3),0).astype(int); x1,y1=np.ceil(t.max(0)+3).astype(int); q=K['cor'][y0:y1,x0:x1]; A2=np.array([[t[0,0]-t[2,0],t[1,0]-t[2,0]],[t[0,1]-t[2,1],t[1,1]-t[2,1]]])
        if abs(np.linalg.det(A2))<1e-6 or q.size==0: continue
        Yq,Xq=np.mgrid[y0:y0+q.shape[0],x0:x0+q.shape[1]]; w=np.linalg.inv(A2)@np.stack([Xq.ravel()+.5-t[2,0],Yq.ravel()+.5-t[2,1]]); w=np.vstack([w,1-w.sum(0)]); lug=(w.T@co[tri[f]]).reshape(q.shape[0],q.shape[1],3); dentro=(w.min(0)>-.25).reshape(q.shape[:2])
        z,x=lug[...,2],abs(lug[...,0]); gola=1.482+.055*np.minimum(x/.11,1)**1.6; cima=dentro&(z>barra)&(z<gola)&~verm(q[...,:3])&~azul(q[...,:3]); baixo=dentro&(z<=barra)&(z>cinto)&~azul(q[...,:3])
        for e,cc in((cima,cv_),(baixo,ca)):
            if e.any(): q[e,:3]=cc+rng.normal(0,.006,(e.sum(),1)); q[e,3]=1; tot+=e.sum()
    print('LOG remendo embaixo da capa',tot)
# o que ficava escondido pela capa: no original ali só havia manto, pele ou sujeira; aqui é o traje, até a gola. Decide ponto a ponto, pelo lugar no corpo e pela cor
if os.path.exists(S+'/manto.npy'):
    from mathutils.kdtree import KDTree
    CINTO=1.098; X=np.load(S+'/manto.npy'); kd=KDTree(len(X)); [kd.insert(p,i) for i,p in enumerate(X)]; kd.balance(); sob=np.array([p[2]>1.1 and kd.find(p)[2]<.006 for p in co])
    ehAzul=lambda p:(p[...,2]>1.35*p[...,0])&(p[...,2]>1.15*p[...,1])&(p[...,2]>.14); ehVerm=lambda p:(p[...,0]>.12)&(p[...,1]<.5*p[...,0])&(p[...,2]<.55*p[...,0]); gola=lambda x:1.480+.057*np.minimum(abs(x)/.11,1)**1.6
    escudo=lambda p:(p[...,1]<-.04)&(abs(p[...,0])<.19)&(p[...,2]<1.466); corpo_=lambda p:(p[...,2]>CINTO)&(abs(p[...,0])<.36)&(p[...,2]<1.56)
    # a cor do traje em cada ponto: a de verdade onde ela existe, e dali se espalha por baixo do manto
    v=cv.copy(); suja=lambda p:(p[...,1]>0)&(p[...,2]<1.29)&(p[...,2]>CINTO)&(abs(p[...,0])<.15); bom=ehAzul(v)&(v[:,2]>2.2*v[:,0])&corpo_(co)&~sob&~suja(co)&(co[:,2]<1.52); med=np.median(v[bom],0); nuca=np.median(cv[(co[:,1]>0)&(co[:,2]>1.52)&(co[:,2]<1.57)&(abs(co[:,0])<.07)],0); fixa=bom.copy(); v[~fixa]=med; gr=np.zeros(nv); np.add.at(gr,E.ravel(),1); perto=corpo_(co)
    for _ in range(500):
        a=np.zeros_like(v); np.add.at(a,E[:,0],v[E[:,1]]); np.add.at(a,E[:,1],v[E[:,0]]); q=perto&~fixa&(gr>0); v[q]=a[q]/gr[q,None]
    for _ in range(3): # a cor de um ponto só traz o fio do tecido junto: alisa
        a=np.zeros_like(v); np.add.at(a,E[:,0],v[E[:,1]]); np.add.at(a,E[:,1],v[E[:,0]]); q=perto&(gr>0); v[q]=.4*v[q]+.6*a[q]/gr[q,None]
    def pinta(k,quais,cor): # chama cor(lugar, cor de agora, pesos, face) em cada pedaço da folha
        Kk=K[k]; Rk=Kk.shape[0]; cobre=np.zeros((Rk,Rk),bool); tot=0
        for f in range(len(tri)):
            t=U[f]*Rk; x0,y0=np.maximum(np.floor(t.min(0)-2),0).astype(int); x1,y1=np.ceil(t.max(0)+2).astype(int); A2=np.array([[t[0,0]-t[2,0],t[1,0]-t[2,0]],[t[0,1]-t[2,1],t[1,1]-t[2,1]]]); D=A2[0,0]*A2[1,1]-A2[0,1]*A2[1,0]; q=Kk[y0:y1,x0:x1]
            if abs(D)<1e-6 or q.size==0: continue
            Y,X_=np.mgrid[y0:y0+q.shape[0],x0:x0+q.shape[1]]; a=X_+.5-t[2,0]; b=Y+.5-t[2,1]; w0=(A2[1,1]*a-A2[0,1]*b)/D; w1=(A2[0,0]*b-A2[1,0]*a)/D; w=np.stack([w0,w1,1-w0-w1],-1); folga=1.2/np.sqrt(abs(D)); d=w.min(-1)>-folga; cobre[y0:y1,x0:x1]|=d
            if not quais[f] or not d.any(): continue
            e,c=cor(w@co[tri[f]],q[...,:3],w,f); e&=d
            if e.any(): q[e,:3]=c[e] if np.ndim(c)>1 else c; q[e,3]=1; tot+=int(e.sum())
        Kk[~cobre]=0; return tot # a margem antiga tinha a cor de antes; enche() a refaz com a nova
    c=co[tri]; quais=(c[...,2].max(1)>CINTO)&(c[...,2].min(1)<1.57)&(abs(c[...,0]).min(1)<.36); trama=lambda p:1+.05*np.sin(p[...,0]*2100+p[...,2]*900)*np.sin(p[...,2]*2100)
    def traje(p,q,w,f):
        z,y=p[...,2],p[...,1]; tras=y>.0; sm=(w@sob[tri[f]].astype(np.float32))>.5; abaixo=np.where(tras,z<gola(p[...,0]),z<1.60)
        mau=np.where(tras,~ehAzul(q)|sm|suja(p),(ehVerm(q)|(sm&~((q[...,0]>1.15*q[...,2])&~ehVerm(q))))&~escudo(p)); e=corpo_(p)&abaixo&mau;
        c=np.clip((w@v[tri[f]])*trama(p)[...,None]+rng.normal(0,.008,q.shape[:2]+(1,)),0,1); acima=tras&corpo_(p)&(z>=gola(p[...,0]))&(z<gola(p[...,0])+.03)&(abs(p[...,0])<.13)&(ehVerm(q)|ehAzul(q)|(q.max(-1)<.3)); c[acima]=nuca; return e|acima,c # o que sobrou da gola do manto acima da linha vira pele
    mudou=lambda p,q,w,f:(corpo_(p)&((w@sob[tri[f]].astype(np.float32))>.5)&(p[...,2]<gola(p[...,0])),None)
    print('LOG traje embaixo do manto',pinta('cor',quais,traje),'cor',med.round(3))
    for k,cc in(('nor',np.array((.5,.5,1.))),('rm',np.array((0,.8,.03)))): pinta(k,quais,lambda p,q,w,f,cc=cc:(mudou(p,q,w,f)[0],cc))
def enche(p):
    a=p[...,3]>.5; c=p[...,:3]*a[...,None]
    for _ in range(24):
        if a.all(): break
        s=np.zeros_like(c); n=np.zeros(a.shape,np.float32)
        for d,ax in((1,0),(-1,0),(1,1),(-1,1)): s+=np.roll(c,d,ax); n+=np.roll(a,d,ax)
        q=(~a)&(n>0); c[q]=s[q]/n[q][:,None]; a|=q
    if not a.all(): # o que sobrou (remendos onde nada foi achado) recebe a cor de volta de uma folha menor
        pir=[(c*a[...,None],a.astype(np.float32))]
        while pir[-1][1].shape[0]>8: u,w=pir[-1]; h=w.shape[0]//2; pir.append((u.reshape(h,2,h,2,3).sum((1,3)),w.reshape(h,2,h,2).sum((1,3))))
        q=pir[-1][0]/np.maximum(pir[-1][1],1e-6)[...,None]
        for u,w in pir[-2::-1]: q=q.repeat(2,0).repeat(2,1); q=np.where((w>0)[...,None],u/np.maximum(w,1e-6)[...,None],q)
        c[~a]=q[~a]
    return c
cor=enche(K['cor']); nor=enche(K['nor']); rm=enche(K['rm']); ao=enche(K['ao'])
imagem(cor,f'T_{QUEM}_Cor'); imagem(nor,f'T_{QUEM}_Normal'); imagem(np.dstack([.25+.75*ao[...,0],np.clip(rm[...,1],.32,1),rm[...,2]*0]),f'T_{QUEM}_ORM'); print('LOG fim')

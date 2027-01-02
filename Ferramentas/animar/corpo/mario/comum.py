import numpy as np,json,struct
from PIL import Image; Image.MAX_IMAGE_PIXELS=None
def le(glb,E=1.8):
    f=open(glb,'rb'); h=f.read(20); n=struct.unpack('<I',h[12:16])[0]; G=json.loads(f.read(n)); base=28+n
    def ac(i,t,c): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; f.seek(base+v['byteOffset']); return np.fromfile(f,t,a['count']*c)
    p=ac(0,'<f4',3).reshape(-1,3); co=np.empty_like(p); co[:,0]=p[:,0]*E; co[:,1]=-p[:,2]*E; co[:,2]=p[:,1]*E
    _,pri,inv=np.unique(co.view([('',co.dtype)]*3).ravel(),return_index=True,return_inverse=True); inv=inv.ravel().astype(np.int32)
    pr=G['meshes'][0]['primitives'][0]; ix=ac(pr['indices'],'<u4',1).astype(np.int32).reshape(-1,3); t=inv[ix]; ok=(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2]); uv=ac(pr['attributes']['TEXCOORD_0'],'<f4',2).reshape(-1,2)[ix[ok]]
    return co[pri].astype(float),t[ok],uv
def cores(tri,uv,nv,img):
    im=np.asarray(Image.open(img).convert('RGB')).astype(np.float32)/255; A,L=im.shape[:2]; c=np.zeros((nv,3)); u=uv.reshape(-1,2); q=im[np.clip((u[:,1]%1*A).astype(int),0,A-1),np.clip((u[:,0]%1*L).astype(int),0,L-1)]
    k=np.bincount(tri.ravel(),minlength=nv); 
    for j in range(3): c[:,j]=np.bincount(tri.ravel(),q[:,j],nv)/np.maximum(k,1)
    return c
def normais(co,tri):
    n=np.cross(co[tri[:,1]]-co[tri[:,0]],co[tri[:,2]]-co[tri[:,0]]); N=np.zeros_like(co)
    for k in range(3):
        for j in range(3): N[:,j]+=np.bincount(tri[:,k],n[:,j],len(co))
    return N/(np.linalg.norm(N,axis=1)[:,None]+1e-20)
def arestas(tri):
    e=np.sort(np.concatenate([tri[:,[0,1]],tri[:,[1,2]],tri[:,[2,0]]]),1); return np.unique(e,axis=0)
def foto(co,tri,cor,arq,vistas,tam=700,luz=True):
    """desenha triângulos por amostras. vista=(alvo,largura,giro,elev)"""
    fs=[]; a=co[tri]; n=np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0]); ar=np.linalg.norm(n,axis=1)+1e-20; n/=ar[:,None]; cf=cor[tri] if len(cor)==len(co) else np.repeat(cor[:,None],3,1)
    for alvo,larg,g,e in vistas:
        g,e=np.radians(g),np.radians(e); d=np.array([np.sin(g)*np.cos(e),-np.cos(g)*np.cos(e),np.sin(e)]); r=np.array([np.cos(g),np.sin(g),0]); u=np.cross(d,r); px=larg/tam
        im=np.ones((tam*tam,3))*.82; zb=np.full(tam*tam,-9.); c0=a.mean(1)-np.array(alvo); den=(abs(c0@r)<larg*.52)&(abs(c0@u)<larg*.52)&(n@d>-.02 if luz!='tudo' else True); idx=np.where(den)[0]
        lado=np.sqrt(ar[idx]); k=np.clip(np.ceil(lado/px*1.5).astype(int),1,40)
        for q in np.unique(k):
            i=idx[k==q]; ij=[(x,y) for x in range(q+1) for y in range(q+1-x)]; w=np.array([((x+1/3)/(q+1),(y+1/3)/(q+1)) for x,y in ij]); w=np.c_[w,1-w.sum(1)]
            P=np.einsum('sk,ikj->isj',w,a[i]).reshape(-1,3)-np.array(alvo); C=np.einsum('sk,ikj->isj',w,cf[i]).reshape(-1,3); s=np.repeat(.45+.55*np.clip(n[i]@(d*.8+np.array([0,0,.5])),0,1),len(w))
            X=((P@r)/px+tam/2).astype(int); Y=(tam/2-(P@u)/px).astype(int); Z=P@d; ok=(X>=0)&(X<tam)&(Y>=0)&(Y<tam); j=(Y*tam+X)[ok]; Z=Z[ok]; o=np.argsort(Z); j=j[o]; Z=Z[o]; C=(C*s[:,None])[ok][o]; m=np.full(tam*tam,-9.); m[j]=Z; ic=np.full(tam*tam,-1); ic[j]=np.arange(len(j)); v=(m>zb); im[v]=C[ic[v]]; zb=np.maximum(zb,m)
        fs.append((np.clip(im,0,1)*255).astype(np.uint8).reshape(tam,tam,3))
    k=2 if len(fs)==4 else min(len(fs),3 if len(fs)!=8 else 4); 
    while len(fs)%k: fs.append(fs[0]*0)
    Image.fromarray(np.concatenate([np.concatenate(fs[i:i+k],1) for i in range(0,len(fs),k)])).save(arq)
TODO=[((0,0,.9),1.95,g,e) for g,e in((0,0),(40,10),(180,0),(130,10))]

# a parte de cima da capa do Roveda, que passa pelos ombros até a gola: acha na folha modelada (1_separa.py) as linhas do pano, da gola para a omoplata, e deixa em <pasta>/capa/alto.npy
#   uv run --no-project --with numpy --with scipy --with pillow python 2_grade.py <pasta>/capa
import sys,os; sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','mario')); from comum import *; import scipy.sparse as sp, scipy.sparse.linalg as sl; from scipy.interpolate import griddata; from scipy.ndimage import gaussian_filter1d as gf
S=sys.argv[1]; COL,ALTAS,ZB=25,6,1.275; Z=np.load(S+'/folha.npz'); co,tri=Z['co'],Z['tri']; nv=len(co); x,y,z=co.T
e=np.sort(np.concatenate([tri[:,[0,1]],tri[:,[1,2]],tri[:,[2,0]]]),1); u_,k=np.unique(e,axis=0,return_counts=True); bo=u_[k==1]; viz={}
for a,b in bo: viz.setdefault(a,[]).append(b); viz.setdefault(b,[]).append(a)
laços=[]; resta=set(viz)
while resta:
    a=resta.pop(); l=[a]
    while True:
        n=[b for b in viz[l[-1]] if b in resta]
        if not n: break
        resta.discard(n[0]); l.append(n[0])
    laços.append(l)
l=np.array(max(laços,key=len)); p=co[l]; print('contorno',len(l),[len(q) for q in laços][:6]); i_=lambda m,f:np.where(m)[0][np.argmin(f[m])]
fe=i_((p[:,0]>.03)&(p[:,2]>1.35),p[:,1]); fd=i_((p[:,0]<-.03)&(p[:,2]>1.35),p[:,1]); be=i_(p[:,2]<.25,-p[:,0]+p[:,2]); bd=i_(p[:,2]<.25,p[:,0]+p[:,2]); print('pontas',p[fe].round(3),p[fd].round(3),p[be].round(3),p[bd].round(3))
n=len(l); arco=lambda a,b:l[(a+np.arange((b-a)%n+1))%n]
top=arco(fe,fd); top=top if co[top][:,2].min()>1.2 else arco(fd,fe)
def lado(a,b,outro): q=arco(a,b); return q if outro not in q else arco(b,a)
es,di=lado(fe,be,l[fd]),lado(fd,bd,l[fe]); print('gola',len(top),'lados',len(es),len(di))
E=arestas(tri); w=1/np.maximum(np.linalg.norm(co[E[:,0]]-co[E[:,1]],axis=1),1e-5); A=sp.coo_matrix((np.r_[w,w],(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(nv,nv)).tocsr(); Lp=(sp.diags(np.asarray(A.sum(1)).ravel())-A).tocsr()
def resolve(fixo,val): li=np.ones(nv,bool); li[fixo]=False; f=np.where(li)[0]; v=np.zeros(nv); v[fixo]=val; v[f]=sl.spsolve(Lp[f][:,f].tocsc(),-(Lp[f][:,fixo]@v[fixo])); return v
U=resolve(np.r_[es,di],np.r_[np.ones(len(es)),-np.ones(len(di))]); baixo=np.where(z<ZB)[0]; V=resolve(np.unique(np.r_[top,baixo]),np.where(np.isin(np.unique(np.r_[top,baixo]),top),0.,1.)); m=z>ZB-.05
gu,gv=np.meshgrid(np.linspace(-1,1,COL),np.linspace(0,1,ALTAS)); G=np.stack([griddata(np.c_[U[m],V[m]],co[m][:,j],(np.clip(gu,-.995,.995),np.clip(gv,.004,.99)),method='linear') for j in range(3)],-1); N_=np.stack([griddata(np.c_[U[m],V[m]],co[m][:,j],(np.clip(gu,-.995,.995),np.clip(gv,.004,.99)),method='nearest') for j in range(3)],-1); G=np.where(np.isnan(G),N_,G)
G=gf(G,1.0,axis=1,mode='nearest'); esp=G[:,::-1]*[-1,1,1]; G=.5*G+.5*esp; print(G[:,::4].round(3).tolist()); np.save(S+'/alto.npy',G)
from PIL import ImageDraw
foto(co,tri,Z['cor']*2,S+'/alto.png',[((0,0,1.35),.6,180,20),((0,0,1.35),.6,90,10),((0,0,1.35),.6,0,40),((0,0,1.35),.6,140,50)],600); I=Image.open(S+'/alto.png'); d=ImageDraw.Draw(I)
for q,(g,el) in enumerate(((180,20),(90,10),(0,40),(140,50))):
    g,el=np.radians(g),np.radians(el); D=np.array([np.sin(g)*np.cos(el),-np.cos(g)*np.cos(el),np.sin(el)]); r=np.array([np.cos(g),np.sin(g),0]); u=np.cross(D,r); c=G-np.array([0,0,1.35]); X=(c@r)/(.6/600)+300+600*(q%2); Y=300-(c@u)/(.6/600)+600*(q//2)
    for a in range(ALTAS): d.line([(X[a,b],Y[a,b]) for b in range(COL)],fill=(0,255,0))
    for b in range(0,COL,4): d.line([(X[a,b],Y[a,b]) for a in range(ALTAS)],fill=(255,255,0))
I.save(S+'/alto.png')

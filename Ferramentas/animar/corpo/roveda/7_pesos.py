# limpa os pesos do Roveda: dedos, armadura dura (ombreiras, braçais, perneiras, gola), saiote que anda com a coxa; põe o quadril no meio do mundo; guarda rig.npz
import bpy,sys,numpy as np
from mathutils.bvhtree import BVHTree; from mathutils import Vector as V; from mathutils.kdtree import KDTree
S=sys.argv[-1]; DY=.068; XM=-.0003 # o modelo fica para a frente do meio; aqui o quadril volta para o lugar em que os outros o têm
bpy.ops.wm.open_mainfile(filepath=S+'/rig0.blend'); o=bpy.data.objects['Body']; m=o.data; arm=bpy.data.objects['Armature']
Z=np.load(S+'/pesos0.npz'); N=list(Z['N']); co=Z['co']; W=Z['W'].copy(); nv=len(co); I={n:i for i,n in enumerate(N)}
pos={b.name:np.array(b.head_local[:]) for b in arm.data.bones}; pai={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}; ponta={b.name:np.array(b.tail_local[:]) for b in arm.data.bones}
E=np.array([e.vertices[:] for e in m.edges]); tri=np.array([p.vertices[:] for p in m.polygons]); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2)
C=np.load(S+'/bake/cor.npy').astype(np.float32); R=C.shape[0]; q=C[np.clip((U[:,1]*R).astype(int),0,R-1),np.clip((U[:,0]*R).astype(int),0,R-1)]; cv=np.zeros((nv,3)); tem=np.zeros(nv,bool); cv[tri.ravel()]=q[:,:3]; tem[tri.ravel()]=q[:,3]>.5
K=np.load(S+'/corpo_cor.npz'); kd=KDTree(len(K['co'])); [kd.insert(p,i) for i,p in enumerate(K['co'])]; kd.balance(); perto=np.array([kd.find(p)[1] for p in co]); novo=K['novo'][perto]; falta=~tem|novo; cv[falta]=K['cor'][perto][falta]
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); x,y,z=co.T; ax=abs(x); grau=np.zeros(nv); np.add.at(grau,E.ravel(),1); grau=np.maximum(grau,1)
viz=lambda f:(lambda a:(np.add.at(a,E[:,0],f[E[:,1]]),np.add.at(a,E[:,1],f[E[:,0]]),a)[2])(np.zeros((nv,)+f.shape[1:]))/(grau if f.ndim==1 else grau[:,None])
def maioria(q,v):
    for _ in range(v): k=viz(q.astype(float)); q=np.where(k>.55,True,np.where(k<.45,False,q))
    return q
def so(q,onde,peso): W[q]=0; W[np.ix_(np.where(q)[0],[I[k] for k in onde])]=np.stack([np.broadcast_to(p,nv)[q] for p in peso],1)
W/=W.sum(1)[:,None]+1e-12
# --- tronco: a couraça não sobe com o braço
BRA=[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]; f=np.where((ax<.20)&(z<1.34)&(z>.6)&(W[:,BRA].sum(1)<.6),1-ss(1.18,1.33,z),0); f=np.maximum(f,((ax<.172)&(z<1.45)&(y<-.06))*(1-ss(.150,.172,ax))); t=W[:,BRA]*f[:,None]; W[:,BRA]-=t; W[:,I['Spine1']]+=t.sum(1)*(z<1.25); W[:,I['Spine2']]+=t.sum(1)*(z>=1.25)
q=(ax<.30)&(z<1.06)&~((ax>.28)&(z>.96)); W[np.ix_(np.where(q)[0],BRA)]=0
# --- braçal duro no antebraço: do cotovelo ao pulso, medido pelo eixo; a luva, dura na mão até as juntas
for L,s in(('Left',1),('Right',-1)):
    a,b=pos[L+'ForeArm'],pos[L+'Hand']; d=(b-a)/np.linalg.norm(b-a); c=np.linalg.norm(b-a); t=(co-a)@d; r=np.linalg.norm(co-a-t[:,None]*d,axis=1); br=(x*s>.25)&(z<1.26)&(t>-.03)&(r<.13); k=ss(-.022,.022,t); h=ss(c-.010,c+.008,t)
    so(br,(L+'Arm',L+'ForeArm',L+'Hand'),(1-k,k*(1-h),k*h)); print('LOG braçal',L,int(br.sum()))
# --- dedos: cada ponto é do dedo de que está mais perto; ao longo dele o peso passa de uma junta à outra em poucos milímetros
dedo=np.zeros(nv); DE=('Thumb','Index','Middle','Ring','Pinky')
for L,s in(('Left',1),('Right',-1)):
    mao=(x*s>.35)&(z<.965); D=[];T=[]
    for k in DE:
        J=[pos[f'{L}Hand{k}{j}'] for j in(1,2,3)]; J.append(ponta[f'{L}Hand{k}3']); J[3]=J[3]+(J[3]-J[2])*.3; ac=0; dm=np.full(nv,9.); tm=np.zeros(nv)
        for a,b in zip(J[:-1],J[1:]):
            c=np.linalg.norm(b-a); t=np.clip(((co-a)@(b-a))/c**2,0,1); e=np.linalg.norm(co-a-(b-a)*t[:,None],axis=1); v=e<dm; dm[v]=e[v]; tm[v]=ac+t[v]*c; ac+=c
        D.append(dm); T.append(tm)
    D=np.array(D); dono=D.argmin(0)
    for q,k in enumerate(DE):
        J=[pos[f'{L}Hand{k}{j}'] for j in(1,2,3)]; c1=np.linalg.norm(J[1]-J[0]); c2=c1+np.linalg.norm(J[2]-J[1]); t=T[q]; ini=(.45 if k!='Thumb' else .35)*c1; v=mao&(dono==q)&(D[q]<.024)&(t>ini*.3); e=ss(ini*.3,ini*1.6,t)
        a=ss(c1-.006,c1+.006,t); b=ss(c2-.005,c2+.005,t); so(v,(L+'Hand',f'{L}Hand{k}1',f'{L}Hand{k}2',f'{L}Hand{k}3'),(1-e,e*(1-a),e*a*(1-b),e*a*b)); dedo[v]=1; print('LOG dedo',L,k,int(v.sum()))
# --- ombreiras: vinho e prata, uma peça dura que sobe com o braço
vinho=(cv[:,0]>1.35*cv[:,1])&(cv[:,0]>.16)|(cv.min(1)>.38); omb=maioria((ax>.178)&(z>1.275)&(z<1.46)&(y<.075)&vinho&~novo|(ax>.235)&(z>1.33),6)&(ax>.16); print('LOG ombreiras',int(omb.sum()))
so(omb,('LeftArm','LeftShoulder','RightArm','RightShoulder'),(.62*(x>0),.38*(x>0),.62*(x<=0),.38*(x<=0)))
# --- saiote: o que está por fora da perna, visto do osso da coxa. Anda com a coxa do seu lado, mais embaixo do que em cima; nunca com a canela
bv=BVHTree.FromPolygons(co.tolist(),tri.tolist()); saia=np.zeros(nv,bool)
for L,s in(('Left',1),('Right',-1)):
    a,b=pos[L+'UpLeg'],pos[L+'Leg']
    for v in np.where((x*s>-.01)&(z>.40)&(z<.80))[0]:
        t=(z[v]-a[2])/(b[2]-a[2]); c=a+(b-a)*np.clip(t,0,1.3); d=co[v]-c; r=np.linalg.norm(d)
        if r>.03: h=bv.ray_cast(V(c),V(d/r),r+.01); saia[v]=h[3] is not None and h[3]<r-.006
saia=maioria(saia,5); frente=(ax<.098)&(y<-.135)&(z<1.0)&(z>.72); saia|=frente|(z>=.80)&(z<1.01)&(ax<.30); print('LOG saiote',int(saia.sum()))
k=.86*(1-ss(.52,.95,z)); e=ss(-.07,.07,x); k=np.where(frente,k*.55,k); so(saia,('Hips','LeftUpLeg','RightUpLeg'),(1-k,k*e,k*(1-e)))
# --- cintura firme
cin=(ax<.235)&(z>.985)&(z<1.10)&(W[:,BRA].sum(1)<.1); h=1-ss(1.05,1.14,z); so(cin,('Hips','Spine'),(h,1-h))
# --- perneira e joelheira duras na canela
perna=~saia&(z>.13)&(z<.56); cx=np.interp(z,[.10,.495,.56],[.204,.150,.142]); fr=(y<np.interp(z,[.1,.495],[-.002,-.036])+.01)|(ax>cx+.04); g=np.where(fr,1-ss(.515,.555,z),1-ss(.455,.535,z)); p=1-ss(.125,.165,z)
q=perna&(z>.20); so(q,('LeftLeg','RightLeg','LeftUpLeg','RightUpLeg'),(g*(x>0),g*(x<=0),(1-g)*(x>0),(1-g)*(x<=0))); print('LOG perneira',int(q.sum()))
# --- cabeça dura do queixo para cima; o pescoço passa aos poucos; a gola alta vai com o peito
forro=np.zeros(nv,bool) # a gola: o que está por fora do pescoço, visto do eixo dele
for v in np.where((z>1.485)&(z<1.592)&((ax>.045)|(y>-.03))&(np.hypot(x,y+.045)<.14))[0]:
    c=V((-.003,-.045,z[v])); d=V(co[v])-c; r=d.length
    if r>.02: h=bv.ray_cast(c,d/r,r+.01); forro[v]=h[3] is not None and h[3]<r-.0025
forro=maioria(forro,3); print('LOG gola de dentro',int(forro.sum()))
quente=(cv[:,2]<.74*cv[:,0])&(cv[:,0]>.12); pesc=maioria((z>1.585)|quente&(z>1.44)&(np.hypot(x,y+.05)<.115)|(z>1.50)&(y<-.12)&(ax<.06),5)&(z>1.44)&~forro; r=ss(1.505,1.575,z+np.clip(-y-.10,0,.08)*.95); g=ss(1.455,1.505,z)
so(pesc,('Head','Neck','Spine2'),(r,(1-r)*g,(1-r)*(1-g))); gola=~pesc&(z>1.45)&(ax<.125); n_=.25*ss(1.47,1.55,z)*(1-ss(.07,.11,ax)); so(gola,('Spine2','Neck'),(1-n_,n_)); print('LOG pescoço',int(pesc.sum()),'gola',int(gola.sum()))
# --- o rosto do modelo vinha virado 5 graus para um lado, e mais ainda da boca ao queixo: era metade da cara torta. Ele volta a olhar para a frente
vq=np.where(pesc,ss(1.497,1.545,z),0)*.0945; cx_,cy_=-.003,-.045; X_,Y_=x-cx_,y-cy_; co[:,0]=cx_-.0045*vq/.0945+X_*np.cos(vq)-Y_*np.sin(vq); co[:,1]=cy_+X_*np.sin(vq)+Y_*np.cos(vq); x,y=co[:,0],co[:,1]
resto=np.interp(z,[1.52,1.545,1.565,1.575,1.585,1.595,1.605,1.635,1.655],[.27,.25,.18,.14,.07,.055,.035,.03,0])*pesc*ss(-.035,-.075,y)*ss(1.515,1.535,z); co[:,1]+=resto*np.clip(x-XM,-.045,.045); y=co[:,1]; ax=abs(x); print('LOG rosto virado')
# --- cada lado só no seu lado
for n,i in I.items():
    if any(k in n for k in('Shoulder','UpLeg')): continue
    if n.startswith('Left'): W[x<-.004,i]=0
    if n.startswith('Right'): W[x>.004,i]=0
vaz=W.sum(1)<1e-6; print('LOG sem peso',int(vaz.sum())); W[vaz&(z>1.1),I['Spine2']]=1; W[vaz&(z<=1.1)&(x>0),I['LeftUpLeg']]=1; W[vaz&(z<=1.1)&(x<=0),I['RightUpLeg']]=1
W/=W.sum(1)[:,None]+1e-12; kk=np.where(dedo>.5,.18,np.where(omb|gola,.10,.45))
def alisa(W,k,vezes):
    for _ in range(vezes): W=W+(viz(W)-W)*k[:,None]
    return W
W=alisa(W,kk,4); W=alisa(W,.5*((z>1.45)&(z<1.575)&pesc|(z>.50)&(z<.98)&(ax<.345)|(z>1.2)&(z<1.44)&(ax>.10)&(ax<.27)&~omb),10) # pescoço, coxa e axila sem degrau
c=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,c,1); v[v<.01]=0; v/=v.sum(1)[:,None]; W=np.zeros_like(W); np.put_along_axis(W,c,v,1)
# --- debaixo da capa o corpo foi inventado: ele fica um pouco para dentro, para não furar o pano
nor=np.empty(nv*3); m.vertices.foreach_get('normal',nor); nor=nor.reshape(-1,3); f=(novo&(z>1.04)&(z<1.47)&(ax<.22)).astype(float)
for _ in range(14): f=np.where((ax<.25)&(z>1.02),(f+viz(f))/2,f)
fundo=.007*ss(.35,.95,f); co=co-nor*fundo[:,None]
# --- e a dos ombros com a gola e as ombreiras
f=((z>1.38)&(z<1.52)&novo&~omb).astype(float)
for _ in range(3): f=np.maximum(f,(viz(f)>.25)*((z>1.38)&(z<1.52)&(ax>.055)&~omb&(y>-.10)))
for _ in range(3): f=viz(f)*(f>0)
for _ in range(30): co=co+(viz(co)-co)*.6*f[:,None]
# --- a emenda da cintura, atrás, onde a aba do casaco virava na capa: fica lisa
f=((z>.97)&(z<1.25)&(y>.0)&(ax<.215)&(W[:,BRA].sum(1)<.3)).astype(float)
for _ in range(6): f=viz(f)*(f>0)
for _ in range(45): co=co+(viz(co)-co)*.6*f[:,None]
np.savez(S+'/rig.npz',W=W,N=np.array(N),co=co+[0,DY,0],E=E,tri=tri,J=np.array(list(pos)),P=np.array([pai[n] or '' for n in pos]),H=np.array([pos[n]+[0,DY,0] for n in pos]),cv=cv,novo=novo,DY=DY,saia=saia,forro=forro); print('LOG ok')

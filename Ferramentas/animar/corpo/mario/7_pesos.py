# limpa os pesos do Mario: dedos, cinto, gola dura, cabeça, perneiras; põe o quadril no meio do mundo; guarda rig.npz
import bpy,sys,numpy as np
S=sys.argv[-1]; DY=.055 # o modelo fica um pouco para a frente do meio; aqui o quadril volta para o lugar em que os outros o têm
bpy.ops.wm.open_mainfile(filepath=S+'/rig0.blend'); o=bpy.data.objects['Body']; m=o.data; arm=bpy.data.objects['Armature']
Z=np.load(S+'/pesos0.npz'); N=list(Z['N']); co=Z['co']; W=Z['W'].copy(); nv=len(co); I={n:i for i,n in enumerate(N)}
pos={b.name:np.array(b.head_local[:]) for b in arm.data.bones}; pai={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}
E=np.array([e.vertices[:] for e in m.edges]); tri=np.array([p.vertices[:] for p in m.polygons]); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2)
C=np.load(S+'/bake/cor.npy').astype(np.float32); R=C.shape[0]; q=C[np.clip((U[:,1]*R).astype(int),0,R-1),np.clip((U[:,0]*R).astype(int),0,R-1)]; cv=np.zeros((nv,3)); tem=np.zeros(nv,bool); cv[tri.ravel()]=q[:,:3]; tem[tri.ravel()]=q[:,3]>.5
from mathutils.kdtree import KDTree
K=np.load(S+'/corpo_cor.npz'); kd=KDTree(len(K['co'])); [kd.insert(p,i) for i,p in enumerate(K['co'])]; kd.balance(); perto=np.array([kd.find(p)[1] for p in co]); novo=K['novo'][perto]; falta=~tem|novo; cv[falta]=K['cor'][perto][falta]
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); x,y,z=co.T; ax=abs(x)
def so(q,onde,peso): W[q]=0; W[np.ix_(np.where(q)[0],[I[k] for k in onde])]=np.stack([np.broadcast_to(p,nv)[q] for p in peso],1)
W/=W.sum(1)[:,None]+1e-12
# --- dedos: cada ponto é do dedo de que está mais perto; ao longo dele o peso passa de uma junta à outra em poucos milímetros
C0=np.array([.4860,-.2012,.8945]); d=np.array([.8484,.2577,-.4624]); la=np.array([-.1212,.9449,.3041]); pa=np.array([-.5153,.2020,-.8329]); mm=lambda p:C0+(d*p[0]+la*p[1]+pa*p[2])/1000
PONTA={'Thumb':(-68,-43,26),'Index':(38,-62,1),'Middle':(58,-46,11),'Ring':(64,-12,22),'Pinky':(58,27,22)}; dedo=np.zeros(nv)
for L,s in(('Left',1),('Right',-1)):
    mao=(x*s>.38)&(z<1.0); P=co*np.array([s,1,1]); D=[];T=[]
    for k,p in PONTA.items():
        J=[pos[f'{L}Hand{k}{j}']*np.array([s,1,1]) for j in(1,2,3)]+[mm(p)]; J[3]=J[3]+(J[3]-J[2])*.3; ac=0; dm=np.full(nv,9.); tm=np.zeros(nv)
        for a,b in zip(J[:-1],J[1:]):
            c=np.linalg.norm(b-a); t=np.clip(((P-a)@(b-a))/c**2,0,1); e=np.linalg.norm(P-a-(b-a)*t[:,None],axis=1); v=e<dm; dm[v]=e[v]; tm[v]=ac+t[v]*c; ac+=c
        D.append(dm); T.append(tm)
    D=np.array(D); dono=D.argmin(0)
    for q,k in enumerate(PONTA):
        J=[pos[f'{L}Hand{k}{j}'] for j in(1,2,3)]; c1=np.linalg.norm(J[1]-J[0]); c2=c1+np.linalg.norm(J[2]-J[1]); t=T[q]; ini=(.55 if k!='Thumb' else .75)*c1; v=mao&(dono==q)&(D[q]<.024)&(t>ini)
        a=ss(c1-.006,c1+.006,t); b=ss(c2-.005,c2+.005,t); so(v,(f'{L}Hand{k}1',f'{L}Hand{k}2',f'{L}Hand{k}3'),(1-a,a*(1-b),a*b)); dedo[v]=1; print('LOG dedo',L,k,int(v.sum()))
# --- tronco longe da axila não sobe com o braço; a calça não anda com ele
BRA=[i for n,i in I.items() if 'Arm' in n or 'Hand' in n]; tor=np.where((ax<.20)&(z<1.34)&(z>.6)&(W[:,BRA].sum(1)<.6))[0]; f=1-ss(1.18,1.33,z[tor]); t=W[np.ix_(tor,BRA)]*f[:,None]; W[np.ix_(tor,BRA)]-=t; W[tor,I['Spine1']]+=t.sum(1)
q=(ax<.345)&(z<1.06)&~((ax>.32)&(z>.93)); W[np.ix_(np.where(q)[0],BRA)]=0
# --- cinto firme no quadril, e a coxa não puxa
cin=(ax<.235)&(z>.985)&(z<1.10); h=1-ss(1.06,1.14,z); so(cin,('Hips','Spine'),(h,1-h)); k=ss(.93,1.0,z)
for n in('LeftUpLeg','RightUpLeg'): W[:,I['Hips']]+=W[:,I[n]]*k; W[:,I[n]]*=1-k
# --- cabeça dura do queixo para cima; o pescoço passa aos poucos; as duas golas (a do uniforme e a dobrada da capa) vão com o peito
pele=(cv[:,0]>1.3*cv[:,2])&(cv[:,0]>.25)&(np.hypot(x,y+.04)<.10); rosto=(z>1.496)&(ax<.10)&((y<-.133)|(cv[:,0]>1.15*cv[:,2])&(cv[:,0]>.05)); pesc=(z>1.548)|pele&(z>1.44)|rosto; r=ss(1.505,1.575,z+np.clip(-y-.10,0,.08)*.95); g=ss(1.455,1.505,z)
so(pesc,('Head','Neck','Spine2'),(r,(1-r)*g,(1-r)*(1-g))); gola=~pesc&(z>1.36)&(cv.min(1)>.30)&(ax<.21)|~pesc&(z>1.47)&(ax<.12); n_=.3*ss(1.46,1.53,z)*(1-ss(.07,.10,ax)); b_=.45*ss(.07,.17,ax)
so(gola,('Spine2','Neck','LeftShoulder','RightShoulder'),((1-n_)*(1-b_),n_,(1-n_)*b_*(x>0),(1-n_)*b_*(x<=0))); print('LOG pescoço',int(pesc.sum()),'gola',int(gola.sum()))
# --- punho branco duro na ponta do antebraço; perneira dura na canela
br=(ax>.35)&(z>.95)&(z<1.07)&(cv.min(1)>.40)&(cv.max(1)-cv.min(1)<.16); so(br,('LeftForeArm','RightForeArm'),((x>0)*1.,(x<0)*1.)); q=(z>.17)&(z<.345); so(q,('LeftLeg','RightLeg'),((x>0)*1.,(x<0)*1.)); print('LOG punho',int(br.sum()),'perneira',int(q.sum()))
# --- cada lado só no seu lado
for n,i in I.items():
    if any(k in n for k in('Shoulder','UpLeg')): continue
    if n.startswith('Left'): W[x<-.004,i]=0
    if n.startswith('Right'): W[x>.004,i]=0
W[x<-.02,I['LeftUpLeg']]=0; W[x>.02,I['RightUpLeg']]=0
vaz=W.sum(1)<1e-6; print('LOG sem peso',int(vaz.sum())); W[vaz&(z>1.1),I['Spine2']]=1; W[vaz&(z<=1.1)&(x>0),I['LeftUpLeg']]=1; W[vaz&(z<=1.1)&(x<=0),I['RightUpLeg']]=1
W/=W.sum(1)[:,None]+1e-12; grau=np.zeros(nv); np.add.at(grau,E.ravel(),1); grau=np.maximum(grau,1); kk=np.where(dedo>.5,.18,np.where(gola|br,.12,.5))
def alisa(W,k,vezes):
    for _ in range(vezes): a=np.zeros_like(W); np.add.at(a,E[:,0],W[E[:,1]]); np.add.at(a,E[:,1],W[E[:,0]]); W=W+(a/grau[:,None]-W)*k[:,None]
    return W
W=alisa(W,kk,4); W=alisa(W,.5*((z>1.45)&(z<1.575)&pesc|(z>.36)&(z<.98)&(ax<.345)|(z>1.2)&(z<1.44)&(ax>.10)&(ax<.27)&~gola),10) # pescoço, calça larga e axila sem degrau
c=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,c,1); v[v<.01]=0; v/=v.sum(1)[:,None]; W=np.zeros_like(W); np.put_along_axis(W,c,v,1)
# --- debaixo da capa o corpo foi inventado: ele fica um dedo para dentro, para não furar o pano
nor=np.empty(nv*3); m.vertices.foreach_get('normal',nor); nor=nor.reshape(-1,3); f=(novo&(z>1.04)&(z<1.47)&(ax<.24)).astype(float)
for _ in range(14): a=np.zeros(nv); np.add.at(a,E[:,0],f[E[:,1]]); np.add.at(a,E[:,1],f[E[:,0]]); f=np.where((ax<.27)&(z>1.02),(f+a/grau)/2,f)
fundo=.013*ss(.35,.95,f)*(.35+.65*ss(-.06,.02,y)); print('LOG para dentro',int((fundo>.006).sum())); co=co-nor*fundo[:,None]
np.savez(S+'/rig.npz',W=W,N=np.array(N),co=co+[0,DY,0],E=E,tri=tri,J=np.array(list(pos)),P=np.array([pai[n] or '' for n in pos]),H=np.array([pos[n]+[0,DY,0] for n in pos]),cv=cv,novo=novo,DY=DY); print('LOG ok')

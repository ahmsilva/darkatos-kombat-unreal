# do Clipe (glb.py) para os 47 números por quadro da FDKPose, mais o pulso; e o caminho de volta, para conferir a conta e desenhar o boneco
import numpy as np
from glb import qm, qi, qv
import conv
from bvh import eixo
G=180/np.pi; R_=np.pi/180
def _cola(q):
    """quadril [frente,gira,lado,torce] sem saltos nem de cabeça para baixo: deitado, 'gira' e 'lado' são o mesmo giro, e quem desempata é o quadro vizinho"""
    n=len(q); W=np.radians(np.arange(-180,180,3.)); cand=[]
    for i in range(n):
        f,g,l=conv.corpo(qm(np.tile(q[i],(len(W),1)),eixo(2,-W))); A=np.stack([f,g,l,W*G],1); B=np.stack([180-f,g+180,l+180,W*G],1); cand.append(np.concatenate([A,B]))
    pe=int(np.argmin(np.abs(np.array(conv.corpo(q)[0])))); sai=np.zeros((n,4)); f,g,l=conv.corpo(q[pe:pe+1]); sai[pe]=[f[0],g[0],l[0],0]
    for faixa,ant in((range(pe+1,n),-1),(range(pe-1,-1,-1),1)):
        for i in faixa:
            a=sai[i+ant]; C=a+(cand[i]-a+180)%360-180; custo=((C-a)**2*[1,1,1,1]).sum(1)+.02*(C[:,3]**2+C[:,2]**2); sai[i]=C[np.argmin(custo)]
    return sai
def converte(c,a=0,b=None,olha=None,anda=0.,ritmo=1.,macio=.0,reto=False,cola=True):
    """olha None: o rumo que a animação tem; número: graus somados a ele"""
    b=c.dur if b is None else b; n=max(2,int(round((b-a)/ritmo*30))+1); t=np.clip(np.linspace(a,b,n)*30,0,c.n-1.001); k=t.astype(int)
    i=k; w=(t-i)[:,None]; mist=lambda x:x[i]*(1-w)+x[i+1]*w
    R={}
    for j in('pelvis','spine_05','hand_l','hand_r'):
        q0,q1=c.r[j][i],c.r[j][i+1]; q1=q1*np.where((q0*q1).sum(-1,keepdims=True)<0,-1,1); q=q0*(1-w)+q1*w; R[j]=q/np.linalg.norm(q,axis=-1,keepdims=True)
    e=qv(R['pelvis'],[0,1.,0]).mean(0)+qv(R['spine_05'],[0,1.,0]).mean(0); base=np.arctan2(-e[0],e[1])*G # o rumo médio, que o conv.trecho tira
    s=conv.trecho(c,a,b,olha=base+(olha or 0),anda=anda,ritmo=ritmo,macio=macio,reto=reto); giro=eixo(2,np.array([(olha or 0)*R_])); Q=qm(giro,R['pelvis'])
    if not reto: # nada de tirar o passeio do quadril: parado no lugar, ele e os pés ficam onde a animação os põe
        P=mist(c.p['pelvis']); P=qv(giro,P); s['q'][:,0]=-P[:,0]; s['q'][:,1]=P[:,1]
        for l,m,S in(('d','_r',-1),('e','_l',1)): F=qv(giro,mist(c.p['foot'+m])); s['i'+l][:,0]=S*F[:,0]; s['i'+l][:,1]=F[:,1]
    if cola: s['q'][:,3:7]=_cola(Q)
    # o pé preso no chão escolhe o joelho pelo rumo do pé: deitado, ou quando isso daria outro joelho, valem os ângulos da perna
    up=qv(Q,[0,0,1.])[:,2]; em_pe=conv.suave(.2,.7,up); solto={**s,'nd':s['nd']*0,'ne':s['ne']*0}; preso={**s,'nd':s['nd']*0+1,'ne':s['ne']*0+1}; A,B=juntas(solto,c.p0,c.esc),juntas(preso,c.p0,c.esc)
    for l,m in(('d','_r'),('e','_l')): erro=np.linalg.norm(A['calf'+m]-B['calf'+m],axis=1); s['n'+l]=conv.liso(s['n'+l][:,0]*em_pe*(1-conv.suave(16,34,erro)),.8)[:,None]
    s['maos']=np.concatenate([pulso(c,s,qm(giro,R['spine_05']),qm(giro,R['hand'+m]),l,m,S) for l,m,S in(('d','_r',-1),('e','_l',1))],1)
    return s
def ante(sp,b,S): return qm(qm(qm(sp,eixo(0,b[:,0]*R_)),eixo(1,-S*b[:,1]*R_)),qm(eixo(2,S*b[:,2]*R_),eixo(0,b[:,3]*R_)))
def arco(a,b):
    a=a/np.linalg.norm(a); b=b/np.linalg.norm(b); q=np.append(np.cross(a,b),1+a@b); return q/np.linalg.norm(q)
def pulso(c,s,sp,mao,l,m,S):
    """torce e dobra que põem o polegar (e a lâmina) para onde a animação aponta"""
    al=arco(c.p0['hand'+m]-c.p0['lowerarm'+m],np.array([0,0,-1.])); H=qm(qm(qi(ante(sp,s['b'+l],S)),mao),qi(al)); y=qv(H,[0,1.,0]); d=np.arcsin(np.clip(y[:,2],-1,1))*G; t=S*np.arctan2(-y[:,0],y[:,1])*G
    w=np.cos(d*R_)**2+.02; t=np.unwrap(t,period=360); t-=360*np.round(np.average(t,weights=w)/360); return np.stack([np.clip(conv.liso(t,.6,w),-115,115),np.clip(conv.liso(d,.6),-65,65)],1)
# ---------- de volta: lugar das juntas a partir dos números, como FDKEsqueleto::Resolver
def Corpo(f,g,l): return qm(qm(eixo(2,g*R_),eixo(0,-f*R_)),eixo(1,-l*R_))
def juntas(s,p0,esc,fio=18.):
    o={k:v*esc for k,v in p0.items()}; q=s['q']; n=len(q); r=qm(Corpo(q[:,3],q[:,4],q[:,5]),eixo(2,q[:,6]*R_)); L={}; pe0=o['foot_r'][2]
    L['pelvis']=np.stack([-q[:,0],q[:,1],q[:,2]+o['pelvis'][2]],1); t=s['t']; sp=qm(r,Corpo(t[:,0],t[:,1],t[:,2])); meio=qm(r,Corpo(t[:,0]*.5,t[:,1]*.5,t[:,2]*.5))
    L['spine_05']=L['pelvis']+qv(meio,o['spine_05']-o['pelvis']); L['neck_01']=L['spine_05']+qv(sp,o['neck_01']-o['spine_05']); c=s['c']; ca=qm(sp,Corpo(c[:,0],c[:,1],c[:,2])); L['head']=L['neck_01']+qv(ca,o['head']-o['neck_01']); L['topo']=L['head']+qv(ca,[0,2.,20.]); L['nariz']=L['head']+qv(ca,[0,13.,8.])
    for l,m,S in(('d','_r',-1),('e','_l',1)):
        b=s['b'+l]; alto=np.maximum(0,np.maximum(np.abs(b[:,0]),b[:,1])-70); O=qm(sp,qm(eixo(2,S*s['o'+l][:,1]*R_),eixo(1,-S*s['o'+l][:,0]*R_))); L['clavicle'+m]=L['spine_05']+qv(sp,o['clavicle'+m]-o['spine_05']); L['upperarm'+m]=L['clavicle'+m]+qv(O,o['upperarm'+m]-o['clavicle'+m])
        N=np.linalg.norm; A=N(o['lowerarm'+m]-o['upperarm'+m]); B=N(o['hand'+m]-o['lowerarm'+m]); br=qm(qm(sp,eixo(0,b[:,0]*R_)),qm(eixo(1,-S*b[:,1]*R_),eixo(2,S*b[:,2]*R_))); an=qm(br,eixo(0,b[:,3]*R_)); L['lowerarm'+m]=L['upperarm'+m]+qv(br,[0,0,-A]); L['hand'+m]=L['lowerarm'+m]+qv(an,[0,0,-B])
        if 'maos' in s: k=0 if l=='d' else 2; h=qm(an,qm(eixo(2,S*s['maos'][:,k]*R_),eixo(0,s['maos'][:,k+1]*R_))); L['dedo'+m]=L['hand'+m]+qv(h,[0,0,-12.]); L['fio'+m]=L['hand'+m]+qv(h,[0,0,-7.])+qv(qm(h,eixo(0,-fio*R_)),[0,95.,0])
        L['thigh'+m]=L['pelvis']+qv(r,o['thigh'+m]-o['pelvis']); f=s['i'+l]; L['foot'+m]=np.stack([S*f[:,0],f[:,1],f[:,2]+pe0],1); gp=qm(eixo(2,-S*f[:,3]*R_),eixo(0,-f[:,4]*R_)); L['ball'+m]=L['foot'+m]+qv(gp,o['ball'+m]-o['foot'+m])
        A=N(o['calf'+m]-o['thigh'+m]); B=N(o['foot'+m]-o['calf'+m]); v=L['foot'+m]-L['thigh'+m]; d=np.minimum(N(v,axis=1),(A+B)*.9985)[:,None]; v=v/np.maximum(1e-6,N(v,axis=1))[:,None]; fr=qv(eixo(2,-S*f[:,3]*.7*R_),[0,1.,0])+qv(r,[0,1.,0])*.35; e=fr-v*(fr*v).sum(1,keepdims=True); e/=np.maximum(1e-6,N(e,axis=1))[:,None]; co=np.clip((A*A+d*d-B*B)/(2*A*d),-1,1); preso=L['thigh'+m]+v*A*co+e*A*np.sqrt(1-co*co)
        p=s['p'+l]; cx=qm(qm(r,eixo(0,p[:,0]*R_)),qm(eixo(1,-S*p[:,1]*R_),eixo(2,-S*p[:,2]*R_))); jo=L['thigh'+m]+qv(cx,[0,0,-A]); pz=jo+qv(qm(cx,eixo(0,-p[:,3]*R_)),[0,0,-B]); w=s['n'+l]; L['calf'+m]=preso*w+jo*(1-w); L['ball'+m]+= (pz-L['foot'+m])*(1-w); L['foot'+m]=L['foot'+m]*w+pz*(1-w)
    return L

# lê um BVH e devolve, a 30 quadros por segundo, lugar e giro de cada junta no espaço das contas do jogo (X esquerda, Y frente, Z cima)
import numpy as np, re
D={'pelvis':'Hips','spine_05':'Spine1','neck_01':'Neck1','head':'Head'}
for l,n in(('_l','Left'),('_r','Right')): D.update({'clavicle'+l:n+'Shoulder','upperarm'+l:n+'Arm','lowerarm'+l:n+'ForeArm','hand'+l:n+'Hand','thigh'+l:n+'UpLeg','calf'+l:n+'Leg','foot'+l:n+'Foot','ball'+l:n+'ToeBase'})
def qm(a,b):
    a,b=np.broadcast_arrays(a,b); x,y,z,w=np.moveaxis(a,-1,0); X,Y,Z,W=np.moveaxis(b,-1,0)
    return np.stack([w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z],-1)
def qi(q): return q*np.array([-1,-1,-1,1.])
def qv(q,v): 
    v=np.asarray(v,float); t=2*np.cross(q[...,:3],v); return v+q[...,3:]*t+np.cross(q[...,:3],t)
def eixo(e,g): g=np.asarray(g,float); q=np.zeros(g.shape+(4,)); q[...,e]=np.sin(g/2); q[...,3]=np.cos(g/2); return q
class Clipe:
    def __init__(s,arq,fps=30):
        t=open(arq).read(); h,m=t.split('MOTION',1); nomes=[];pai=[];off=[];can=[];pilha=[];cur=-1;fim=False
        for ln in h.splitlines():
            p=ln.split()
            if not p: continue
            if p[0] in('ROOT','JOINT'): nomes.append(p[1]);pai.append(pilha[-1] if pilha else -1);off.append([0,0,0]);can.append([]);cur=len(nomes)-1
            elif p[0]=='End': cur=-2
            elif p[0]=='{': pilha.append(cur)
            elif p[0]=='}': pilha.pop()
            elif p[0]=='OFFSET' and cur>=0: off[cur]=[float(x) for x in p[1:4]]
            elif p[0]=='CHANNELS': can[cur]=p[2:]
        L=m.strip().split('\n',2); dt=float(L[1].split()[-1]); nc=sum(map(len,can)); V=np.array(L[2].split(),float).reshape(-1,nc)
        passo=max(1,round(1/fps/dt)); V=V[1::passo]; s.n=len(V); s.fps=1/(dt*passo); s.dur=s.n/s.fps
        G={};P={};R0={};c=0
        for i,n in enumerate(nomes):
            q=np.tile([0,0,0,1.],(s.n,1)); o=np.tile(np.array(off[i],float),(s.n,1))
            for k in can[i]:
                v=V[:,c]; c+=1; e='XYZ'.index(k[0])
                if k.endswith('position'): o[:,e]+=v
                else: q=qm(q,eixo(e,np.radians(v)))
            if pai[i]<0: G[n]=q;P[n]=o;R0[n]=np.array(off[i],float)
            else: a=nomes[pai[i]]; G[n]=qm(G[a],q);P[n]=P[a]+qv(G[a],o);R0[n]=R0[a]+np.array(off[i],float)
        troca=lambda v:v[...,[0,2,1]]; tq=lambda q:np.stack([-q[...,0],-q[...,2],-q[...,1],q[...,3]],-1)
        s.p={k:troca(P[v]) for k,v in D.items()}; s.r={k:tq(G[v]) for k,v in D.items()}; s.p0={k:troca(R0[v]) for k,v in D.items()}
        s.dedo={l:troca(P[('Left' if l=='l' else 'Right')+'HandIndex1']) for l in 'lr'}
        perna=np.linalg.norm(s.p0['calf_r']-s.p0['thigh_r'])+np.linalg.norm(s.p0['foot_r']-s.p0['calf_r']); s.esc=82/perna
        s.chao=min(np.percentile(s.p['foot_l'][:,2],3),np.percentile(s.p['foot_r'][:,2],3))
        for d in(s.p,s.dedo):
            for k in d: d[k]=(d[k]-[0,0,s.chao])*s.esc
    def rumo(s): f=qv(s.r['pelvis'],[0,1,0]); return np.arctan2(-f[:,0],f[:,1])

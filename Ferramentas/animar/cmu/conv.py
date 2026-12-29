# passa um trecho de captura (bvh.Clipe) para os 47 números por quadro da FDKPose; a conta é a de juntas.mjs
import numpy as np
from bvh import Clipe, qm, qi, qv, eixo
G=180/np.pi; INTEIRA=['q','t','c','od','bd','pd','id','nd','oe','be','pe','ie','ne']; TAM={'q':7,'t':3,'c':3,'o':2,'b':4,'p':5,'i':5,'n':1}
un=lambda v:v/np.maximum(1e-9,np.linalg.norm(v,axis=-1,keepdims=True)); asin=lambda x:np.arcsin(np.clip(x,-1,1)); acos=lambda x:np.arccos(np.clip(x,-1,1)); ex=lambda v:v*np.array([1.,0,0])
def suave(a,b,x): u=np.clip((x-a)/(b-a),0,1); return u*u*(3-2*u)
def corpo(q): y,x,z=qv(q,[0,1.,0]),qv(q,[1.,0,0]),qv(q,[0,0,1.]); return -asin(y[:,2])*G,np.arctan2(-y[:,0],y[:,1])*G,np.arctan2(x[:,2],z[:,2])*G
def liso(v,s,w=None):
    """média gaussiana de s quadros; w: quanto cada quadro vale"""
    if s<=0: return v
    n=int(np.ceil(s*3)); k=np.exp(-.5*(np.arange(-n,n+1)/s)**2); w=np.ones(len(v)) if w is None else w+1e-4
    f=lambda x:np.convolve(np.pad(x,n,mode='edge'),k,'valid'); return f(v*w)/f(w)
def desdobra(v): return np.unwrap(v,period=360)
def trecho(c,a,b,olha=None,anda=0.,fps=30,ritmo=1.,macio=.8,reto=True):
    """segundos a..b do clipe. olha: graus somados ao rumo; None: o rumo médio do quadril. anda: quanto do passeio do quadril fica. ritmo: quanto mais depressa"""
    n=max(2,int(round((b-a)/ritmo*fps))+1); t=np.clip(np.linspace(a,b,n)*c.fps,0,c.n-1.001); i=t.astype(int); u=(t-i)[:,None]
    P={k:v[i]*(1-u)+v[i+1]*u for k,v in c.p.items()}; R={}
    for k,v in c.r.items():
        A,B=v[i],v[i+1]; B=B*np.where((A*B).sum(-1,keepdims=True)<0,-1,1); q=A*(1-u)+B*u; R[k]=q/np.linalg.norm(q,axis=-1,keepdims=True)
    f=qv(R['pelvis'],[0,1.,0]).mean(0)+qv(R['spine_05'],[0,1.,0]).mean(0); base=np.arctan2(-f[0],f[1]); giro=eixo(2,np.array([-base+np.radians(olha or 0)]))
    P={k:qv(giro,v) for k,v in P.items()}; R={k:qm(giro,v) for k,v in R.items()}
    me=P['pelvis'][:,:2]; reta=me[:1]+(me[-1:]-me[:1])*np.linspace(0,1,n)[:,None] if reto else np.stack([liso(me[:,0],12),liso(me[:,1],12)],1); meio=(P['foot_l'][0,:2]+P['foot_r'][0,:2])/2 if reto else (P['foot_l'][:,:2]+P['foot_r'][:,:2]).mean(0)/2
    o=(reta-me[:1])*(1-anda)+meio if reto else reta*(1-anda)+me.mean(0)*anda
    O=np.concatenate([o,np.zeros((n,1))],1); P={k:v-O for k,v in P.items()}
    q,sp=R['pelvis'],R['spine_05']; s={}; iq,it=qi(q),qi(sp)
    s['q']=np.stack([-P['pelvis'][:,0],P['pelvis'][:,1],P['pelvis'][:,2]-(c.p0['pelvis'][2]-c.p0['foot_r'][2])*c.esc-c.pe0,*corpo(q),np.zeros(n)],1); s['t']=np.stack(corpo(qm(iq,sp)),1); s['c']=np.stack(corpo(qm(it,R['head'])),1)
    for l,m,S in(('d','_r',-1),('e','_l',1)):
        d=qv(it,un(P['lowerarm'+m]-P['upperarm'+m])); ba=asin(S*d[:,0]); bf=np.arctan2(d[:,1],-d[:,2]); e=qv(it,un(P['hand'+m]-P['lowerarm'+m])); e=qv(eixo(1,S*ba),qv(eixo(0,-bf),e)); do=acos(-e[:,2])*G; w=suave(12,50,do)
        tz=desdobra(S*np.arctan2(-e[:,0],e[:,1])*G); tz-=360*np.round(np.average(tz,weights=w+1e-3)/360); tz=liso(tz,3,w)*(1-w)+tz*w
        s['b'+l]=np.stack([desdobra(bf*G),ba*G,tz,do],1)
        v=qv(qm(it,R['clavicle'+m]),[1.,0,0]); s['o'+l]=np.stack([S*asin(v[:,2])*G,S*np.arctan2(v[:,1],v[:,0])*G],1)
        w=R['foot'+m]; x,y=qv(w,[1.,0,0]),qv(w,[0,1.,0]); g=np.arctan2(x[:,1],x[:,0]); pe=P['foot'+m]
        s['i'+l]=np.stack([S*pe[:,0],pe[:,1],np.maximum(0,pe[:,2]-c.pe0),desdobra(-S*g*G),np.arctan2(-y[:,2],y[:,1]*np.cos(g)-y[:,0]*np.sin(g))*G],1)
        d=qv(iq,un(P['calf'+m]-P['thigh'+m])); ab=asin(S*d[:,0]); fr=np.arctan2(d[:,1],-d[:,2]); e=qv(iq,un(P['foot'+m]-P['calf'+m])); e=qv(eixo(1,S*ab),qv(eixo(0,-fr),e)); do=acos(-e[:,2]); to=-S*np.arctan2(e[:,0],-e[:,1]); w=suave(10,40,do*G); to=np.radians(np.clip(desdobra(to*G),-60,60))*w
        pr=qm(q,qm(eixo(0,fr),qm(eixo(1,-S*ab),qm(eixo(2,-S*to),eixo(0,-do))))); y=qv(qi(pr),qv(R['foot'+m],[0,1.,0])); s['p'+l]=np.stack([fr*G,ab*G,to*G,do*G,np.arctan2(-y[:,2],y[:,1])*G],1)
        s['n'+l]=(1-suave(26,48,pe[:,2]-c.pe0))[:,None]
    for k in s:
        for j in range(s[k].shape[1]):
            v=s[k][:,j]
            if j==4 and k[0] in 'pi': s[k][:,j]=liso(np.clip((v-20+180)%360-160,-25 if k[0]=='p' else -40,62 if k[0]=='p' else 75),max(macio,1.)); continue # o pé: o marcador da ponta salta quando a perna chicoteia
            if k[0]!='n' and not(k=='q' and j<3) and not(k[0]=='i' and j<3): v=desdobra(v); v=v-360*np.round(v.mean()/360)
            s[k][:,j]=liso(v,macio)
    return s
def abre(arq):
    c=Clipe(arq); z=np.minimum(c.p['foot_l'][:,2],c.p['foot_r'][:,2]); c.pe0=float(np.percentile(z,8)); return c
def vira(s):
    r=dict(s); q=s['q'].copy(); q[:,[0,4,5,6]]*=-1; r['q']=q
    for k in 'tc': v=s[k].copy(); v[:,1:]*=-1; r[k]=v
    for k in 'obpin': r[k+'d'],r[k+'e']=s[k+'e'],s[k+'d']
    return r
def linhas(s): return np.concatenate([s[k] for k in INTEIRA],1)
def soltas(M):
    r={};j=0
    for k in INTEIRA: r[k]=M[:,j:j+TAM[k[0]]].copy(); j+=TAM[k[0]]
    return r
def pose(M,i):
    """um quadro, do jeito que o boneco.py desenha"""
    s=soltas(M[i:i+1]); r={k:list(v[0]) for k,v in s.items() if k[0]!='n'}; r['pld']=float(s['nd'][0,0]); r['ple']=float(s['ne'][0,0]); return {k:r[k] for k in ('q','t','c','od','oe','bd','be','pd','pe','id','ie','pld','ple')}
MEMBRO={'handR':('hand','r'),'handL':('hand','l'),'foreR':('lowerarm','r'),'foreL':('lowerarm','l'),'footR':('foot','r'),'footL':('foot','l'),'shinR':('calf','r'),'shinL':('calf','l')}
def golpe(c,bate,fonte,membro,antes=.4,depois=.45,ritmo=1.,mira=0.,anda=.25,macio=.6):
    """corta um golpe: o membro da captura (fonte) aponta para a frente no impacto e, se for do outro lado, o corpo todo é espelhado"""
    o,l=MEMBRO[fonte]; L=MEMBRO[membro][1]; i=int(round(bate*c.fps)); d=c.p[f'{o}_{l}'][i]-c.p['pelvis'][i]; rumo=np.arctan2(-d[0],d[1])*G
    a=max(0,bate-antes*ritmo); b=min(c.dur-.07,bate+depois*ritmo); n=max(2,int(round((b-a)/ritmo*30))+1); t=(np.linspace(a,b,n)*c.fps).astype(int)
    f=qv(c.r['pelvis'][t],[0,1.,0]).mean(0)+qv(c.r['spine_05'][t],[0,1.,0]).mean(0); base=np.arctan2(-f[0],f[1])*G
    s=trecho(c,a,b,olha=base-rumo+mira,anda=anda,ritmo=ritmo,macio=macio)
    return (vira(s) if l!=L else s),(bate-a)/ritmo

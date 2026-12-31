# lê um GLB da Quaternius (esqueleto com os nomes do boneco do Unreal) e devolve cada animação do jeito que o conv.py da pasta cmu espera: lugar e giro de cada junta, a 30 por segundo, no espaço das contas do jogo (X esquerda, Y frente, Z cima)
import json, os, struct, sys
import numpy as np
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','cmu'))
from bvh import qm, qi, qv
JUNTAS=['pelvis','spine_05','neck_01','head']+[o+l for l in('_l','_r') for o in('clavicle','upperarm','lowerarm','hand','thigh','calf','foot','ball')]
NOME={'spine_05':'spine_03','head':'Head'}
# o pacote 1, na cópia que vem com o ozz-animation, tem os nomes do Rigify
RIGIFY={'root':'root','pelvis':'DEF-hips','spine_05':'DEF-spine.003','neck_01':'DEF-neck','head':'DEF-head'}|{a+l:f'DEF-{b}.{m}' for l,m in(('_l','L'),('_r','R')) for a,b in(('clavicle','shoulder'),('upperarm','upper_arm'),('lowerarm','forearm'),('hand','hand'),('thigh','thigh'),('calf','shin'),('foot','foot'),('ball','toe'))}
def deMatriz(m):
    """giro de uma matriz 3x3, sem a escala"""
    m=m/np.linalg.norm(m,axis=0); t=np.trace(m)
    if t>0: s=2*np.sqrt(t+1); q=[(m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,s/4]
    else:
        i=int(np.argmax(np.diag(m))); j,k=(i+1)%3,(i+2)%3; s=2*np.sqrt(1+m[i,i]-m[j,j]-m[k,k]); q=[0]*4; q[i]=s/4; q[j]=(m[j,i]+m[i,j])/s; q[k]=(m[k,i]+m[i,k])/s; q[3]=(m[k,j]-m[j,k])/s
    return np.array(q)/np.linalg.norm(q)
class Pacote:
    def __init__(s,arq):
        b=open(arq,'rb').read(); o=12
        while o<len(b):
            n,t=struct.unpack_from('<II',b,o); d=b[o+8:o+8+n]; o+=8+n
            if t==0x4E4F534A: s.j=json.loads(d)
            else: s.bin=d
        s.nos=s.j['nodes']; s.pai={f:i for i,n in enumerate(s.nos) for f in n.get('children',[])}; s.I={n.get('name'):i for i,n in enumerate(s.nos)}
        pele=s.j['skins'][0]; M=s.acesso(pele['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1); rep={s.nos[i]['name']:np.linalg.inv(m) for i,m in zip(pele['joints'],M)}
        s.nome=RIGIFY if 'DEF-hips' in s.I else NOME
        s.p0={k:rep[s.nome.get(k,k)][:3,3] for k in JUNTAS+['root']}; s.r0={k:deMatriz(rep[s.nome.get(k,k)][:3,:3]) for k in JUNTAS+['root']}
        s.clipes={a['name'].split('|')[-1]:a for a in s.j['animations']}
    def acesso(s,i):
        a=s.j['accessors'][i]; v=s.j['bufferViews'][a['bufferView']]; n={'SCALAR':1,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]; assert a['componentType']==5126
        return np.frombuffer(s.bin,'<f4',a['count']*n,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(a['count'],n).astype(float)
class Clipe:
    """raiz: 'fica' tira o passeio da raiz (quem anda é o lutador); 'anda' deixa"""
    def __init__(s,pac,nome,raiz='fica'):
        a=pac.clipes[nome]; T=[pac.acesso(x['input'])[:,0] for x in a['samplers']]; ini=min(t[0] for t in T); s.dur=max(t[-1] for t in T)-ini; s.n=int(round(s.dur*30))+1; s.fps=30.; t=ini+np.arange(s.n)/30; faixa={}
        for c in a['channels']:
            x=a['samplers'][c['sampler']]; k,v=pac.acesso(x['input'])[:,0],pac.acesso(x['output']); q=c['target']['path']
            if q=='rotation':
                v=v.copy()
                for i in range(1,len(v)):
                    if (v[i]*v[i-1]).sum()<0: v[i]*=-1
            y=np.stack([np.interp(t,k,v[:,j]) for j in range(v.shape[1])],1); faixa[c['target']['node'],q]=y/np.linalg.norm(y,axis=1,keepdims=True) if q=='rotation' else y
        G={}
        def no(i):
            if i in G: return G[i]
            d=pac.nos[i]; f=lambda q,p:faixa.get((i,q),np.tile(np.array(d.get(q,p),float),(s.n,1))); P,R,E=f('translation',[0,0,0]),f('rotation',[0,0,0,1]),f('scale',[1,1,1])
            if i in pac.pai: PP,PR,PE=no(pac.pai[i]); G[i]=(PP+qv(PR,P*PE),qm(PR,R),PE*E)
            else: G[i]=(P,R,E)
            return G[i]
        # a raiz: só o quanto ela saiu do repouso
        rp,rr,_=no(pac.I['root']); giro=qm(rr,qi(pac.r0['root'])); O=pac.p0['root']; s.raiz=rp-O
        tira=lambda v:qv(qi(giro),v-rp)+O if raiz=='fica' else v; tiraq=lambda q:qm(qi(giro),q) if raiz=='fica' else q
        k=-1. if pac.nome is RIGIFY else 1. # essa cópia olha para trás
        troca=lambda v:v[...,[0,2,1]]*np.array([k,k,1]); tq=lambda q:np.stack([-k*q[...,0],-k*q[...,2],-q[...,1],q[...,3]],-1)
        s.p={k:troca(tira(no(pac.I[pac.nome.get(k,k)])[0])) for k in JUNTAS}; s.r={k:tq(qm(tiraq(no(pac.I[pac.nome.get(k,k)])[1]),qi(pac.r0[k]))) for k in JUNTAS}; s.p0={k:troca(pac.p0[k]) for k in JUNTAS}
        L=lambda a,b:np.linalg.norm(s.p0[a]-s.p0[b]); s.esc=82/(L('calf_r','thigh_r')+L('foot_r','calf_r')); s.raiz=troca(s.raiz)*s.esc
        s.chao=-0.; s.pe0=s.p0['foot_r'][2]*s.esc # o chão do pacote é a altura zero; a do tornozelo, a do repouso
        for k in s.p: s.p[k]=s.p[k]*s.esc

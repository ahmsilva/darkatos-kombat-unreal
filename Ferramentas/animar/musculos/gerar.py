# A musculatura de um lutador: simula a carne em volta dos ossos (carne.py) em 16 posicoes de braco e 2 de cotovelo e guarda a diferenca para a pele comum, como formas que o jogo mistura conforme a pose.
#   uv run --no-project --with numpy --with scipy --with numba --with pillow python Ferramentas/animar/musculos/gerar.py Raff [pasta das fotos de conferencia]
# Sai: Fonte/Musculos/<quem>.bin (o osso do deltoide, os pesos e as formas; quem poe no modelo e importar.py musculos=<quem>) e Content/Dados/musculos/<quem>.json (em que pose cada forma aparece; quem le e DKMusculo.cpp)
import os; os.environ.setdefault('NUMBA_NUM_THREADS','2'); os.environ.setdefault('OPENBLAS_NUM_THREADS','1')
import sys,json,struct,time,pickle,numpy as np; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from corpo import *; from carne import *
from multiprocessing import Pool
# ombro sobe, ombro frente, braco frente, abre, torce (os numeros de movimentos.json); escolhidas para que toda pose do jogo fique perto de alguma
POSES=[(14,28,161,36,-45),(10,10,112,-12,40),(10,4,70,68,-30),(4,-34,-52,44,6),(12,28,112,40,72),(8,-6,90,8,-24),(-6,20,51,1,86),(4,10,34,6,-34),(18,0,170,5,15),(0,0,60,16,26),(4,-16,-14,80,0),(14,26,115,23,-34),(14,-8,-22,24,24),(12,0,0,145,0),(4,0,88,8,12),(6,0,18,104,10)]
CONFERE=[(18,0,150,12,10),(6,0,110,20,0),(6,0,20,120,10),(0,0,40,30,40)]; COTOVELO=(80,140); PARADO=(0,0,0,32,0,22)
CINTO={'Boris':(116,148),'Lee':(112,146)} # a faixa amarrada e o colete grosso: no flanco, de cima para baixo, as formas somem aos poucos
def quat(M): K=np.array([[M[0,0]-M[1,1]-M[2,2],0,0,0],[M[0,1]+M[1,0],M[1,1]-M[0,0]-M[2,2],0,0],[M[0,2]+M[2,0],M[1,2]+M[2,1],M[2,2]-M[0,0]-M[1,1],0],[M[2,1]-M[1,2],M[0,2]-M[2,0],M[1,0]-M[0,1],M.trace()]])/3; w,v=np.linalg.eigh(K); return v[:,-1]
def giro(q): x,y,z,w=q/np.linalg.norm(q); return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
MEIO=np.array([.47,-.17,0,.866]); MEIO/=np.linalg.norm(MEIO) # o meio do que um braco alcanca (na esquerda; na direita, espelhado). O sinal do quaternio sai daqui: passar de 180 graus nao vira o musculo do avesso
def do_braco(c,G,l): q=quat(G[c.I[l+'Shoulder']].T@G[c.I[l+'Arm']]); m=MEIO*(1 if l=='Left' else np.array([1,-1,-1,1])); return q if q@m>=0 else -q
def musculos(c,b,cot):
    at=[]; I,H=c.I,c.H; raise_=np.clip((max(abs(b[2]),b[3])-40)/110,0,1); junta_=np.clip(b[2]/90,0,1)*np.clip((40-b[3])/50,0,1)
    for l,s in(('Left',1),('Right',-1)):
        a,f,o=H[I[l+'Arm']],H[I[l+'ForeArm']],H[I[l+'Shoulder']]; d=f-a; X=np.array([s,0,0.]); Y=np.array([0,1.,0]); Z=np.array([0,0,1.])
        for y in(-4,0,4): at.append((a+Y*y*.9+Z*5,a+d*.5+X*3+Y*y*.5,4.5,.20*raise_))
        at.append((o+Z*8,a+Z*6-X*3,4.5,.16*raise_)); at.append((np.array([s*3,a[1]+10,a[2]-13]),a+d*.22+Y*3,6,.18*junta_))
        k=np.clip((cot-25)/110,0,1); at.append((a+d*.25+Y*3,a+d*1.0+Y*2.5,4.5,.24*k))
    return at
def caminho(c,b,n=8): r=np.array(PARADO,float); b=np.array(b,float); return [c.pose(b={l:tuple(r+(b-r)*k/n) for l in('Left','Right')}) for k in range(1,n+1)]
def flanco(c,quem,P,W):
    """quanto a musculatura vale em cada ponto: menos na roupa do flanco de quem esta em CINTO, tudo no braco"""
    if quem not in CINTO: return np.ones(len(P))
    return np.maximum(ss(*CINTO[quem],P[:,2]),ss(.4,.8,W[:,[i for i,n in enumerate(c.N) if 'Arm' in n or 'Hand' in n]].sum(1)))
def novos_pesos(c,P,W,vale=1.):
    """o deltoide fica com o que o braco e o tronco dividiam meio a meio: ele gira metade do caminho, e nenhum ponto e mais a media de dois lados opostos"""
    W=np.concatenate([W,np.zeros((len(W),2),np.float32)],1).astype(float); n=len(c.N)
    for k,l in enumerate(('Left','Right')):
        A=[c.I[l+x] for x in('Arm','ArmTwist') if l+x in c.I]; T=[c.I[x] for x in('Spine','Spine1','Spine2','Neck',l+'Shoulder',l+'Ombreira') if x in c.I]; a=W[:,A].sum(1); t=W[:,T].sum(1); m=a*t/np.maximum(a+t,1e-9); m=np.where(a+t>0,np.minimum(2*m,np.minimum(a,t)),0)*vale # minimo dos dois, sem quina
        W[:,A]*=(1-m/np.maximum(a,1e-9))[:,None]; W[:,T]*=(1-m/np.maximum(t,1e-9))[:,None]; W[:,n+k]+=2*m
    i=np.argsort(-W,axis=1)[:,:4]; v=np.take_along_axis(W,i,1); v=np.round(v/v.sum(1)[:,None]*255); v[:,0]+=255-v.sum(1); N=np.zeros_like(W); np.put_along_axis(N,i,v/255,1); return N,i,v.astype(np.uint8)
def ossos(c,G,L):
    """os ossos da pose e mais os dois deltoides"""
    g,t=[G],[L]
    for l in('Left','Right'): q=do_braco(c,G,l); h=giro(q+np.array([0,0,0,1.])); g.append((G[c.I[l+'Shoulder']]@h)[None]); t.append(L[c.I[l+'Arm']][None])
    return np.concatenate(g),np.concatenate(t)
def veste(H,G,L,P,W):
    M=np.einsum('ni,ijk->njk',W,G); return np.einsum('njk,nk->nj',M,P)+W@(L-np.einsum('ijk,ik->ij',G,H)),M
def simula(t):
    q,b,cot=t; c=Corpo(f'Fonte/Modelos/SK_{q}.glb'); s=Carne(c,1.9); u=np.nonzero(s.ok)[0]; cam=caminho(c,tuple(b)+(cot,)); Q=s.resolve(cam,musculos(c,b,cot),6,30); v,F=s.leva(Q,c.P[c.um][u],c.W[c.um][u]); vol=np.linalg.det(np.stack([Q[s.T[:,k]]-Q[s.T[:,0]] for k in(1,2,3)],2)).sum()/6/s.V.sum(); return v.astype(np.float32),F.astype(np.float32),float(vol)
def pesos_das_formas(C,A,q): return np.clip(C.T@np.linalg.norm(A-q,axis=1),0,1)
if __name__=='__main__':
    quem=sys.argv[1]; fotos=sys.argv[2] if len(sys.argv)>2 else None; t0=time.time(); c=Corpo(f'Fonte/Modelos/SK_{quem}.glb'); s=Carne(c,1.9); u=np.nonzero(s.ok)[0]; P=c.P[c.um][u]; W0=c.W[c.um][u].astype(float); n=len(c.N)
    tarefas=[(quem,b,22) for b in POSES]+[(quem,PARADO[:5],x) for x in COTOVELO]+([(quem,b,60) for b in CONFERE] if fotos else [])
    guarda=os.environ.get('DK_GUARDA') # pasta onde a simulacao fica guardada: para acertar mascaras sem simular de novo
    if guarda and os.path.exists(f'{guarda}/{quem}.pkl'): R_=pickle.load(open(f'{guarda}/{quem}.pkl','rb'))
    else:
        with Pool(int(os.environ.get('DK_JUNTOS','5'))) as po: R_=po.map(simula,tarefas,1)
        if guarda: pickle.dump(R_,open(f'{guarda}/{quem}.pkl','wb'))
    print(quem,'nos',len(s.X),'pele',len(P),'volume',[round(r[2],2) for r in R_],round(time.time()-t0),'s',flush=True)
    fl=flanco(c,quem,P,W0); W,ib,vb=novos_pesos(c,P,W0,fl); H=np.concatenate([c.H,c.H[[c.I['LeftArm'],c.I['RightArm']]]]); a,f=c.H[c.I['LeftArm']],c.H[c.I['LeftForeArm']]; humero=np.zeros(len(P)); d=f-a
    for l,sg in(('Right',-1),('Left',1)): a,d=c.H[c.I[l+'Arm']],c.H[c.I[l+'ForeArm']]-c.H[c.I[l+'Arm']]; bw=W0[:,[c.I[l+x] for x in('Arm','ForeArm','Hand','ArmTwist','ForeArmTwist') if l+x in c.I]].sum(1); humero=np.where((P[:,0]*sg>0)&(bw>.3),(P-a)@d/(d@d),humero)
    duro=np.ones(len(P)) if not c.emblema else 1-ss(0,3,P[:,1]-np.median(P[:,1]))*(1-ss(a[0]*.66,a[0]*.95,abs(P[:,0])))*ss(a[2]-30,a[2]-25,P[:,2])*(1-ss(a[2]+3,a[2]+8,P[:,2])) # o escudo do peito nao estica
    duro=duro*fl
    lado=ss(-4,4,P[:,0]); formas=[]; nomes=[]; quem_d={'Left':[],'Right':[]}
    for l in quem_d: quem_d[l].append(np.array([0,0,0,1.]))
    for k,(t,(v,F,_)) in enumerate(zip(tarefas[:len(POSES)+len(COTOVELO)],R_)):
        G,L=caminho(c,tuple(t[1])+(t[2],))[-1]; Go,Lo=ossos(c,G,L); B,M=veste(H,Go,Lo,P,W); cot=k>=len(POSES); MtM=np.einsum('nji,njk->nik',M,M)+np.eye(3)*.012; De=np.einsum('nij,nj->ni',np.linalg.inv(MtM),np.einsum('nji,nj->ni',M,v-B)); tam=np.linalg.norm(De,axis=1); De*=(np.minimum(tam,14)/np.maximum(tam,1e-9))[:,None]
        # a normal: o giro que, depois do osso, deixa a pele virada como a carne ficou
        K=np.einsum('nij,njk->nik',np.linalg.inv(MtM),np.einsum('nji,njk->nik',M,np.linalg.inv(F.astype(float)).transpose(0,2,1))); U,_,Vt=np.linalg.svd(K); U[:,:,2]*=np.sign(np.linalg.det(U@Vt))[:,None]; Ro=U@Vt; an=np.arccos(np.clip((np.trace(Ro,axis1=1,axis2=2)-1)/2,-1,.999999)); ei=np.stack([Ro[:,2,1]-Ro[:,1,2],Ro[:,0,2]-Ro[:,2,0],Ro[:,1,0]-Ro[:,0,1]],1)/(2*np.sin(an)+1e-9)[:,None]*np.minimum(an,1.9)[:,None]
        onde=ss(.2,.5,humero) if cot else (1-ss(.45,.85,humero))*duro
        for l,w in(('Left',lado),('Right',1-lado)): z=(onde*w)[:,None]; formas.append((De*z,ei*z)); nomes.append(f'Musculo_{"Cotovelo" if cot else "Ombro"}{k-len(POSES) if cot else k}_{l}'); 
        if not cot:
            for l in quem_d: quem_d[l].append(do_braco(c,G,l))
    A={l:np.array(q) for l,q in quem_d.items()}; C={l:np.linalg.inv(np.linalg.norm(q[:,None]-q[None],axis=2)) for l,q in A.items()} # em cada amostra, so a forma dela
    def dobra(G,L,l): a,b,m=[L[c.I[l+x]] for x in('Arm','ForeArm','Hand')]; p,q=b-a,m-b; return float(np.degrees(np.arccos(np.clip(p@q/np.linalg.norm(p)/np.linalg.norm(q),-1,1))))
    graus=[dobra(*caminho(c,PARADO[:5]+(x,))[-1],'Left') for x in (PARADO[5],)+COTOVELO]; graus[0]=dobra(None,c.H,'Left')
    def mostra(G,L):
        Go,Lo=ossos(c,G,L); De=np.zeros_like(P)
        for l in('Left','Right'):
            w=pesos_das_formas(C[l],A[l],do_braco(c,G,l))[1:]; g=dobra(G,L,l); e=[np.interp(g,graus,(0,1,0)),np.interp(g,graus,(0,0,1))]
            for k,x in enumerate(list(w)+e): De+=formas[2*k+(l=='Right')][0]*x
        return veste(H,Go,Lo,P+De,W)[0]
    if fotos:
        os.makedirs(fotos,exist_ok=True); cor=c.cor(); fs=[]
        for t,(v,F,_) in zip(tarefas[-len(CONFERE):],R_[-len(CONFERE):]):
            G,L=caminho(c,tuple(t[1])+(t[2],))[-1]; B0=c.pele(G,L); N=mostra(G,L); perto=(humero<.6)&(np.linalg.norm(c.pele(G,L,P,W0.astype(np.float32))-v,axis=1)>.3); e=lambda x:round(float(np.sqrt((np.linalg.norm(x-v,axis=1)[perto]**2).mean())),2); print('  confere',t[1],'distancia da carne: antes',e(B0[c.um][u]),'cm, agora',e(N),'cm',flush=True)
            for X in(B0,N): Z=B0[c.um].copy(); Z[u]=X if len(X)==len(u) else X[c.um][u]; fs+=[foto(c,Z[c.ju],cor),foto(c,Z[c.ju],cor,180)]
        grava([fs[i+j] for i in range(0,len(fs),4) for j in(0,2,1,3)],f'{fotos}/{quem}.png',4)
    # grava: cabecalho em json, pontos, pesos e, por forma, so os pontos que ela move
    cab=dict(quem=quem,ossos=c.N+['LeftDeltoide','RightDeltoide'],formas=[]); blocos=[]; muda=np.abs(W[:,:n]-W0).max(1)>.004; toca=muda.copy()
    for De,ei in formas: toca|=np.linalg.norm(De,axis=1)>.02
    v=np.nonzero(toca)[0]; novo=-np.ones(len(P),int); novo[v]=np.arange(len(v)); cab['pontos']=len(v); blocos+=[P[v].astype('<f4').tobytes(),ib[v].astype(np.uint8).tobytes(),vb[v].tobytes(),muda[v].astype(np.uint8).tobytes()]
    for nm,(De,ei) in zip(nomes,formas): q=np.nonzero(np.linalg.norm(De,axis=1)>.02)[0]; e=max(abs(De[q]).max(),.01)/32000; cab['formas'].append(dict(nome=nm,n=len(q),escala=float(e))); blocos+=[novo[q].astype('<u4').tobytes(),np.round(De[q]/e).astype('<i2').tobytes(),np.round(ei[q]/2*32000).astype('<i2').tobytes()]
    j=json.dumps(cab,separators=(',',':')).encode(); j+=b' '*(-len(j)%4); os.makedirs('Fonte/Musculos',exist_ok=True); os.makedirs('Content/Dados/musculos',exist_ok=True); open(f'Fonte/Musculos/{quem}.bin','wb').write(b'DKMU'+struct.pack('<I',len(j))+j+b''.join(blocos))
    parte=dict(amostras={l:np.round(A[l],5).tolist() for l in A},contas={l:np.round(C[l],5).tolist() for l in C},cotovelo=[round(x,1) for x in graus]); [json.dump(parte,open(f'Content/Dados/musculos/{x}.json','w'),separators=(',',':')) for x in ((quem,'Lee6','Lee8') if quem=='Lee' else (quem,))] # os portoes tem a malha do Lee
    print(quem,'pronto:',len(v),'pontos,',len(nomes),'formas, maior',round(max(np.linalg.norm(x[0],axis=1).max() for x in formas),1),'cm,',round(os.path.getsize(f'Fonte/Musculos/{quem}.bin')/1e6,1),'MB,',round(time.time()-t0),'s')

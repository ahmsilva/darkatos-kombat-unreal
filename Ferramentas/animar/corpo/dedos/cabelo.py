# o cabelo do Dedos em mechas de fios. Quem chama é 13_rosto.py, com o modelo parado: metros, X para a esquerda dele, Y para trás, Z para cima.
# O cabelo esculpido do modelo é alisado, encolhe e vira só o fundo escuro. Por cima vão três camadas: raspado curto dos lados e da nuca, cachos no topo, penteados para trás, e fios soltos.
# Cada mecha é uma fita; os fios dela são desenhados por Ferramentas/materiais/cabelo.hlsl, a partir de U0 (de lado a lado, da raiz à ponta) e U1 (sorteio, quanto está por cima das outras: 0 fundo, 1 fora).
import numpy as np
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)

def alisa(P,I,quem,vezes):
    """tira os gomos: cada ponto vai para a média dos vizinhos; quem não é cabelo segura a beira"""
    _,g=np.unique(np.round(P*2e5),axis=0,return_inverse=True); g=g.ravel(); n=g.max()+1; c=np.bincount(g)[:,None]; X=np.zeros((n,3)); np.add.at(X,g,P); X/=c; sel=np.zeros(n,bool); sel[g[quem]]=True
    T=g[I]; E=np.unique(np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1),axis=0); E=E[E[:,0]!=E[:,1]]; E=E[sel[E].any(1)]; gr=np.bincount(E.ravel(),minlength=n)[:,None]
    for k in range(vezes):
        s=np.zeros((n,3)); np.add.at(s,E[:,0],X[E[:,1]]); np.add.at(s,E[:,1],X[E[:,0]]); X=np.where(sel[:,None],X+(s/np.maximum(gr,1)-X)*(.6 if k%2==0 or k>vezes*.8 else .6),X)
    f=np.cross(X[T[:,1]]-X[T[:,0]],X[T[:,2]]-X[T[:,0]]); N=np.zeros((n,3)); [np.add.at(N,T[:,k],f) for k in range(3)]; return X[g],un(N)[g]

class Casco:
    """a superfície lisa por onde as mechas correm"""
    def __init__(s,P,N): s.P,s.N=P,N
    def acha(s,q):
        pos=np.empty_like(q); nor=np.empty_like(q)
        for a in range(0,len(q),400):
            b=q[a:a+400]; d=((b[:,None]-s.P[None])**2).sum(2); k=np.argpartition(d,8,1)[:,:8]; dd=np.take_along_axis(d,k,1); w=1/(dd+4e-6); w/=w.sum(1)[:,None]; nor[a:a+400]=un((s.N[k]*w[...,None]).sum(1)); m=(s.P[k]*w[...,None]).sum(1); pos[a:a+400]=b-nor[a:a+400]*((b-m)*nor[a:a+400]).sum(1)[:,None]
        return pos,nor

topo=lambda p:np.maximum(ss(1.712,1.738,p[:,2])*(1-ss(.095,.130,p[:,1])*(1-ss(1.745,1.765,p[:,2]))),ss(-.040,-.062,p[:,1])*ss(1.688,1.700,p[:,2])*(1-ss(.055,.070,abs(p[:,0])))) # 1 no topo e na frente, 0 nos lados e na nuca
def rumo(p,n,s=None):
    """para onde o cabelo é penteado em cada ponto. Na frente ele sobe antes de deitar para trás: é o topete"""
    t=topo(p)[:,None]; lado=np.sign(p[:,:1]); x=p[:,:1]
    cima=np.concatenate([x*2.2,np.full_like(x,1.),np.full_like(x,.05)+1.5*np.maximum(-n[:,1:2]-.15,0)],1); costeleta=ss(-.02,-.05,p[:,1:2])
    baixo=np.concatenate([x*0,.62-.62*costeleta+0*x,-.85+0*x],1); nuca=ss(.06,.11,p[:,1:2]); baixo=baixo*(1-nuca)+np.concatenate([-x*1.2,x*0,np.full_like(x,-1.)],1)*nuca
    d=un(cima)*t+un(baixo)*(1-t); d=d-n*(d*n).sum(1)[:,None]; return un(d)

def faz(P,I,claro,rng):
    """P e I: a pele inteira; claro: a luz da foto em cada ponto. Devolve o fundo alisado, quem é cabelo e as fitas"""
    fora_dele=((P[:,1]<-.055)&(P[:,2]<1.70))|((P[:,1]>-.007)&(P[:,1]<.050)&((P[:,2]<1.648)|((P[:,2]<1.666)&(abs(P[:,0])>.079))))|((P[:,1]<=-.007)&(P[:,2]<1.668-1.40*(P[:,1]+.049))) # testa, orelha e o que está abaixo da costeleta
    cab=(claro<.30)&(P[:,2]>1.60)&~fora_dele; viz=cab.copy()
    for _ in range(3): t=viz[I].sum(1)>=2; viz2=np.zeros_like(viz); viz2[I[t]]=True; viz=viz|(viz2&(P[:,2]>1.60)&~fora_dele) # os buracos claros da foto também são cabelo
    testa=(P[:,2]>1.700)&(P[:,1]<-.02)&(P[:,2]>1.700); cab=viz|((P[:,2]>1.735)&(abs(P[:,0])<.12))|(testa&(P[:,1]<-.04)&(claro<.46)) # a foto tem a sombra dos cachos antigos pintada na testa
    MEIO=np.array([0,.02,1.665]); velho=cab|testa; liso,N=alisa(P,I,velho,90); alto=ss(1.715,1.775,liso[:,2]); proa=ss(-.035,-.085,liso[:,1])*ss(1.715,1.745,liso[:,2])
    liso=np.where(cab[:,None],liso-un(liso-MEIO)*(.0025+.0125*alto+.0060*proa)[:,None],liso)
    OVO=np.array([0,.012,1.680]); q=liso-OVO; r=np.linalg.norm(q/np.array([.084,.099,.092]),axis=1); puxa=.8*ss(1.722,1.758,liso[:,2])*cab; liso=OVO+q*(1+puxa*(1/np.maximum(r,.3)-1))[:,None]; liso,N=alisa(liso,I,velho,45) # menos cabelo: o volume esculpido desce até perto da cabeça, e o alto fica redondo como um crânio
    de_fora=un(liso-MEIO); vale=cab&((N*de_fora).sum(1)>.35); casco=Casco(liso[vale],N[vale])
    t=topo(liso)[:,None]; fundo=np.where(cab[:,None],liso-np.where(((N*de_fora).sum(1)>.35)[:,None],N,de_fora)*(.0012+.0028*t)-de_fora*.004*((N*de_fora).sum(1)<=.35)[:,None],liso) # o fundo encolhe para as mechas terem espessura
    T=I[cab[I].all(1)]; f=np.cross(liso[T[:,1]]-liso[T[:,0]],liso[T[:,2]]-liso[T[:,0]]); area=np.linalg.norm(f,axis=1)/2
    # só o que olha para fora: o esculpido tem dobras por dentro
    c=liso[T].mean(1); fora=(un(f)*un(c-np.array([0,.02,1.665]))).sum(1)>.35; T,area,c=T[fora],area[fora],c[fora]; print('LOG cabelo: pontos',int(cab.sum()),'área cm2',round(area.sum()*1e4),'de',c.min(0).round(3),'a',c.max(0).round(3))
    def semeia(n,peso):
        w=area*peso(c); q=rng.choice(len(T),n,p=w/w.sum()); u=rng.random((n,2)); u=np.where((u.sum(1)>1)[:,None],1-u,u); return np.einsum('ni,nij->nj',np.c_[1-u.sum(1),u],liso[T[q]])
    saida=[]
    def fitas(raiz,comp,larg,passos,sobe,onda,volta,fase,rola,des_l,des_n,fecha,fora_,jeito=None,afina=.35):
        """anda pelo casco a partir da raiz e solta uma fita. sobe: altura sobre o casco (n,passos); onda: tamanho do cacho em metros; volta: quantos cachos na mecha"""
        n=len(raiz); k=np.linspace(0,1,passos); p,nn=casco.acha(raiz); eixo=[p]; nor=[nn]; d=rumo(p,nn); d=un(d+jeito) if jeito is not None else d; dirs=[d]
        for j in range(1,passos):
            p,m=casco.acha(p+d*(comp/(passos-1))[:,None]); q=rumo(p,m); d=un(d*.45+q*.55+(jeito*.45 if jeito is not None else 0)); d=un(d-m*(d*m).sum(1)[:,None]); eixo.append(p); nor.append(m); dirs.append(d)
        E,Nn,Dd=np.stack(eixo,1),np.stack(nor,1),np.stack(dirs,1); L=un(np.cross(Dd,Nn)); a=(fase[:,None]+2*np.pi*volta[:,None]*k[None]); am=onda[:,None]*ss(0,.45,k)[None]*(1+.5*k[None])
        junto=1-fecha*k[None]**1.3
        E=E+L*((np.sin(a)-np.sin(fase)[:,None]*(1-k[None]))*am+des_l[:,None]*junto)[...,None]+Nn*(sobe+np.cos(a)*am*.75+des_n[:,None]*junto)[...,None]
        tg=un(np.gradient(E,axis=1)); la=un(np.cross(tg,Nn)); no_=un(np.cross(la,tg)); ro=(rola[:,None]+.5*np.sin(a*.5)*(onda[:,None]>.001))[...,None]; la=la*np.cos(ro)+no_*np.sin(ro)
        w=(larg[:,None]*(1-(1-afina)*k[None]**1.6)*(.75+.25*ss(0,.2,k))[None]/2)[...,None]; v=np.stack([E-la*w,E+la*w],2).reshape(n,-1,3); macia=un(Nn*.62+no_*.38); nv=np.stack([un(macia-la*.42),un(macia+la*.42)],2).reshape(n,-1,3)
        i=np.arange(passos-1)*2; f=np.concatenate([np.stack([i,i+1,i+3],1),np.stack([i,i+3,i+2],1)]); tri=(f[None]+np.arange(n)[:,None,None]*passos*2).reshape(-1,3)
        u0=np.stack([np.tile([0.,1.],(n,passos,1)),np.repeat(np.tile(k,(n,1))[...,None],2,2)],-1).reshape(-1,2); sorte=np.repeat(rng.random(n),passos*2); al=np.repeat(np.clip(fora_[:,None]*(.55+.45*k[None]),0,1).ravel(),2); saida.append((v.reshape(-1,3),tri,u0,np.stack([sorte,al],1),nv.reshape(-1,3),np.repeat(raiz,passos*2,0)))
    # 1. raspado dos lados e da nuca: fitas curtas, deitadas, em telhado
    n=1800; r=semeia(n,lambda q:(1-topo(q))**1.5+.02); alt=ss(1.60,1.73,r[:,2]); k=np.linspace(0,1,3)
    fitas(r,(.010+.014*alt)*rng.uniform(.8,1.2,n),rng.uniform(.0092,.0135,n),3,(.0002+(.0012+.0026*alt)[:,None]*np.sin(k*2.0)[None])*rng.uniform(.6,1.2,n)[:,None],rng.uniform(.0002,.0007,n),rng.uniform(.3,.7,n),rng.uniform(0,6.28,n),rng.normal(0,.16,n),np.zeros(n),np.zeros(n),0,rng.uniform(.35,1,n),jeito=rng.normal(0,.13,(n,3)))
    # 2. topo: cachos fechados. Cada mecha são três fitas mais cheias que giram juntas, como uma mola, e se fecham na ponta
    M=380; R=semeia(M,lambda q:topo(q)**1.2); frente=ss(-.045,-.085,R[:,1]); cam=rng.random(M); passos=13; k=np.linspace(0,1,passos)
    onda=rng.uniform(.0040,.0062,M); b=dict(comp=rng.uniform(.024,.036,M),onda=onda,volta=rng.uniform(1.7,2.6,M),fase=rng.uniform(0,6.28,M),jeito=rng.normal(0,.24,(M,3)))
    ergue=(onda*.62+.0008+.0040*cam+.0050*frente)[:,None]*ss(-.05,.30,k)[None]*(1-.25*ss(.6,1,k))[None]+(rng.random(M)<.20)[:,None]*(.004*k**3)[None]
    for j in range(3): fitas(R+rng.normal(0,.0014,(M,3)),b['comp']*rng.uniform(.84,1.05,M),rng.uniform(.0048,.0072,M),passos,ergue,b['onda'],b['volta'],b['fase']+rng.normal(0,.24,M),rng.normal(0,.40,M),rng.normal(0,.0019,M),rng.normal(0,.0011,M),.55,.25+.75*cam*rng.uniform(.7,1,M),jeito=b['jeito'],afina=.30)
    # 3. a frente: poucos cachos que caem na testa, do lado esquerdo dele
    M=8; R=semeia(M,lambda q:ss(-.060,-.080,q[:,1])*topo(q)*(1-ss(1.722,1.738,q[:,2]))*np.exp(-((q[:,0]-.022)/.016)**2)+1e-9); k=np.linspace(0,1,13)
    b=dict(comp=rng.uniform(.024,.036,M),onda=rng.uniform(.0044,.0062,M),volta=rng.uniform(1.6,2.3,M),fase=rng.uniform(0,6.28,M),jeito=np.stack([rng.normal(.35,.35,M),np.full(M,-2.4),rng.uniform(-3.4,-2.0,M)],1))
    for j in range(4): fitas(R+rng.normal(0,.0010,(M,3)),b['comp']*rng.uniform(.84,1.05,M),rng.uniform(.0042,.0064,M),13,(.0045*np.sin(np.clip(k*2.6,0,3.14))+.0035)[None]*np.ones((M,1)),b['onda'],b['volta'],b['fase']+rng.normal(0,.16,M),rng.normal(0,.5,M),rng.normal(0,.0020,M),rng.normal(0,.0010,M),.55,rng.uniform(.6,1,M),jeito=b['jeito'],afina=.25)
    # a linha da testa: fios finos que nascem um pouco abaixo do fundo e sobem, para a beira não ficar recortada
    n=260; r=semeia(n,lambda q:ss(-.030,-.050,q[:,1])*(1-ss(1.722,1.734,q[:,2]))+1e-6)+np.stack([rng.normal(0,.002,n),np.zeros(n),-rng.uniform(.0005,.0050,n)],1); k=np.linspace(0,1,4)
    fitas(r,rng.uniform(.012,.022,n),rng.uniform(.0052,.0085,n),4,(.0003+.0026*np.sin(k*2.2))[None]*rng.uniform(.6,1.3,n)[:,None],rng.uniform(.0006,.0022,n),rng.uniform(.5,1.3,n),rng.uniform(0,6.28,n),rng.normal(0,.25,n),np.zeros(n),np.zeros(n),0,rng.uniform(.5,1,n),jeito=rng.normal(0,.28,(n,3)))
    # 4. fios soltos, que quebram a silhueta (largura mínima legível para não gerar quad overshading)
    n=340; r=semeia(n,lambda q:.25+topo(q)); t=topo(r); k=np.linspace(0,1,5)
    fitas(r,(.012+.026*t)*rng.uniform(.6,1.2,n),np.full(n,.00038),5,((.0015+.0060*t)*rng.uniform(.5,1.5,n))[:,None]*ss(-.1,.6,k)[None]+(rng.random(n)*t)[:,None]*(.006*k**2)[None],.0045*t*rng.random(n)+.0003,rng.uniform(1.0,2.6,n),rng.uniform(0,6.28,n),np.zeros(n),np.zeros(n),np.zeros(n),0,np.ones(n),jeito=rng.normal(0,.35,(n,3)),afina=.3)
    v,tri,u0,u1,nn,rz=[],[],[],[],[],[]; tot=0
    for a in saida: v.append(a[0]); tri.append(a[1]+tot); u0.append(a[2]); u1.append(a[3]); nn.append(a[4]); rz.append(a[5]); tot+=len(a[0])
    return fundo,cab,velho,dict(p=np.concatenate(v),i=np.concatenate(tri),u=np.concatenate(u0),v=np.concatenate(u1),n=np.concatenate(nn),raiz=np.concatenate(rz))

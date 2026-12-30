# Capturas de gente de verdade (CMU Graphics Lab Motion Capture Database, mocap.cs.cmu.edu, uso livre) para o Raff e o Raff Lendário. Só entra gravação de gente lutando ou fazendo força: imitação de bicho (120_02, gorila) e de brutamontes (137_41) não combina com ele.
# Os BVH não ficam no projeto (116 MB): vêm de https://github.com/una-dinosauria/cmu-mocap, na pasta data/<pessoa>/<pessoa>_<tomada>.bvh.
# Grava em Content/Dados: reacoes.json (a guarda do Raff e a transformação), capturas_golpes.json (os golpes; "@raff", "@dedos", "@boris" e "@marcao" só valem para o dono do nome) e passadas.json (a caminhada para a frente).
# Uso, da raiz do projeto: python -I Ferramentas/animar/cmu/montar.py <pasta dos bvh> [so_ver]
import sys, os, json, re
AQUI=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,AQUI)
import numpy as np, conv
from conv import suave, liso, INTEIRA, TAM
PASTA=sys.argv[1]; FPS=30; MOV=json.load(open('Content/Dados/movimentos.json',encoding='utf-8')); _c={}
def clipe(n):
    if n not in _c: _c[n]=conv.abre(f'{PASTA}/{n}.bvh')
    return _c[n]
# ---------- poses feitas à mão, no mesmo formato
def pose(nome):
    p=MOV['poses'][nome]; r=pose(p['de']) if 'de' in p else {k:np.zeros(TAM[k[0]]) for k in INTEIRA}; r={k:v.copy() for k,v in r.items()}
    for k,v in p.items():
        if k in r and k[0]!='n': r[k][:len(v)]=v
        if k in('id','ie'): r['n'+k[1]]=np.ones(1)
        if k in('pd','pe') and 'i'+k[1] not in p: r['n'+k[1]]=np.zeros(1)
    return r
def seq(nome,t0,n):
    """a sequência feita à mão, amostrada a 30 por segundo"""
    K=MOV['sequencias'][nome]; T=[k[0] for k in K]; P=[pose(k[1]) for k in K]
    for k,p in zip(K,P):
        if len(k)>2: p['q'][4]+=k[2]
    r={k:np.zeros((n,TAM[k[0]])) for k in INTEIRA}
    for i in range(n):
        t=t0+i/FPS; j=int(np.clip(np.searchsorted(T,t,'right')-1,0,len(T)-1)); m=min(j+1,len(T)-1); u=suave(0,1,(t-T[j])/max(.001,T[m]-T[j])) if m>j else 0
        for k in r: r[k][i]=P[j][k]*(1-u)+P[m][k]*u
    return r
def parada(nome,n): p=pose(nome); return {k:np.tile(v,(n,1)) for k,v in p.items()}
def dif(s): return {k:v-v.mean(0) for k,v in s.items()}
def mistura(a,b,w,quais=INTEIRA): # w: 0 fica a, 1 fica b (número ou um por quadro)
    w=np.asarray(w,float); w=w[:,None] if w.ndim else w; return {k:a[k]*(1-w)+b[k]*w if k in quais else a[k].copy() for k in a}
def soma(a,d,g): return {k:a[k]+d[k]*g.get(k,g.get(k[0],0)) if k[0]!='n' else a[k].copy() for k in a}
def corta(s,a,b): return {k:v[a:b] for k,v in s.items()}
def emenda(s,m):
    """fecha o ciclo: os m quadros que sobram no fim se misturam aos primeiros"""
    n=len(s['q'])-m; w=suave(0,1,np.arange(m)/m)[:,None]; r={}
    for k,v in s.items(): x=v[:n].copy(); x[:m]=v[n:n+m]*(1-w)+v[:m]*w; r[k]=np.concatenate([x,x[:1]])
    return r
def trava(s,mx=14):
    for k in('q',): s[k][:,:2]=np.clip(s[k][:,:2],-mx,mx)
    return s
TRONCO=('t','c','od','oe'); BRACO=('bd','be')
# ---------- guarda: o descanso, a pose no ar e a guarda da forma lendária são feitos à mão (repouso_, paira_ e guarda_lendario), para ele ficar firme e imponente. Aqui o desenho da pose é o nosso, o balanço, o peso e a respiração são da captura
def guarda(molde,tomada,a,b,solta,g,macio=2.2):
    m=18; s=conv.trecho(clipe(tomada),a,b+m/FPS,reto=False,macio=macio); n=len(s['q']); base=parada(molde,n); med={k:np.tile(v.mean(0),(n,1)) for k,v in s.items()}
    base=mistura(base,med,solta,BRACO); d=dif(s); d={k:28*np.tanh(v/28) if k[0]!='q' else 12*np.tanh(v/12) for k,v in d.items()}; return emenda(soma(base,d,g),m)
sai={}
sai['Guarda_raff']=guarda('guarda_raff','14_02',8.6,12.2,.45,dict(q=.8,t=.8,c=.35,o=.8,b=.75))
FORA=('Repouso_raff','Guarda_lendario','Repouso_lendario','Choro') # as que já estiveram no arquivo e saíram
# ---------- a transformação, de ponta a ponta (tempos lenda... de regras.json)
R=json.load(open('Content/Dados/regras.json',encoding='utf-8')); R=R.get('regras',R); Vaza,Grito,Coluna,Troca,Estouro=(R[k] for k in('lendaVaza','lendaGrito','lendaColuna','lendaTroca','lendaEstouro')); FIM=Estouro+2.6
def transforma():
    n=int(FIM*FPS)+1; T=np.arange(n)/FPS; fatia=lambda a,b:(int(round(a*FPS)),int(round(b*FPS))); X=int(.35*FPS) # X: quanto uma parte entra na outra
    tudo={k:np.zeros((n,TAM[k[0]])) for k in INTEIRA}
    def poe(s,a,entra=X):
        i=int(round(a*FPS)); m=min(len(s['q']),n-i); w=np.ones(m); w[:entra]=suave(0,1,np.arange(entra)/max(1,entra)); w=w[:,None]
        for k in tudo: tudo[k][i:i+m]=tudo[k][i:i+m]*(1-w)+s[k][:m]*w
    # a dor: as mãos sobem para a cabeça e o corpo se dobra. O tronco e os braços são de quem chora; as pernas cedem como na pose
    s=conv.trecho(clipe('79_72'),.2,.2+Vaza+.6,reto=False,macio=1.); m=len(s['q']); base=seq('lenda_dor',0,m); d=dif(s); a=mistura(base,s,.85,TRONCO+BRACO); a['t']=a['t']*.8; a['q']=base['q']*np.array([1,1,1,.55,1,1,1])+d['q']*np.array([1.5,1.5,1,1.2,2.5,2,0]); a['c'][:,0]*=.75; a['c'][:,1:]+=d['c'][:,1:]*.8; poe(a,0,0)
    # a energia vaza: de pé, dobrado sobre a força que quer sair; o tremor do corpo é o de quem contrai tudo
    m=int((Grito-Vaza+.5)*FPS)+1; base=seq('lenda_vaza',0,m); d=dif(conv.trecho(clipe('79_94'),2.,2.+(m-1)/FPS,reto=False,macio=1.4)); poe(soma(base,{k:12*np.tanh(v/12) for k,v in d.items()},dict(q=.4,t=.7,c=.5,o=.9,b=.4)),Vaza-.1)
    # o grito: abre de uma vez e fica; o esforço que passa pelo corpo é o de quem faz força de verdade
    m=int((Troca-Grito+.1)*FPS)+1; base=seq('lenda_grito',0,m); d=dif(conv.trecho(clipe('79_94'),2.6,2.6+(m-1)/FPS,reto=False,macio=1.6)); g=suave(.25,.9,np.arange(m)/FPS)[:,None]
    t=lambda v,l:l*np.tanh(v/l)*g; base=soma(base,{k:t(d[k],14) for k in d},dict(q=.5,t=.9,c=.7,o=1.,b=.55)); poe(base,Grito,4)
    # o rosto novo: em pé, de cabeça baixa; ergue o rosto e abre o peito e os braços, de punhos fechados e palmas para cima (o giro do pulso é do jogo), respirando fundo
    m=int((Estouro-Troca)*FPS)+1; base=seq('lenda_revela',0,m); f=np.sin(np.arange(m)/FPS*2.6); base['t'][:,0]-=2.6*f; base['c'][:,0]+=2.*f; base['od'][:,0]+=2.4*f; base['oe'][:,0]+=2.4*f; poe(base,Troca,0)
    # o rugido, já na pose dele, e a pose parada
    m=int(2.6*FPS)+1; base=seq('lenda_ruge',0,m); d=dif(conv.trecho(clipe('79_94'),4.6,4.6+(m-1)/FPS,reto=False,macio=1.4)); f=(1-suave(.9,1.5,np.arange(m)/FPS))[:,None]; base=soma(base,{k:12*np.tanh(v/12)*f for k,v in d.items()},dict(q=.6,t=.9,c=.6,o=1.,b=.6))
    poe(base,Estouro,2)
    corte=int(round(Troca*FPS))
    for k in tudo:
        for j in range(tudo[k].shape[1]): tudo[k][:corte,j]=liso(tudo[k][:corte,j],.7)
    return tudo
sai['Lenda_Transforma']=transforma()
# ---------- golpes: tomada, segundo do impacto, membro da captura, membro do golpe, quanto exagera o corpo
GOLPES={
 'cruzado@raff':('14_01',6.64,'handR','handR',1.1),'corpo@raff':('13_17',10.97,'handR','handR',1.),'garra@raff':('13_17',2.02,'handR','handR',1.05),'diretao@raff':('14_01',37.39,'handR','handL',1.1),
 'ganchao@raff':('14_02',34.02,'handR','handR',1.1),'porCima@raff':('14_02',15.0,'handR','handR',1.1),'bicuda@raff':('141_14',3.54,'footR','footR',1.),'sola@raff':('143_24',5.12,'footR','footR',1.),
 'solaco@raff':('141_14',2.21,'footR','footR',1.1),'joelhao@raff':('135_04',4.7,'shinL','shinR',1.,'volta'),'joelhaco@raff':('135_04',4.7,'shinL','shinR',1.15,'volta'),'voadora@raff':('75_16',1.93,'footR','footR',1.),
 'rompe':('14_02',15.0,'handR','handR',1.2),'naCara':('14_01',23.75,'handR','handR',1.2),'gigante':('17_10',18.02,'handR','handL',1.1),'erupcao':('14_01',19.31,'handR','handR',1.25),'enterra':('13_17',2.02,'handR','handR',1.2),
 'mundo':('13_17',10.97,'handR','handL',1.15),'lariat':('17_10',18.04,'handR','foreR',1.1),'coice':('141_14',2.95,'footL','footL',1.1),'colosso':('141_14',2.21,'footR','footR',1.2),
 'jbruto':('135_04',4.7,'shinL','shinR',1.15,'volta'),'jcolosso':('135_04',4.7,'shinL','shinR',1.25,'volta'),'jvoador':('75_16',1.9,'footR','shinR',1.)}
# os do Dedos (boxe pesado, corpo inteiro no soco), do Boris (caratê) e os giros no ar do Marcão. Cada um só vale para o dono do nome depois do @; o que não estiver aqui continua sendo o golpe de todos
FORMA=[k for k in GOLPES if '@' not in k]
GOLPES.update({
 'jab@dedos':('15_13',68.25,'handL','handL',1.),'direto@dedos':('15_13',19.0,'handR','handR',1.05),'cruzado@dedos':('15_13',13.35,'handR','handR',1.05),'corpo@dedos':('15_13',10.3,'handR','handR',1.05),
 'diretao@dedos':('113_13',1.82,'handR','handL',1.05),'ganchao@dedos':('15_13',6.47,'handR','handR',1.1),'porCima@dedos':('14_02',15.0,'handR','handR',1.),'punhoVoo@dedos':('135_09',6.35,'handR','handR',1.05),
 'bicuda@dedos':('135_04',3.1,'footR','footR',1.),'alto@dedos':('135_07',6.4,'footR','footR',1.),'lateral@dedos':('135_11',2.85,'footR','footR',1.),'sola@dedos':('135_01',31.3,'footR','footR',1.),
 'joelhao@dedos':('135_04',4.7,'shinL','shinR',1.,'volta'),'voadora@dedos':('90_07',5.77,'footL','footR',1.),'chuteVoo@dedos':('90_05',2.3,'footL','footR',1.),
 'palma@boris':('135_09',6.35,'handR','handL',1.),'direto@boris':('135_02',8.72,'handR','handR',1.),'frontal@boris':('135_04',6.73,'footR','footR',1.),'lateral@boris':('135_11',5.03,'footR','footR',1.),'chute@boris':('135_07',.95,'footR','footR',1.),
 'ladino@boris':('144_05',6.62,'footR','footR',1.),'foguete@boris':('144_09',7.42,'footL','footR',1.),'vendaval@boris':('88_06',.6,'footL','footR',1.),
 'girado@marcao':('88_06',.6,'footL','footR',1.),'giratorio@marcao':('88_06',.6,'footL','footR',1.)})
FICHA=json.load(open('Content/Dados/golpes.json',encoding='utf-8'))['golpes']
NOAR=('voadora','jvoador','chuteVoo','vendaval','girado','giratorio') # os que saem do chão
def golpe(nome,op):
    tomada,quando,fonte,membro,g=op[:5]; id=nome.split('@')[0]; F=FICHA[id]; bate,dur=F['bate'],F['dur']; assert F['membro']==membro,(nome,F['membro'])
    antes=float(np.clip(bate*2.,.28,.46)); depois=float(np.clip((dur-bate)*1.25,.24,.6)); s,im=conv.golpe(clipe(tomada),quando,fonte,membro,antes,.02 if 'volta' in op else depois)
    n=int(round(im*FPS))+1
    if 'volta' in op: # a perna recolhe pelo mesmo caminho: a tomada segue num chute
        s=corta(s,0,n); q=int(depois*FPS); tr=np.clip(n-1-np.arange(1,q+1)*.85,0,n-1); s={k:np.concatenate([v,np.stack([np.interp(tr,np.arange(n),v[:,j]) for j in range(v.shape[1])],1)]) for k,v in s.items()}
    s['t']=s['t']*np.array([1,g,g]); s['q'][:,3:6]*=np.array([1,(1+g)/2,g]); trava(s,26); s['q'][:,2]=np.minimum(s['q'][:,2],30 if id in NOAR else 10)
    olho=(180-(s['q'][:,4]+s['t'][:,1]))%360-180; s['c'][:,1]+=(np.clip(olho,-70,70)-s['c'][:,1])*.7 # o rosto não larga o rival
    if nome in FORMA: s['q'][:,2]-=5; s['bd'][:,1]+=5; s['be'][:,1]+=5 # a forma nova é mais larga e mais baixa
    return s,im
golpes={k:golpe(k,v) for k,v in GOLPES.items()}
# ---------- a caminhada para a frente: gente andando de peito aberto, com o passo inteiro. Um ciclo de 32 quadros, no formato de passadas.json, começando com o pé direito pousando
def passo(tomada,a,b,ganho,N=32):
    """ganho: quanto a passada cresce; herói anda largo, com o quadril um pouco mais baixo e os braços um pouco mais longe do corpo"""
    c=clipe(tomada); s=conv.trecho(c,a,b,reto=True,macio=1.); i,j=int(a*c.fps),int(b*c.fps); anda=np.linalg.norm((c.p['pelvis'][j]-c.p['pelvis'][i])[:2])/(b-a)
    V=np.concatenate([s['q'][:,:6],s['t'],s['bd'],s['id'],s['be'],s['ie']],1); n=len(V)-1; erro=[(np.abs(V[:-w]-V[w:])[:,[14,15,23,24]].mean(),w) for w in range(int(.75*FPS),int(1.5*FPS)) if w<n*.85]; W=min(erro)[1]
    no=lambda x:np.array([np.interp(x,np.arange(n+1),V[:,k]) for k in range(V.shape[1])])
    def ciclo(x): # o fim se funde com o que veio antes do começo, para a emenda não aparecer
        x=x%W; u=suave(.0,.3,x/W); return no(x)*u+no(min(x+W,n))*(1-u) if x+W<=n else no(x)
    ini=next(k for k in range(W) if V[k,15]>=3 and V[k+1,15]<3 and V[k,14]>5); Q=np.array([ciclo(ini+k*W/N) for k in range(N)]); m=Q[:,:2].mean(0)
    Q[:,:2]-=m; Q[:,13]+=m[0]; Q[:,22]-=m[0]; Q[:,[14,23]]-=m[1]; Q[:,15]=np.maximum(0,Q[:,15]); Q[:,24]=np.maximum(0,Q[:,24]); Q[:,[14,23]]*=ganho; Q[:,2]-=7; Q[:,[13,22]]+=2.5; Q[:,[9,18]]*=1.2; Q[:,[10,19]]+=5; return dict(dur=round(W/FPS,3),avanca=round(float(anda*W/FPS*ganho),1),quadros=[[round(float(x),1)+0. for x in q] for q in Q]),min(erro)
PASSO,ERRO=passo('82_12',.3,2.8,1.35)
def quadros(s): return [[round(float(x),2 if e[0]=='n' else 1)+0. for e in INTEIRA for x in s[e][i]] for i in range(len(s['q']))]
def grava(arq,muda):
    bruto=open(arq,'rb').read(); crlf=b'\r\n' in bruto; J=json.loads(bruto.decode('utf-8')); muda(J); J_=J
    linhas=['{']; itens=list(J_.items())
    for i,(k,v) in enumerate(itens):
        fim='' if i+1==len(itens) else ','
        if isinstance(v,dict): linhas.append(json.dumps(k)+':{'); d=list(v.items()); linhas+=[json.dumps(a,ensure_ascii=False)+':'+json.dumps(b,ensure_ascii=False,separators=(',',':'))+('' if j+1==len(d) else ',') for j,(a,b) in enumerate(d)]; linhas.append('}'+fim)
        else: linhas.append(json.dumps(k)+':'+json.dumps(v,ensure_ascii=False)+fim)
    t='\n'.join(linhas+['}'])+'\n'; json.loads(t); open(arq,'wb').write((t.replace('\n','\r\n') if crlf else t).encode('utf-8'))
NOTA=' Guarda_raff e Lenda_Transforma vêm do acervo da CMU (mocap.cs.cmu.edu) por Ferramentas/animar/cmu/montar.py.'
NOTAG=' Os que têm @ no nome (só valem para esse lutador) e os da forma lendária vêm do acervo da CMU (mocap.cs.cmu.edu) por Ferramentas/animar/cmu/montar.py.'
def r(J):
    J['_leia']=J['_leia'].split(' Guarda_raff')[0]+NOTA
    for k in FORA: J['inteiras'].pop(k,None)
    for k,s in sai.items(): J['inteiras'][k]={'dur':round((len(s['q'])-1)/FPS,3),'quadros':quadros(s)}
def gg(J):
    J['_leia']=J['_leia'].split(' Os do Raff (com')[0].split(' Os que têm @')[0]+NOTAG
    for k,(s,im) in golpes.items(): J['golpes'][k]={'dur':round((len(s['q'])-1)/FPS,3),'impacto':round(im,3),'duas':0,'fio':0,'md':[0,0],'quadros':quadros(s)}
NOTAP=' Passo_Fwd vem do acervo da CMU (mocap.cs.cmu.edu, 82_12) por Ferramentas/animar/cmu/montar.py.'
def pp(J):
    if 'montar.py' not in J['_leia']: J['_leia']+=NOTAP
    J['passadas']['Passo_Fwd']=PASSO
if __name__=='__main__' and 'so_ver' not in sys.argv: grava('Content/Dados/reacoes.json',r); grava('Content/Dados/capturas_golpes.json',gg); grava('Content/Dados/passadas.json',pp); print('ok',{k:len(s['q']) for k,s in sai.items()},len(golpes))

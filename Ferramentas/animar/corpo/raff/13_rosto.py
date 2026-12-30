# abre os olhos e a boca do Raff e cria as expressões, como em lendario/13_rosto.py, mas de óculos. Rode na raiz do projeto:
#   uv run --no-project --with numpy --with pillow python Ferramentas/animar/corpo/raff/13_rosto.py SK_Raff.glb saida.glb pasta_das_imagens pasta_de_trabalho
# SK_Raff.glb: como sai de 9_junta.py. O rosto é o mesmo homem do Lendário com outras medidas, então a cabeça é levada às medidas dele (IDA), os dois arquivos do Lendário fazem o serviço
# (13_rosto.py a malha, 14_pele.py a pintura) e tudo volta para o lugar (VOLTA). Os óculos saem antes, para a pele e os olhos ficarem inteiros atrás deles, e voltam no fim, duros: não seguem a expressão.
import json,struct,sys,os,io,subprocess,numpy as np
from PIL import Image
ENTRA,SAI,PASTA,T=sys.argv[1:5]; AQUI=os.path.dirname(os.path.abspath(__file__)); LEN=os.path.join(AQUI,'..','lendario'); os.makedirs(T,exist_ok=True); os.makedirs(PASTA,exist_ok=True)
sys.path.insert(0,LEN); import medidas as MD
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def le(arq): b=open(arq,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; return json.loads(b[20:20+n]),bytearray(b[28+n:])
def ler(G,B,i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(bytes(B),TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
def poe(G,B,i,x): # troca os números de um acessor, no mesmo lugar
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); q=np.asarray(x).astype(TIPO[a['componentType']]); B[o:o+q.nbytes]=q.tobytes()
    if 'min' in a: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
def novo(G,B,x,tipo,comp,alvo,mm=False):
    q=np.asarray(x).astype(TIPO[comp]); B+=b'\0'*(-len(B)%4); G['bufferViews'].append({'buffer':0,'byteOffset':len(B),'byteLength':q.nbytes,'target':alvo}); B+=q.tobytes(); a={'bufferView':len(G['bufferViews'])-1,'componentType':comp,'count':len(q),'type':tipo}
    if mm: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
    G['accessors'].append(a); return len(G['accessors'])-1
def salva(G,B,arq): B+=b'\0'*(-len(B)%4); G['buffers']=[{'byteLength':len(B)}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(arq,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+len(B),len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x4E4942)+bytes(B))
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1) # X para a esquerda dele, Y para trás, Z para cima
# ---- a régua: altura no Raff -> altura no Lendário, quanto a cabeça recua, onde é o meio do rosto e quanto ele alarga (barba, boca, base e ponta do nariz, olhos, sobrancelha, cabelo)
zR=np.array([1.30,1.506,1.5633,1.585,1.595,1.6268,1.6413,1.685,1.90]); zL=np.array([1.281,1.487,1.5345,1.554,1.5630,1.5920,1.6035,1.645,1.86])
g=np.arange(-.5,2.6,.0005); # a régua cobre o corpo inteiro: fora dela o interp achataria as pernas
k=np.exp(-(np.arange(-40,41)*.0005/.005)**2/2); k/=k.sum(); liso=lambda v:np.convolve(np.pad(v,40,mode='reflect',reflect_type='odd'),k,'valid')
ex=lambda xs,ys:np.interp(g,xs,ys); TZ=liso(np.where(g<zR[0],g+zL[0]-zR[0],np.where(g>zR[-1],g+zL[-1]-zR[-1],ex(zR,zL)))); TY=liso(ex([1.506,1.5633,1.595,1.6268,1.6413,1.70],[.052,.0602,.063,.0625,.0675,.070])); TC=liso(ex([1.52,1.5633,1.595,1.6268],[-.0010,-.0018,.0003,.0003])); TS=liso(ex([1.40,1.506,1.5633,1.6268,1.70,1.80],[1,.95,.88,1.13,1.05,1]))
dZ,dY,dC,dS=(np.gradient(v,g) for v in(TZ,TY,TC,TS))
def ida(p): x,y,z=p.T; return np.stack([MD.X0+(x-np.interp(z,g,TC))*np.interp(z,g,TS),y+np.interp(z,g,TY),np.interp(z,g,TZ)],1)
def vem(p): z=np.interp(p[:,2],TZ,g); return np.stack([(p[:,0]-MD.X0)/np.interp(z,g,TS)+np.interp(z,g,TC),p[:,1]-np.interp(z,g,TY),z],1)
un=lambda v:v/np.maximum(np.linalg.norm(v,axis=1,keepdims=True),1e-9)
def grad(p,n): # normal do Lendário vista no Raff; p no Raff
    x,_,z=p.T; s,c=np.interp(z,g,TS),np.interp(z,g,TC); a=(x-c)*np.interp(z,g,dS)-np.interp(z,g,dC)*s; return un(np.stack([s*n[:,0],n[:,1],a*n[:,0]+np.interp(z,g,dY)*n[:,1]+np.interp(z,g,dZ)*n[:,2]],1))
def dgrad(p,n): # e a volta: normal do Raff vista no Lendário
    x,_,z=p.T; s,c=np.interp(z,g,TS),np.interp(z,g,TC); a=(x-c)*np.interp(z,g,dS)-np.interp(z,g,dC)*s; nx=n[:,0]/s; return un(np.stack([nx,n[:,1],(n[:,2]-a*nx-np.interp(z,g,dY)*n[:,1])/np.interp(z,g,dZ)],1))
# ---- o modelo e os óculos
G,B=le(ENTRA); pr=G['meshes'][0]['primitives'][0]; at=pr['attributes']; P=vira(ler(G,B,at['POSITION'])); N=vira(ler(G,B,at['NORMAL'])); U=ler(G,B,at['TEXCOORD_0']); I=ler(G,B,pr['indices']).reshape(-1,3).astype(int)
v=G['bufferViews'][G['images'][0]['bufferView']]; F=np.array(Image.open(io.BytesIO(bytes(B[v['byteOffset']:v['byteOffset']+v['byteLength']]))).convert('RGB')); np.save(T+'/foto.npy',F); R=F.shape[0]; q=(U*R).astype(int); cor=F[np.clip(q[:,1],0,R-1),np.clip(q[:,0],0,R-1)]/255.; lum=cor@np.array([.3,.59,.11])
_,s=np.unique(np.round(P*2e5),axis=0,return_inverse=True); s=s.ravel(); Pi=np.zeros((s.max()+1,3)); Pi[s]=P; S=s[I]; x,y,z=Pi.T; ax=abs(x) # soldado: um ponto por lugar
def raio(p,d,ini,fim):
    m=Pi[S].mean(1); t=Pi[S][(m[:,2]>1.58)&(m[:,2]<1.68)&(m[:,1]<-.02)&(abs(m[:,0])<.11)]; a,e1,e2=t[:,0],t[:,1]-t[:,0],t[:,2]-t[:,0]; h=np.cross(d,e2); det=(e1*h).sum(1); ok=abs(det)>1e-14; a,e1,e2,h,det=a[ok],e1[ok],e2[ok],h[ok],det[ok]; n=np.zeros(len(p),int)
    for k in range(0,len(p),300): w=p[k:k+300,None]-a[None]; u=(w*h).sum(-1)/det; c=np.cross(w,e1[None]); v=(c@d)/det; r=(c*e2).sum(-1)/det; n[k:k+300]=((u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)&(r>ini)&(r<fim)).sum(1)
    return n
reg=(z>1.597)&(z<1.664)&(ax<.090)&(y<-.035); reg&=~((ax<.012)&(z<1.622)) # o nariz não é óculos
oc=np.zeros(len(Pi),bool); v=np.where(reg&(z<1.641)&(y<-.060))[0]; oc[v[raio(Pi[v],np.array([0,1.,0]),.0012,.060)>0]]=True
for sg in(1,-1): v=np.where(reg&(x*sg>.058)&(z>1.617))[0]; oc[v[raio(Pi[v],np.array([-sg*1.,0,0]),.0010,.030)>0]]=True
esc=np.zeros(len(Pi)); np.minimum.at(e_:=np.ones(len(Pi)),s,cor.max(1)); esc=e_
lente=(ax>.013)&(ax<.061)&(z>1.605)&(z<1.6305) # dentro do aro o escuro é cílio e sombra do olho, não armação
oc|=reg&(esc<.20)&(z<1.6385)&(y<-.060)&~lente; atras=lente&(raio(Pi,np.array([0,1.,0]),.0012,.060)==0)
E=np.unique(np.sort(np.concatenate([S[:,[0,1]],S[:,[1,2]],S[:,[2,0]]]),1),axis=0); E=E[E[:,0]!=E[:,1]]
gr=np.maximum(np.bincount(E.ravel(),minlength=len(Pi)),1)
for _ in range(3): k=np.zeros(len(Pi)); np.add.at(k,E[:,0],oc[E[:,1]]); np.add.at(k,E[:,1],oc[E[:,0]]); k/=gr; oc=np.where(k>.55,True,np.where(k<.25,False,oc))&reg&~atras
OC=(oc[S].sum(1)>=2); print('LOG óculos',int(OC.sum()),'triângulos',Pi[S[OC]].reshape(-1,3).min(0).round(3),Pi[S[OC]].reshape(-1,3).max(0).round(3))
np.savez(T+'/oculos.npz',OC=OC,I=I,P=P)
# ---- leva às medidas do Lendário, sem os óculos
cab=((lum<.36)&(P[:,2]>1.655)|(P[:,2]>1.690)).astype(float); np.save(T+'/cabelo.npy',cab)
G1=json.loads(json.dumps(G)); B1=bytearray(B); poe(G1,B1,at['POSITION'],volta(ida(P))); poe(G1,B1,at['NORMAL'],volta(dgrad(P,N))); G1['meshes'][0]['primitives'][0]['indices']=novo(G1,B1,I[~OC].reshape(-1,1),'SCALAR',5125,34963); salva(G1,B1,T+'/ida.glb')
amb=dict(os.environ,DK_OLHO='M_Olho',DK_CABELO=T+'/cabelo.npy',DK_QUEM_ROSTO='Raff',PYTHONUTF8='1')
a=subprocess.Popen([sys.executable,LEN+'/14_pele.py',T+'/ida.glb',PASTA,T+'/foto.npy'],env=amb); r=subprocess.run([sys.executable,LEN+'/13_rosto.py',T+'/ida.glb',T+'/rosto.glb',T+'/foto.npy'],env=amb); assert a.wait()==0 and r.returncode==0
# ---- traz de volta e põe os óculos
G2,B2=le(T+'/rosto.glb'); vistos=set()
NOMES=G2['meshes'][0].get('extras',{}).get('targetNames') or [str(i) for i in range(len(G2['meshes'][0]['primitives'][0]['targets']))]
ch=lambda i:np.unique(np.round(P[np.unique(i)]*1e5).astype(int),axis=0); a_,b_=ch(I[OC]),ch(I[~OC]); BEIRA=a_[(a_[:,None]==b_[None]).all(2).any(1)] if len(a_)*len(b_)<4e7 else np.array(sorted(set(map(tuple,a_))&set(map(tuple,b_)))); BEIRA=BEIRA/1e5; print('LOG pontos em que a pele encosta nos óculos',len(BEIRA))
def preso(q): # junto dos óculos, que são duros, a pele se mexe menos, senão abre uma fenda
    d=np.full(len(q),1.); m=np.where((q[:,2]>1.58)&(q[:,2]<1.68))[0]
    for k in range(0,len(m),2000): i=m[k:k+2000]; d[i]=np.linalg.norm(q[i][:,None]-BEIRA[None],axis=2).min(1)
    k=np.clip((d-.0003)/.0070,0,1); return k*k*(3-2*k)
for k,p in enumerate(G2['meshes'][0]['primitives']):
    A=p['attributes']; L=vira(ler(G2,B2,A['POSITION'])); n=vira(ler(G2,B2,A['NORMAL'])); q=vem(L); nr=grad(q,n)
    solta=preso(q) if G2['materials'][p['material']]['name'] not in('M_Olho','M_Boca') else np.ones(len(q))
    for nome,t in zip(NOMES,p['targets']):
        if t['POSITION'] in vistos: continue # zeros repartidos
        vistos.add(t['POSITION']); d=vira(ler(G2,B2,t['POSITION'])); dn=vira(ler(G2,B2,t['NORMAL'])); m=np.linalg.norm(d,axis=1)>0
        if not m.any(): continue
        d[m]=vem(L[m]+d[m])-q[m]; dn[m]=grad(q[m],un(n[m]+dn[m]))-nr[m]; e=1. if nome.startswith('eye') else solta[:,None]; d=d*e; dn=dn*e; poe(G2,B2,t['POSITION'],volta(d)); poe(G2,B2,t['NORMAL'],volta(dn))
    if G2['materials'][p['material']]['name']=='M_Olho': # a íris continua redonda
        e=ler(G2,B2,A['TEXCOORD_2'])[:,0]>.5; uv=ler(G2,B2,A['TEXCOORD_0']).astype(float).copy(); r_=.0058
        for l in(0,1): c=vem(np.array([[(MD.OLHO[l][0]+MD.OLHO[l][1])/2,0,MD.OLHO[l][2]]]))[0]; c[2]+=.0006; m=e==bool(l); uv[m]=np.stack([(q[m,0]-c[0])/r_,(q[m,2]-c[2])/r_],1); print('LOG olho',l,c.round(4),'frente',q[m,1].min().round(4))
        poe(G2,B2,A['TEXCOORD_0'],uv)
        falta=-ler(G2,B2,A['TEXCOORD_1']).min(1); q[:,1]+=np.interp(falta,[.08,.30,.8],[0,.0025,.0060]) # a bochecha dele é mais funda que a do Lendário: fora da abertura o globo recua, para não furar a pele
    if k==0:
        o=np.unique(I[OC]); mp=np.full(len(P),-1); mp[o]=np.arange(len(o)); tri=mp[I[OC]]; nv=len(q); tb=ler(G2,B2,p['indices']).reshape(-1,3); z2=np.zeros((len(o),2)); jw=[ler(G,B,at[c])[o] for c in('JOINTS_0','WEIGHTS_0')]
        i=[k_['name'] for k_ in(G['nodes'][j] for j in G['skins'][0]['joints'])].index('Head'); jw[0]=np.tile([i,0,0,0],(len(o),1)); jw[1]=np.tile([1.,0,0,0],(len(o),1)) # presos na cabeça
        junta={'POSITION':(volta(np.r_[q,P[o]]),'VEC3',5126,True),'NORMAL':(volta(np.r_[nr,N[o]]),'VEC3',5126,False),'JOINTS_0':(np.r_[ler(G2,B2,A['JOINTS_0']),jw[0]],'VEC4',5123,False),'WEIGHTS_0':(np.r_[ler(G2,B2,A['WEIGHTS_0']),jw[1]],'VEC4',5126,False),'TEXCOORD_0':(np.r_[ler(G2,B2,A['TEXCOORD_0']),U[o]],'VEC2',5126,False)}
        for c in('TEXCOORD_1','TEXCOORD_2','TEXCOORD_3'): junta[c]=(np.r_[ler(G2,B2,A[c]),z2],'VEC2',5126,False)
        alvos=[{c:np.r_[ler(G2,B2,t[c]),np.zeros((len(o),3))] for c in('POSITION','NORMAL')} for t in p['targets']]
        for c,(x_,tp,cp,mm) in junta.items(): A[c]=novo(G2,B2,x_,tp,cp,34962,mm)
        p['targets']=[{c:novo(G2,B2,x_,'VEC3',5126,34962,c=='POSITION') for c,x_ in t.items()} for t in alvos]; p['indices']=novo(G2,B2,np.r_[tb,tri+nv].reshape(-1,1),'SCALAR',5125,34963)
    else: poe(G2,B2,A['POSITION'],volta(q)); poe(G2,B2,A['NORMAL'],volta(nr))
# do pescoço para baixo nada pode ter mudado de lugar
fp=G2['meshes'][0]['primitives'][0]; fim=vira(ler(G2,B2,fp['attributes']['POSITION'])); a_=np.unique(np.round(P[P[:,2]<1.40]*2000),axis=0); b_=np.unique(np.round(fim[fim[:,2]<1.40]*2000),axis=0); print('LOG corpo antes',P.min(0).round(3),P.max(0).round(3),len(a_),'depois',fim.min(0).round(3),fim.max(0).round(3),len(b_)); assert abs(P.min(0)-fim.min(0)).max()<.002 and abs(P.max(0)-fim.max(0)).max()<.004, 'o corpo saiu do lugar'
# joga fora o que ninguém usa mais: as cópias de antes dos óculos
usa=set()
for p in G2['meshes'][0]['primitives']: usa|=set(p['attributes'].values())|{p['indices']}|{i for t in p['targets'] for i in t.values()}
for s_ in G2['skins']: usa|={s_['inverseBindMatrices']} if 'inverseBindMatrices' in s_ else set()
for a_ in G2.get('animations',[]):
    for s_ in a_['samplers']: usa|={s_['input'],s_['output']}
usa=sorted(usa); de={i:k for k,i in enumerate(usa)}; vb={}; BV=[]; BB=bytearray()
def leva(i):
    if i not in vb: v=dict(G2['bufferViews'][i]); o=v.get('byteOffset',0); BB.extend(b'\0'*(-len(BB)%4)); q=B2[o:o+v['byteLength']]; v['byteOffset']=len(BB); BB.extend(q); vb[i]=len(BV); BV.append(v)
    return vb[i]
AC=[dict(G2['accessors'][i]) for i in usa]
for a_ in AC: a_['bufferView']=leva(a_['bufferView'])
for im in G2['images']: im['bufferView']=leva(im['bufferView'])
for p in G2['meshes'][0]['primitives']: p['attributes']={k:de[v] for k,v in p['attributes'].items()}; p['indices']=de[p['indices']]; p['targets']=[{k:de[v] for k,v in t.items()} for t in p['targets']]
for s_ in G2['skins']:
    if 'inverseBindMatrices' in s_: s_['inverseBindMatrices']=de[s_['inverseBindMatrices']]
for a_ in G2.get('animations',[]):
    for s_ in a_['samplers']: s_['input'],s_['output']=de[s_['input']],de[s_['output']]
for m_ in G2['materials']: m_['name']={'M_Marcao':'M_Raff'}.get(m_['name'],m_['name']) # o corpo é achado no jogo por esse nome
G2['accessors'],G2['bufferViews']=AC,BV; salva(G2,BB,SAI); print('LOG',SAI,round(os.path.getsize(SAI)/1e6,1),'MB')

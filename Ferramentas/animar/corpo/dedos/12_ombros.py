# solta o peito dos ombros: o escudo, a gola e o meio das costas andam com a coluna, e só dali para fora a pele segue a clavícula e o braço. Sem isto, de mãos na cintura o escudo dobrava nas pontas
# python 12_ombros.py modelo.glb [capa_soberano.json]    troca os pesos no próprio arquivo; rodar de novo não muda nada. O .json é a capa já medida, quando ela não vai ser medida outra vez
import sys,json,struct,numpy as np
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); TIPO={5121:'<u1',5123:'<u2',5126:'<f4'}
def solta(P,W,N,meio): # P em centímetros (X esquerda, Y frente, Z cima); meio: o Y do osso do peito
    x,y,z=(P/100).T; y=y-meio/100; frente=ss(.03,.07,y); alto=ss(1.10,1.18,z)
    tira=np.maximum(frente*(1-ss(.13,.215,abs(x))),(1-frente)*.7*(1-ss(.02,.12,abs(x))))*alto; W=W.copy(); c=N.index('Spine2')
    for lado,s in(('Left',1),('Right',-1)):
        for o in('Shoulder','Arm'): i=N.index(lado+o); q=np.where(x*s<-.004,alto,tira)*W[:,i]; W[:,i]-=q; W[:,c]+=q # o ombro de um lado não puxa o outro
    return W
arq=sys.argv[1]; b=open(arq,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=bytearray(b[28+n:]); nomes=[G['nodes'][i]['name'] for i in G['skins'][0]['joints']]
def ler(i,q): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; t=np.dtype(TIPO[a['componentType']]); assert v.get('byteStride',t.itemsize*q)==t.itemsize*q; return np.frombuffer(B,t,a['count']*q,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,q)
def osso(nome): # a posição de repouso, da matriz inversa guardada na pele
    a=G['skins'][0]['inverseBindMatrices']; m=np.linalg.inv(ler(a,16)[nomes.index(nome)].reshape(4,4).T.astype(float)); return m[:3,3]*100
meio=osso('Spine2')[2]
if G['asset'].get('extras',{}).get('ombros'): print('LOG',arq,'já estava solto')
else:
    for p in G['meshes'][0]['primitives']:
        A=p['attributes']; P=ler(A['POSITION'],3).astype(float)[:,[0,2,1]]*100; J=ler(A['JOINTS_0'],4); w=ler(A['WEIGHTS_0'],4); W=np.zeros((len(P),len(nomes))); np.add.at(W,(np.arange(len(P))[:,None],J.astype(int)),w.astype(float))
        V=solta(P,W,nomes,meio); mexe=abs(V-W).max(1)>1e-4; c=np.argsort(-V,axis=1,kind='stable')[:,:4]; v=np.take_along_axis(V,c,1); v[v<.004]=0; v/=v.sum(1)[:,None]; c[v==0]=0
        J2,w2=J.copy(),w.copy(); J2[mexe],w2[mexe]=c[mexe],v[mexe]
        for i,D in((A['JOINTS_0'],J2),(A['WEIGHTS_0'],w2)): a=G['accessors'][i]; o=G['bufferViews'][a['bufferView']].get('byteOffset',0)+a.get('byteOffset',0); d=D.tobytes(); B[o:o+len(d)]=d; a.pop('min',None); a.pop('max',None)
        print('LOG',arq,'pontos mexidos',int(mexe.sum()),'de',len(P),'| mais que 5%:',int((abs(V-W).max(1)>.05).sum()))
    G['asset'].setdefault('extras',{})['ombros']=1; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4)
    open(arq,'wb').write(struct.pack('<4sII',b'glTF',2,28+len(j)+len(B))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(B),b'BIN\0')+bytes(B))
if len(sys.argv)>2:
    T=open(sys.argv[2],encoding='utf-8').read(); D=json.loads(T); assert not D.get('ombrosSoltos'),'esta capa já foi solta'
    for k in('gola','ombros','pele','costas'):
        for q in D[k]:
            W=np.zeros((1,len(nomes)))
            for o,p in q[2:]: W[0,nomes.index(o)]+=p
            V=solta(np.array([q[0]],float),W,nomes,meio)[0]; q[2:]=[[nomes[i],round(float(V[i]),3)] for i in np.argsort(-V)[:5] if V[i]>.0005]
    L=T.split('\n'); fora=[]; dentro=None # troca só estas listas; o resto do arquivo fica como está
    for l in L:
        if dentro is None:
            fora.append(l); k=l.split('"')[1] if l.startswith('"') else ''
            if k in('gola','ombros','pele','costas') and l.rstrip().endswith('['): dentro=k; fora.append(',\n'.join(json.dumps(q,separators=(',',':'),ensure_ascii=False) for q in D[k]))
        elif l.startswith('],') or l==']': dentro=None; fora.append(l)
    T='\n'.join(fora).replace('"colunas"','"ombrosSoltos": 1, "colunas"',1); json.loads(T); open(sys.argv[2],'w',encoding='utf-8',newline='\n').write(T); print('LOG capa solta também')

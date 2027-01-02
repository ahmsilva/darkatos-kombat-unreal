# abre os olhos e a boca do Mario e cria as expressões. Rode na raiz do projeto:
#   uv run --no-project --with numpy --with pillow python Ferramentas/animar/corpo/mario/13_rosto.py SK_Mario.glb saida.glb pasta_das_imagens pasta_de_trabalho
# SK_Mario.glb: como sai de 9_junta.py, com o olho só pintado na pele. Como em raff/13_rosto.py, a cabeça é levada às medidas do Lendário, lendario/13_rosto.py faz o serviço (globo, pálpebras, cílios, sobrancelha, bigode, barba, boca e as 38 formas do ARKit, as do Raff e do Marcão do Mal: raff/formas.py) e tudo volta para o lugar.
# A pele nova (T_Rosto_Mario, _D e _R) é pintada por lendario/14_pele.py a partir da foto do modelo. Depois vêm o cabelo (15_cabelo.py) e a luz da cabeça (../raff/16_luz.py).
import json,struct,sys,os,io,subprocess,numpy as np
from PIL import Image
ENTRA,SAI,PASTA,T=sys.argv[1:5]; LEN=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','lendario'); os.makedirs(T,exist_ok=True); os.environ['DK_QUEM_ROSTO']='Mario'
sys.path.insert(0,LEN); import medidas as MD
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}; R_IRIS=.0060
def le(arq): b=open(arq,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; return json.loads(b[20:20+n]),bytearray(b[28+n:])
def ler(G,B,i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); t=np.dtype(TIPO[a['componentType']]); return np.frombuffer(bytes(B[o:o+a['count']*c*t.itemsize]),t).reshape(-1,c)
def poe(G,B,i,x):
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); q=np.asarray(x).astype(TIPO[a['componentType']]); B[o:o+q.nbytes]=q.tobytes()
    if 'min' in a: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
def salva(G,B,arq): B+=b'\0'*(-len(B)%4); G['buffers']=[{'byteLength':len(B)}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(arq,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+len(B),len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x4E4942)+bytes(B))
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=1,keepdims=True),1e-9)
# ---- a régua: altura no Mario -> altura no Lendário, quanto a cabeça recua, onde é o meio do rosto e quanto ele alarga (pescoço, queixo, boca, base e ponta do nariz, olhos, sobrancelha, cabelo)
zM=np.array([1.30,1.505,1.5692,1.592,1.605,1.6378,1.6560,1.695,1.90]); zL=np.array([1.282,1.487,1.5345,1.554,1.5630,1.5898,1.6050,1.6425,1.8475])
g=np.arange(-.5,2.6,.0005); k=np.exp(-(np.arange(-40,41)*.0005/.004)**2/2); k/=k.sum(); liso=lambda v:np.convolve(np.pad(v,40,mode='reflect',reflect_type='odd'),k,'valid'); ex=lambda xs,ys:np.interp(g,xs,ys)
TZ=liso(np.where(g<zM[0],g+zL[0]-zM[0],np.where(g>zM[-1],g+zL[-1]-zM[-1],ex(zM,zL)))); TY=liso(ex([1.505,1.5692,1.605,1.6378,1.656,1.70],[.078,.085,.085,.0760,.079,.081])); TC=np.full_like(g,-.0065); TS=liso(ex([1.40,1.505,1.5692,1.615,1.70,1.80],[1,.92,.76,1,1,1]))
dZ,dY,dC,dS=(np.gradient(v,g) for v in(TZ,TY,TC,TS))
def ida(p): x,y,z=p.T; return np.stack([MD.X0+(x-np.interp(z,g,TC))*np.interp(z,g,TS),y+np.interp(z,g,TY),np.interp(z,g,TZ)],1)
def vem(p): z=np.interp(p[:,2],TZ,g); return np.stack([(p[:,0]-MD.X0)/np.interp(z,g,TS)+np.interp(z,g,TC),p[:,1]-np.interp(z,g,TY),z],1)
def inclina(p): z=p[:,2]; s=np.interp(z,g,TS); return s,(p[:,0]-np.interp(z,g,TC))*np.interp(z,g,dS)-np.interp(z,g,dC)*s,np.interp(z,g,dY),np.interp(z,g,dZ)
def grad(p,n): s,a,y,h=inclina(p); return un(np.stack([s*n[:,0],n[:,1],a*n[:,0]+y*n[:,1]+h*n[:,2]],1)) # normal do Lendário vista no Mario
def dgrad(p,n): s,a,y,h=inclina(p); nx=n[:,0]/s; return un(np.stack([nx,n[:,1],(n[:,2]-a*nx-y*n[:,1])/h],1)) # e a volta
# ---- vai
G,B=le(ENTRA); pr=G['meshes'][0]['primitives'][0]; at=pr['attributes']; P=vira(ler(G,B,at['POSITION'])); N=vira(ler(G,B,at['NORMAL'])); U=ler(G,B,at['TEXCOORD_0'])
v=G['bufferViews'][G['images'][0]['bufferView']]; F=np.array(Image.open(io.BytesIO(bytes(B[v['byteOffset']:v['byteOffset']+v['byteLength']]))).convert('RGB')); np.save(T+'/foto.npy',F); R=F.shape[0]; q=np.clip((U*R).astype(int),0,R-1); lum=F[q[:,1],q[:,0]]/255.@np.array([.3,.59,.11])
np.save(T+'/cabelo.npy',((lum<.36)&(P[:,2]>1.672)|(P[:,2]>1.700)).astype(float))
q=(abs(P[:,2]-1.6378)<.004)&(P[:,1]<-.08); print('LOG frente do olho',[P[q&(abs(P[:,0]-c)<.008),1].round(4)[[0,-1]] for c in(-.0399,.0273)])
poe(G,B,at['POSITION'],volta(ida(P))); poe(G,B,at['NORMAL'],volta(dgrad(P,N))); salva(G,B,T+'/ida.glb')
amb=dict(os.environ,DK_OLHO='M_Olho',DK_CABELO=T+'/cabelo.npy',PYTHONUTF8='1'); a=subprocess.Popen([sys.executable,LEN+'/14_pele.py',T+'/ida.glb',PASTA,T+'/foto.npy'],env=amb); r=subprocess.run([sys.executable,LEN+'/13_rosto.py',T+'/ida.glb',T+'/rosto.glb',T+'/foto.npy'],env=amb); assert a.wait()==0 and r.returncode==0
# ---- volta
G2,B2=le(T+'/rosto.glb'); vistos=set()
for p in G2['meshes'][0]['primitives']:
    A=p['attributes']; L=vira(ler(G2,B2,A['POSITION'])); n=vira(ler(G2,B2,A['NORMAL'])); q=vem(L); nr=grad(q,n)
    for t in p['targets']:
        if t['POSITION'] in vistos: continue
        vistos.add(t['POSITION']); d=vira(ler(G2,B2,t['POSITION'])); dn=vira(ler(G2,B2,t['NORMAL'])); m=np.linalg.norm(d,axis=1)>0
        if m.any(): d[m]=vem(L[m]+d[m])-q[m]; dn[m]=grad(q[m],un(n[m]+dn[m]))-nr[m]; poe(G2,B2,t['POSITION'],volta(d)); poe(G2,B2,t['NORMAL'],volta(dn))
    if G2['materials'][p['material']]['name']=='M_Olho': # a íris continua redonda, e um pouco acima do meio da abertura, como na foto: a pálpebra de cima cobre a ponta dela
        e=ler(G2,B2,A['TEXCOORD_2'])[:,0]>.5; uv=ler(G2,B2,A['TEXCOORD_0']).astype(float).copy()
        for l in(0,1): c=vem(np.array([[(MD.OLHO[l][0]+MD.OLHO[l][1])/2,0,MD.OLHO[l][2]]]))[0]; c[2]+=.0011; m=e==bool(l); uv[m]=np.stack([(q[m,0]-c[0])/R_IRIS,(q[m,2]-c[2])/R_IRIS],1); print('LOG olho',l,c.round(4),'frente',q[m,1].min().round(4))
        uv[abs(ler(G2,B2,A['TEXCOORD_1'])[:,1]-.028)<1e-6,1]-=2.6 # o filete de lágrima anda com a pálpebra: longe da íris no desenho, ele não leva um pedaço dela junto
        poe(G2,B2,A['TEXCOORD_0'],uv)
        falta=-ler(G2,B2,A['TEXCOORD_1']).min(1); q[:,1]+=np.interp(falta,[.06,.25,.7],[0,.0030,.0080]) # fora da abertura o globo recua, para não furar a bochecha
    poe(G2,B2,A['POSITION'],volta(q)); poe(G2,B2,A['NORMAL'],volta(nr))
fim=vira(ler(G2,B2,G2['meshes'][0]['primitives'][0]['attributes']['POSITION'])); a_=np.unique(np.round(P[P[:,2]<1.42]*2000),axis=0); b_=np.unique(np.round(fim[fim[:,2]<1.42]*2000),axis=0); print('LOG corpo antes',len(a_),'depois',len(b_)); assert abs(P.min(0)-fim.min(0)).max()<.002 and abs(P.max(0)-fim.max(0)).max()<.004,'o corpo saiu do lugar'
G2['materials'][0]['name']='M_Mario'; print('LOG peças',[m_['name'] for m_ in G2['materials']]) # o corpo é achado no jogo por esse nome
salva(G2,B2,SAI); print('LOG',SAI,round(os.path.getsize(SAI)/1e6,1),'MB')

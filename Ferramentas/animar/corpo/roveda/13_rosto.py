# abre os olhos e a boca do Roveda e cria as expressões: é mario/13_rosto.py com as medidas dele. Rode na raiz do projeto:
#   uv run --no-project --with numpy --with pillow python Ferramentas/animar/corpo/roveda/13_rosto.py SK_Roveda.glb saida.glb pasta_das_imagens pasta_de_trabalho
# SK_Roveda.glb: como sai de 9_junta.py, com o olho só pintado na pele. Como em raff/13_rosto.py, a cabeça é levada às medidas do Lendário, lendario/13_rosto.py faz o serviço (globo, pálpebras, cílios, sobrancelha, boca e as 38 formas do ARKit, as do Raff e do Marcão do Mal: raff/formas.py) e tudo volta para o lugar.
# A pele nova (T_Rosto_Roveda, _D e _R) é pintada por lendario/14_pele.py a partir da foto do modelo. Depois vêm o cabelo (15_cabelo.py) e a luz da cabeça (../raff/16_luz.py).
import json,struct,sys,os,io,subprocess,numpy as np
from PIL import Image
ENTRA,SAI,PASTA,T=sys.argv[1:5]; LEN=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','lendario'); os.makedirs(T,exist_ok=True); os.environ['DK_QUEM_ROSTO']='Roveda'
sys.path.insert(0,LEN); import medidas as MD
TIPO={5126:'<f4',5123:'<u2',5125:'<u4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}; R_IRIS=.0061
def le(arq): b=open(arq,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; return json.loads(b[20:20+n]),bytearray(b[28+n:])
def ler(G,B,i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); t=np.dtype(TIPO[a['componentType']]); return np.frombuffer(bytes(B[o:o+a['count']*c*t.itemsize]),t).reshape(-1,c)
def poe(G,B,i,x):
    a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); q=np.asarray(x).astype(TIPO[a['componentType']]); B[o:o+q.nbytes]=q.tobytes()
    if 'min' in a: a['min'],a['max']=q.min(0).tolist(),q.max(0).tolist()
def salva(G,B,arq): B+=b'\0'*(-len(B)%4); G['buffers']=[{'byteLength':len(B)}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4); open(arq,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+len(B),len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x4E4942)+bytes(B))
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=1,keepdims=True),1e-9)
# ---- a régua: altura no Roveda -> altura no Lendário, quanto a cabeça recua, onde é o meio do rosto e quanto ele alarga (pescoço, queixo, boca, base e ponta do nariz, olhos, sobrancelha, cabelo)
zM=np.array([1.30,1.500,1.533,1.5815,1.6035,1.613,1.6485,1.6650,1.702,1.90]); zL=np.array([1.276,1.473,1.5020,1.5345,1.554,1.5630,1.5898,1.6050,1.6425,1.8405])
g=np.arange(-.5,2.6,.0005); k=np.exp(-(np.arange(-40,41)*.0005/.004)**2/2); k/=k.sum(); liso=lambda v:np.convolve(np.pad(v,40,mode='reflect',reflect_type='odd'),k,'valid'); ex=lambda xs,ys:np.interp(g,xs,ys)
TZ=liso(np.where(g<zM[0],g+zL[0]-zM[0],np.where(g>zM[-1],g+zL[-1]-zM[-1],ex(zM,zL)))); TY=liso(ex([1.505,1.5815,1.613,1.6485,1.665,1.71],[.068,.0765,.0705,.0650,.067,.0685])); TC=liso(ex([1.53,1.5815,1.605,1.6485],[.0005,-.0012,.0008,-.0007])); TS=liso(ex([1.40,1.505,1.5815,1.625,1.70,1.80],[1,.93,.83,1,1,1]))
dZ,dY,dC,dS=(np.gradient(v,g) for v in(TZ,TY,TC,TS))
def ida(p): x,y,z=p.T; return np.stack([MD.X0+(x-np.interp(z,g,TC))*np.interp(z,g,TS),y+np.interp(z,g,TY),np.interp(z,g,TZ)],1)
def vem(p): z=np.interp(p[:,2],TZ,g); return np.stack([(p[:,0]-MD.X0)/np.interp(z,g,TS)+np.interp(z,g,TC),p[:,1]-np.interp(z,g,TY),z],1)
def inclina(p): z=p[:,2]; s=np.interp(z,g,TS); return s,(p[:,0]-np.interp(z,g,TC))*np.interp(z,g,dS)-np.interp(z,g,dC)*s,np.interp(z,g,dY),np.interp(z,g,dZ)
def grad(p,n): s,a,y,h=inclina(p); return un(np.stack([s*n[:,0],n[:,1],a*n[:,0]+y*n[:,1]+h*n[:,2]],1)) # normal do Lendário vista no Roveda
def dgrad(p,n): s,a,y,h=inclina(p); nx=n[:,0]/s; return un(np.stack([nx,n[:,1],(n[:,2]-a*nx-y*n[:,1])/h],1)) # e a volta
# ---- vai
G,B=le(ENTRA); pr=G['meshes'][0]['primitives'][0]; at=pr['attributes']; P=vira(ler(G,B,at['POSITION'])); N=vira(ler(G,B,at['NORMAL'])); U=ler(G,B,at['TEXCOORD_0'])
v=G['bufferViews'][G['images'][0]['bufferView']]; F=np.array(Image.open(io.BytesIO(bytes(B[v['byteOffset']:v['byteOffset']+v['byteLength']]))).convert('RGB')); np.save(T+'/foto.npy',F); R=F.shape[0]; q=np.clip((U*R).astype(int),0,R-1); lum=F[q[:,1],q[:,0]]/255.@np.array([.3,.59,.11])
np.save(T+'/cabelo.npy',((lum<.42)&((P[:,2]>1.6775)|(abs(P[:,0])>.062)&(P[:,2]>1.60)|(P[:,1]>-.03)&(P[:,2]>1.59))|(P[:,2]>1.715)).astype(float))
q=(abs(P[:,2]-1.6485)<.004)&(P[:,1]<-.08); print('LOG frente do olho',[P[q&(abs(P[:,0]-c)<.008),1].round(4)[[0,-1]] for c in(-.0337,.0320)])
# ajuste do modelo: a boca vinha torta (um canto 4 mm mais alto) e com um furo fundo em cada canto
I_=ler(G,B,pr['indices']).reshape(-1,3).astype(int); _,sol=np.unique(np.round(P*2e5),axis=0,return_inverse=True); sol=sol.ravel(); e=np.concatenate([I_[:,[0,1]],I_[:,[1,2]],I_[:,[2,0]]]); e=sol[np.r_[e,e[:,::-1]]]; n_=sol.max()+1; gr=np.maximum(np.bincount(e[:,0],minlength=n_),1); Q=np.zeros((n_,3)); Q[sol]=P; bump=lambda v,c,w:np.exp(-((v-c)/w)**2)
q=(Q[:,1]<-.05)*1.; Q[:,2]-=.085*np.clip(Q[:,0]+.0012,-.036,.036)*bump(Q[:,2],1.5825,.013)*q
# em volta dos lábios a malha vinha dobrada sobre si mesma (um bolso em cada canto): os pontos são espalhados de novo, sem dobra (Tutte), e a fundura é a da pele que se vê, mais macia perto dos cantos
from scipy.sparse import coo_matrix,diags,eye; from scipy.sparse.linalg import splu; from scipy import ndimage as nd
A_=coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(n_,n_)).tocsr(); A_.data[:]=1; Lp=(diags(1/np.maximum(np.asarray(A_.sum(1)).ravel(),1))@A_-eye(n_)).tocsr(); XB,ZB,PB=-.0012,1.5820,.00025
dentro=(((Q[:,0]-XB)/.047)**2+((Q[:,2]-ZB)/.0165)**2<1)&(Q[:,1]<-.030); LX,LZ=480,200; zb=np.full((LZ,LX),9.); T_=sol[I_]; T_=T_[(Q[T_][:,:,1].mean(1)<-.02)&(abs(Q[T_][:,:,2].mean(1)-ZB)<.03)&(abs(Q[T_][:,:,0].mean(1)-XB)<.065)]
w_=np.array([(a,b,24-a-b) for a in range(25) for b in range(25-a)])/24.; p_=np.einsum('sk,tkj->tsj',w_,Q[T_]).reshape(-1,3); gx,gz=((p_[:,0]-XB)/PB+LX/2).astype(int),((p_[:,2]-ZB)/PB+LZ/2).astype(int); k_=(gx>=0)&(gx<LX)&(gz>=0)&(gz<LZ); np.minimum.at(zb,(gz[k_],gx[k_]),p_[k_,1]); fa=zb>8; zb=zb[tuple(nd.distance_transform_edt(fa,return_indices=True)[1])]
g1,g2=nd.gaussian_filter(zb,2),nd.gaussian_filter(zb,11); xs,zs=np.meshgrid((np.arange(LX)-LX/2)*PB,(np.arange(LZ)-LZ/2)*PB); k_=np.clip(1.25*np.exp(-((abs(xs)-.0315)/.0095)**2-(zs/.0085)**2),0,1); zb=g1*(1-k_)+g2*k_
f=np.where(dentro)[0]; r=np.where(~dentro)[0]; lu=splu(Lp[f][:,f].tocsc()); [Q.__setitem__((f,k),lu.solve(-(Lp[f][:,r]@Q[r,k]))) for k in(0,2)]; Q[f,1]=nd.map_coordinates(zb,[(Q[f,2]-ZB)/PB+LZ/2-.5,(Q[f,0]-XB)/PB+LX/2-.5],order=1); print('LOG volta da boca',len(f))
P0=P; P=Q[sol]; muda=np.linalg.norm(P-P0,axis=1)>2e-5; fn=np.cross(P[I_[:,1]]-P[I_[:,0]],P[I_[:,2]]-P[I_[:,0]]); nn=np.stack([sum(np.bincount(sol[I_[:,k]],fn[:,j],n_) for k in range(3)) for j in range(3)],1); N=np.where(muda[:,None],un(nn[sol]),N); print('LOG boca ajustada',int(muda.sum()),'mm',(np.linalg.norm(P-P0,axis=1).max()*1000).round(2))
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
        for l in(0,1): c=vem(np.array([[(MD.OLHO[l][0]+MD.OLHO[l][1])/2,0,MD.OLHO[l][2]]]))[0]; c[2]+=.0008; m=e==bool(l); uv[m]=np.stack([(q[m,0]-c[0])/R_IRIS,(q[m,2]-c[2])/R_IRIS],1); print('LOG olho',l,c.round(4),'frente',q[m,1].min().round(4))
        poe(G2,B2,A['TEXCOORD_0'],uv)
        falta=-ler(G2,B2,A['TEXCOORD_1']).min(1); q[:,1]+=np.interp(falta,[.06,.25,.7],[0,.0030,.0080]) # fora da abertura o globo recua, para não furar a bochecha
    if G2['materials'][p['material']]['name']=='M_Boca': q[:,1]+=np.interp(abs(q[:,0]+.0012),[.016,.023,.030],[0,.0035,.0090]) # por dentro dos cantos a boca recua, para não furar a pele
    poe(G2,B2,A['POSITION'],volta(q)); poe(G2,B2,A['NORMAL'],volta(nr))
fim=vira(ler(G2,B2,G2['meshes'][0]['primitives'][0]['attributes']['POSITION'])); a_=np.unique(np.round(P[P[:,2]<1.42]*2000),axis=0); b_=np.unique(np.round(fim[fim[:,2]<1.42]*2000),axis=0); print('LOG corpo antes',len(a_),'depois',len(b_)); assert abs(P.min(0)-fim.min(0)).max()<.002 and abs(P.max(0)-fim.max(0)).max()<.004,'o corpo saiu do lugar'
G2['materials'][0]['name']='M_Roveda'; print('LOG peças',[m_['name'] for m_ in G2['materials']]) # o corpo é achado no jogo por esse nome
salva(G2,B2,SAI); print('LOG',SAI,round(os.path.getsize(SAI)/1e6,1),'MB')

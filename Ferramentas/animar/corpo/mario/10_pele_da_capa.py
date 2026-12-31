# os pontos da pele e do uniforme por baixo da capa: DKManto os leva com os ossos e não deixa o pano passar para dentro deles. As bolas de 9_capa.py são um corpo grosseiro, sem escápulas nem ombros.
# Roda depois de 9_capa.py, na raiz do projeto: uv run --no-project --with numpy --with scipy python Ferramentas/animar/corpo/mario/10_pele_da_capa.py
import json,struct,numpy as np
from scipy.spatial import cKDTree as KD
LADO=2.9 # cm entre um ponto e o seguinte
raw=open('Fonte/Modelos/SK_Mario.glb','rb').read(); n=struct.unpack('<I',raw[12:16])[0]; g=json.loads(raw[20:20+n]); b=28+n
def acc(i):
    a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; t=np.dtype({5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]); c={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]; st=v.get('byteStride',t.itemsize*c)
    r=np.lib.stride_tricks.as_strided(np.frombuffer(raw,'u1',(a['count']-1)*st+t.itemsize*c,b+v.get('byteOffset',0)+a.get('byteOffset',0)),(a['count'],t.itemsize*c),(st,1)).copy().view(t).reshape(-1,c); return r/{5121:255.,5123:65535.}[a['componentType']] if a.get('normalized') else r
corpo=next(p for p in g['meshes'][0]['primitives'] if g['materials'][p['material']]['name']=='M_Mario')['attributes']; ue=lambda x:x[:,[0,2,1]].astype(float) # X esquerda, Y frente, Z cima
v,nr=ue(acc(corpo['POSITION']))*100,ue(acc(corpo['NORMAL'])); j,w=acc(corpo['JOINTS_0']).astype(int),acc(corpo['WEIGHTS_0']).astype(float); nomes=[g['nodes'][k]['name'] for k in g['skins'][0]['joints']]
arq='Content/Dados/capa_mario.json'; J=json.load(open(arq,encoding='utf8')); P=np.array([x[:3] for x in J['nos']]); F=np.array([x[3:6] for x in J['nos']])
# só o que está debaixo do pano, olhando para o mesmo lado que ele
d,q=KD(P).query(v); serve=(d<10)&((nr*F[q]).sum(1)>.2)&(v[:,2]>96)&(v[:,2]<151); mao=np.array(['Hand' in x or x in('Head','HeadTop_End') for x in nomes]); serve&=(w*mao[j]).sum(1)<.3; idx=np.where(serve)[0]; V=v[idx]
# o mais longe dos que já há, até o espaço ser LADO; prefere o que está mais para fora (a dobra de cima, não a de baixo)
alto=KD(V).query_ball_point(V,1.6); fora=np.array([((V[a]-V[i])@nr[idx[i]]).max() for i,a in enumerate(alto)]); bom=np.where(fora<.35)[0]; B=V[bom]
pega=[int(B[:,1].argmin())]; dm=np.linalg.norm(B-B[pega[0]],axis=1)
while dm.max()>LADO: k=int(dm.argmax()); pega.append(k); dm=np.minimum(dm,np.linalg.norm(B-B[k],axis=1))
esc=idx[bom[pega]]; T=KD(v); viz=T.query_ball_point(v[esc],2.2); N=np.array([nr[a][(nr[a]@nr[e])>.2].mean(0) for a,e in zip(viz,esc)]); N/=np.linalg.norm(N,axis=1)[:,None]
ossos=J['ossos']; pele=[]
for e,nn in zip(esc,N):
    x=[round(float(c),2) for c in v[e]]+[round(float(c),3) for c in nn]
    for k in np.argsort(-w[e])[:4]:
        if w[e,k]>.02:
            o=nomes[j[e,k]]; ossos.append(o) if o not in ossos else None; x+=[ossos.index(o),round(float(w[e,k]),3)]
    pele.append(x)
J['pele']=pele
if 'pele:' not in J['_leia']: J['_leia']+=' pele: pontos do uniforme por baixo do pano (10_pele_da_capa.py): lugar, para fora, e pares de osso e peso.'
c=lambda x:json.dumps(x,ensure_ascii=False,separators=(',',':')); open(arq,'w',encoding='utf8',newline='\n').write('{\n'+',\n'.join(f'{c(k)}: {c(x)}' for k,x in J.items())+'\n}\n'); print('pontos da pele',len(pele),'ossos',ossos)

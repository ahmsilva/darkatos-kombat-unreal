# lê e grava .glb só com o numpy. Pontos em metros, no modelo parado: X para a esquerda dele, Y para trás, Z para cima
import json,struct,io,numpy as np
TIPO={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}; QTD={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
vira=lambda p:np.stack([p[:,0],-p[:,2],p[:,1]],1).astype(float); volta=lambda p:np.stack([p[:,0],p[:,2],-p[:,1]],1).astype('<f4')
class Abre:
    def __init__(s,arq): b=open(arq,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; s.G=json.loads(b[20:20+n]); s.B=b[28+n:]
    def ler(s,i): a=s.G['accessors'][i]; v=s.G['bufferViews'][a['bufferView']]; c=QTD[a['type']]; return np.frombuffer(s.B,TIPO[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
    def bytes_da_imagem(s,i): v=s.G['bufferViews'][s.G['images'][i]['bufferView']]; o=v.get('byteOffset',0); return s.B[o:o+v['byteLength']]
    def imagem(s,i): from PIL import Image; return np.array(Image.open(io.BytesIO(s.bytes_da_imagem(i))).convert('RGB'))
    def pesos(s,at):
        J,W=s.ler(at['JOINTS_0']).astype(int),s.ler(at['WEIGHTS_0']); w=np.zeros((len(J),len(s.G['skins'][0]['joints']))); np.add.at(w,(np.arange(len(J))[:,None],J),W); return w
class Grava:
    def __init__(s): s.vistas=[]; s.dados=[]; s.tam=0; s.ACC=[]
    def bruto(s,q,alvo=None): s.vistas.append({'buffer':0,'byteOffset':s.tam,'byteLength':len(q),**({'target':alvo} if alvo else {})}); q=q+b'\0'*(-len(q)%4); s.dados.append(q); s.tam+=len(q); return len(s.vistas)-1
    def poe(s,x,tipo,comp=5126,alvo=34962,mm=False):
        x=np.asarray(x).astype(TIPO[comp]); a={'bufferView':s.bruto(x.tobytes(),alvo),'componentType':comp,'count':len(x),'type':tipo}
        if mm: x=x.reshape(len(x),-1); a['min'],a['max']=x.min(0).tolist(),x.max(0).tolist()
        s.ACC.append(a); return len(s.ACC)-1
    def fecha(s,G,sai):
        G['accessors'],G['bufferViews'],G['buffers']=s.ACC,s.vistas,[{'byteLength':s.tam}]; j=json.dumps(G,separators=(',',':'),ensure_ascii=False).encode(); j+=b' '*(-len(j)%4)
        with open(sai,'wb') as f: f.write(struct.pack('<4sIIII',b'glTF',2,28+len(j)+s.tam,len(j),0x4E4F534A)+j+struct.pack('<II',s.tam,0x4E4942)); f.writelines(s.dados)
        return (28+len(j)+s.tam)/1e6

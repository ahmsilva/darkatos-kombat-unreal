# o clipe de descanso dos menus: o corpo vem do Dedos, que lá se chama Pose_Heroi; aqui ele passa a se chamar Repouso, como o dos outros. Os braços são os da pose repouso_roveda, que bracos.py põe em seguida
#   uv run --no-project python Ferramentas/animar/corpo/roveda/18_repouso.py Fonte/Modelos/SK_Roveda.glb
import json,struct,sys
b=open(sys.argv[1],'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); nomes=[a['name'] for a in j['animations']]
if 'Repouso' in nomes: print('já tem Repouso'); sys.exit()
j['animations'][nomes.index('Pose_Heroi')]['name']='Repouso'; t=json.dumps(j,separators=(',',':')).encode(); t+=b' '*(-len(t)%4); resto=b[20+n:]
open(sys.argv[1],'wb').write(b[:8]+struct.pack('<I',20+len(t)+len(resto))+struct.pack('<I',len(t))+b[16:20]+t+resto); print('Pose_Heroi agora é Repouso')

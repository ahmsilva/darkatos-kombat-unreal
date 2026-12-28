# junta malha, texturas, esqueleto com dedos e as animações antigas convertidas num SK_<quem>.glb (DK_QUEM, ou Boris)
import os,bpy,sys,json,struct,numpy as np,math
from mathutils import Quaternion as Q,Vector as V,Matrix
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); import armadura
S,velho,sai=sys.argv[-3:]; QUEM=os.environ.get('DK_QUEM','Boris')
b=open(velho,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; A=json.loads(b[20:20+n]); BIN=b[28+n:]
def ler(i):
    a=A['accessors'][i]; v=A['bufferViews'][a['bufferView']]; c={'SCALAR':1,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); return np.frombuffer(BIN,'<f4',a['count']*c,o).reshape(-1,c)
Z=np.load(S+'/rig.npz'); W,N,co,tri=Z['W'],list(Z['N']),Z['co'],Z['tri']; Jn=list(Z['J']); P=dict(zip(Jn,Z['P'])); g=lambda p:V((p[0],p[2],-p[1])); H={k:g(h) for k,h in zip(Jn,Z['H'])}
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); m=bpy.data.objects['b'].data; m.vertices.foreach_set('co',co.ravel().astype(np.float32)); m.update()
nor=np.empty(len(co)*3,np.float32); m.vertices.foreach_get('normal',nor); nor=nor.reshape(-1,3); U=np.empty(len(tri)*6,np.float32); m.uv_layers[0].data.foreach_get('uv',U); U=U.reshape(-1,2)
# ---- esqueleto
velhos=[x['name'] for x in A['nodes']]; NOS=[dict(x) for x in A['nodes']]; ov={}; paiV={c:i for i,x in enumerate(A['nodes']) for c in x.get('children',[])}
def lugar(i): return V(A['nodes'][i].get('translation',(0,0,0)))+(lugar(paiV[i]) if i in paiV else V())
ov={x['name']:lugar(i) for i,x in enumerate(A['nodes'])}
prox={}
for L in('Left','Right'): prox.update({L+'Arm':L+'ForeArm',L+'ForeArm':L+'Hand',L+'UpLeg':L+'Leg',L+'Leg':L+'Foot'})
C={k:(H[f]-H[k]).rotation_difference(ov[f]-ov[k]) for k,f in prox.items()}
for L in('Left','Right'): C[L+'Hand']=C[L+'ForeArm']
Id=Q()
idx={x:i for i,x in enumerate(velhos)}; ESPADA='EspadaMao' in idx
for k in Jn:
    if k not in idx: idx[k]=len(NOS); NOS.append({'name':k}); NOS[idx[P[k]]].setdefault('children',[]); NOS[idx[P[k]]]['children']=NOS[idx[P[k]]]['children']+[idx[k]]
    NOS[idx[k]]['translation']=list(H[k]-(H[P[k]] if P[k] else V()))
# ---- mãos
def base(L):
    s=1 if L=='Left' else -1; h=H[L+'Hand']; d=(H[L+'HandMiddle1']-h).normalized(); la=H[L+'HandPinky1']-H[L+'HandIndex1']; la=(la-d*la.dot(d)).normalized(); pa=d.cross(la).normalized(); return d,(-pa if pa.x*s>0 else pa),la
MAOS=json.load(open(S+'/maos.json',encoding='utf8'))['maos']
def mao(L,p):
    d,pa,la=base(L); R={}; pg=[V(p[16+3*i:19+3*i]) for i in range(3)]; T=[H[L+f'HandThumb{i}'] for i in(1,2,3)]; T.append(T[2]*2-T[1]); ant=Q()
    for j in range(3):
        v=pg[j]; G=(T[j+1]-T[j]).rotation_difference(ant.inverted()@(d*v[0]+pa*v[1]+la*v[2])); R[L+f'HandThumb{j+1}']=G; ant=ant@G
    for k,n_ in enumerate(('Index','Middle','Ring','Pinky')):
        F=[H[L+f'Hand{n_}{j}'] for j in(1,2,3)]; ax=None
        for j in range(3): a=((F[j+1]-F[j]) if j<2 else (F[2]-F[1])).normalized(); R[L+f'Hand{n_}{j+1}']=Q(a.cross(pa).normalized(),math.radians(p[k*4+j]))
        a=(F[1]-F[0]).normalized(); R[L+f'Hand{n_}1']=Q(pa,math.atan2(a.cross(d).dot(pa),a.dot(d))*p[k*4+3])@R[L+f'Hand{n_}1']
    return R
# espada: mesmo giro no mundo, com o cabo no oco da mão fechada
if ESPADA:
    ch=C['RightHand'].inverted(); d,pa,la=base('Right'); meio=(H['RightHandMiddle1']+H['RightHandRing1'])/2; cabo=meio+pa*.033-d*.038
    eo=A['nodes'][idx['EspadaMao']]; r0=Q((eo['rotation'][3],*eo['rotation'][:3])); lam=ch@(r0@V((0,0,1))); print('LOG lâmina antiga na mão nova: d',round(lam.dot(d),2),'pa',round(lam.dot(pa),2),'la',round(lam.dot(la),2)); 
    # a lâmina sai pelo lado do indicador, reta pelo túnel dos dedos
    gume=ch@(r0@V((0,1,0))); print('LOG gume d',round(gume.dot(d),2),'pa',round(gume.dot(pa),2),'la',round(gume.dot(la),2)); alvo_l=(-la+d*max(-.6,min(.6,lam.dot(d)))).normalized(); AJ=lam.rotation_difference(alvo_l); print('LOG ajuste',round(math.degrees(AJ.angle),1))
    espq=AJ@ch@r0; NOS[idx['EspadaMao']].update(translation=list(cabo-H['RightHand']),rotation=[espq.x,espq.y,espq.z,espq.w])
# ---- gravação
bufs=[]; vs=[]; ac=[]
def poe(a,tipo,comp=5126,alvo=None,mm=False):
    d=a.tobytes(); o=sum(map(len,bufs)); vs.append({'buffer':0,'byteOffset':o,'byteLength':len(d),**({'target':alvo} if alvo else {})}); bufs.append(d+b'\0'*(-len(d)%4)); c=len(a) if a.ndim>1 or tipo=='SCALAR' else 1
    ac.append({'bufferView':len(vs)-1,'componentType':comp,'count':c,'type':tipo,**({'min':np.atleast_1d(a.min(0)).tolist(),'max':np.atleast_1d(a.max(0)).tolist()} if mm else {})}); return len(ac)-1
cant=tri.ravel(); ch_=np.concatenate([cant[:,None].astype(np.int64),np.round(U*65536).astype(np.int64)],1); _,pri,inv=np.unique(ch_,axis=0,return_index=True,return_inverse=True); vi=cant[pri]
f=lambda a:np.stack([a[:,0],a[:,2],-a[:,1]],1).astype('<f4'); pos=f(co[vi]); nn=f(nor[vi]); uv=U[pri].copy(); uv[:,1]=1-uv[:,1]
Js=[idx[x] for x in Jn if x in velhos]+[idx[x] for x in('EspadaMao','Bainha') if ESPADA]; Js=sorted(set(Js))+sorted(idx[x] for x in Jn if x not in velhos); jd={i:k for k,i in enumerate(Js)}
o4=np.argsort(-W[vi],axis=1)[:,:4]; pw=np.take_along_axis(W[vi],o4,1).astype('<f4'); pw/=pw.sum(1)[:,None]; nj=np.array([jd[idx[x]] for x in N]); jj=nj[o4].astype('<u2'); jj[pw==0]=0
at={'POSITION':poe(pos,'VEC3',alvo=34962,mm=True),'NORMAL':poe(nn,'VEC3',alvo=34962),'TEXCOORD_0':poe(uv.astype('<f4'),'VEC2',alvo=34962),'JOINTS_0':poe(jj,'VEC4',5123,34962),'WEIGHTS_0':poe(pw,'VEC4',alvo=34962)}; ind=poe(inv.ravel().astype('<u4'),'SCALAR',5125,34963); print('LOG pontos',len(vi),'triângulos',len(tri),'ossos',len(Js))
if 'LeftEye' in Jn: # rosto visto de frente, numa janela de 18 cm em volta dos olhos: é onde o material desenha a visão de calor (T_Olhos). O segundo diz o quanto o ponto é rosto
    q=co[vi]; oz=Z['H'][Jn.index('LeftEye')][2]; s_=lambda x:np.clip(x,0,1)**2*(3-2*np.clip(x,0,1)); face=s_((-.02-q[:,1])/.03)*s_((.089-abs(q[:,0]))/.004)*s_((.089-abs(q[:,2]-oz))/.004)
    at['TEXCOORD_1']=poe(np.clip(np.stack([(q[:,0]+.09)/.18,(oz+.09-q[:,2])/.18],1),-1,2).astype('<f4'),'VEC2',alvo=34962); at['TEXCOORD_2']=poe(np.stack([face,face*0],1).astype('<f4'),'VEC2',alvo=34962); print('LOG pontos do rosto',int((face>.5).sum()))
paiN={c:i for i,x in enumerate(NOS) for c in x.get('children',[])}
def mundo(i):
    x=NOS[i]; r=x.get('rotation',(0,0,0,1)); M=Matrix.Translation(x.get('translation',(0,0,0)))@Q((r[3],*r[:3])).to_matrix().to_4x4(); return mundo(paiN[i])@M if i in paiN else M
ibm=np.array([np.array(mundo(i).inverted()).T.ravel() for i in Js],'<f4'); iv=poe(ibm,'MAT4')
imgs=[]
for k in(f'T_{QUEM}_Cor',f'T_{QUEM}_Normal',f'T_{QUEM}_ORM'): d=open(f'{S}/bake/{k}.png','rb').read(); o=sum(map(len,bufs)); vs.append({'buffer':0,'byteOffset':o,'byteLength':len(d)}); bufs.append(d+b'\0'*(-len(d)%4)); imgs.append({'name':k,'mimeType':'image/png','bufferView':len(vs)-1})
# ---- animações
qm=lambda a,b:np.stack([a[...,3]*b[...,0]+a[...,0]*b[...,3]+a[...,1]*b[...,2]-a[...,2]*b[...,1],a[...,3]*b[...,1]-a[...,0]*b[...,2]+a[...,1]*b[...,3]+a[...,2]*b[...,0],a[...,3]*b[...,2]+a[...,0]*b[...,1]-a[...,1]*b[...,0]+a[...,2]*b[...,3],a[...,3]*b[...,3]-a[...,0]*b[...,0]-a[...,1]*b[...,1]-a[...,2]*b[...,2]],-1)
ar=lambda q:np.array([q.x,q.y,q.z,q.w]); rot=lambda q,v:np.array([list(q@V(x)) for x in v])
def maos_do_clipe(nome):
    if nome=='Repouso' and QUEM=='Marcao': return 'punho','relaxa' # braços cruzados: a esquerda fica escondida embaixo do braço
    if nome=='Repouso' and QUEM=='Mario': return 'relaxa','espada' # descansa com a espada na mão
    if nome=='Repouso' or nome=='Vitoria': return 'relaxa','relaxa'
    if nome=='Guarda': return 'pronta','pronta'
    if nome=='Trovao_Prepara': return 'bainha','espada'
    if any(k in nome for k in('talho','volta','sobe','desce','saque','lua','raioCai','ciclone','estoca','Raio_','Corta','Cena_tempestade')): return 'punho','espada'
    return 'punho','punho'
# o raio gigante do Marcão sai das palmas: de quando ele abre os braços até o fim do raio o pulso dobra para trás (tempos de Cena.cpp). Segundos: começa, termina de dobrar, começa a voltar, volta
PALMAS={'Cena_flash':(1.95,2.3,7.7,8.0),'Cena_flash_Final':(-1,0,5.55,5.6)} if QUEM=='Marcao' else {}
def palma_para_a_frente(lado,v,t,quando):
    d,pa,_=base(lado); eixo=d.cross(-pa).normalized(); k=np.interp(t,quando,(0,1,1,0)); k=np.radians(68*k*k*(3-2*k))/2
    return qm(v,np.concatenate([np.array(eixo)*np.sin(k)[:,None],np.cos(k)[:,None]],1))
AN=[]
for a in A['animations']:
    sm=[];cn=[];ent={};giro={}
    for c in a['channels']:
        s=a['samplers'][c['sampler']]; i=c['target']['node']; nome=velhos[i]; v=ler(s['output']).astype(float); tr=s['input']
        if tr not in ent: t_=ler(tr); ent[tr]=poe(t_.ravel().astype('<f4'),'SCALAR',mm=True); T_=t_.ravel()
        if c['target']['path']=='rotation':
            if nome=='EspadaMao': pre=AJ@ch; v=qm(np.broadcast_to(ar(pre),v.shape),v)
            else:
                pq=velhos[paiV[i]] if i in paiV else None; v=qm(qm(np.broadcast_to(ar(C.get(pq,Id).inverted()),v.shape),v),np.broadcast_to(ar(C.get(nome,Id)),v.shape)) if nome!='Bainha' else v
        elif nome=='EspadaMao': v=np.broadcast_to(np.array(list(cabo-H['RightHand'])),v.shape).copy()
        elif nome=='Hips': v=v+np.array(H['Hips']-ov['Hips'])*(QUEM!='Boris') # o quadril novo fica um pouco para o lado do antigo
        elif nome!='Bainha': print('LOG translação em',nome)
        if nome in('LeftHand','RightHand') and a['name'] in PALMAS and c['target']['path']=='rotation': v=palma_para_a_frente(nome[:-4],v,ler(tr).ravel(),PALMAS[a['name']])
        if c['target']['path']=='rotation': giro[nome]=(ent[tr],ler(tr).ravel(),v)
        sm.append({'input':ent[tr],'output':poe(v.astype('<f4'),'VEC4' if v.shape[1]==4 else 'VEC3'),'interpolation':'LINEAR'}); cn.append({'sampler':len(sm)-1,'target':{'node':i,'path':c['target']['path']}})
    if 'AbaFrente' in Jn: # as peças soltas da armadura acompanham o braço e as coxas deste clipe
        def solta(k,entrada,v): sm.append({'input':entrada,'output':poe(v.astype('<f4'),'VEC4'),'interpolation':'LINEAR'}); cn.append({'sampler':len(sm)-1,'target':{'node':idx[k],'path':'rotation'}})
        for L in('Left','Right'): e,_,v=giro[L+'Arm']; solta(L+'Ombreira',e,armadura.ombreira(v,H[L+'ForeArm']-H[L+'Arm']))
        e,t1,ce=giro['LeftUpLeg']; _,t2,cd=giro['RightUpLeg']; assert len(t1)==len(t2) and abs(t1-t2).max()<1e-5,a['name']
        for k,v in armadura.abas(ce,cd,H['LeftLeg']-H['LeftUpLeg'],H['RightLeg']-H['RightUpLeg']).items(): solta(k,e,v)
    e_,d_=maos_do_clipe(a['name']); dur=float(T_[-1]); vivo=a['name'] in('Repouso','Guarda','Vitoria'); K=np.linspace(0,dur,33 if vivo else 2); te=poe(K.astype('<f4'),'SCALAR',mm=True)
    for L,qual,fz in(('Left',e_,.0),('Right',d_,1.9)):
        qs=[]
        for t in K:
            p=np.array(MAOS[qual],float)
            if vivo:
                for k in range(4): w_=math.sin(2*math.pi*t/dur+fz-k*.55); p[k*4]+=w_*3; p[k*4+1]+=w_*4; p[k*4+2]+=w_*2.5
            qs.append(mao(L,p))
        for k in qs[0]:
            v=np.array([ar(x[k]) for x in qs]); 
            for i in range(1,len(v)):
                if v[i]@v[i-1]<0: v[i]*=-1
            sm.append({'input':te,'output':poe(v.astype('<f4'),'VEC4'),'interpolation':'LINEAR'}); cn.append({'sampler':len(sm)-1,'target':{'node':idx[k],'path':'rotation'}})
    AN.append({'name':a['name'],'samplers':sm,'channels':cn})
G={'asset':{'version':'2.0','generator':'Darkatos f9'},'scene':0,'scenes':A['scenes'],'nodes':NOS,'skins':[{'name':'Armature','inverseBindMatrices':iv,'skeleton':1,'joints':Js}],'materials':A['materials'],'textures':A['textures'],'samplers':A['samplers'],'images':imgs,'meshes':[{'name':'Body','primitives':[{'attributes':at,'mode':4,'material':0,'indices':ind}]}],'animations':AN,'accessors':ac,'bufferViews':vs}
B=b''.join(bufs); G['buffers']=[{'byteLength':len(B)}]; t=json.dumps(G,separators=(',',':')).encode(); t+=b' '*(-len(t)%4); open(sai,'wb').write(b'glTF'+struct.pack('<II',2,28+len(t)+len(B))+struct.pack('<I',len(t))+b'JSON'+t+struct.pack('<I',len(B))+b'BIN\0'+B); print('LOG quadril',[round(k,4) for k in H['Hips']-ov['Hips']]); print('LOG gravado',len(B)>>20,'MB',len(AN),'animações')

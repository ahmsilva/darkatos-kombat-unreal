# pinta a pele do rosto do Raff Lendário, visto de frente numa janela de 22 cm: 93 pontos por centímetro (2K) em cor/poros e 1K nas rugas dinâmicas. Rode no Blender:
#   blender -b --factory-startup -P 14_pele.py -- SK_Lendario.glb pasta_de_saida     SK_Lendario.glb: como estava antes de 13_rosto.py
# As contas de sombra e ruga são as do Boris: o rosto do Raff é esticado (REGUA) até os olhos, o nariz e a boca caírem no mesmo lugar dos dele. A barba é a da foto do modelo.
import json,struct,sys,os,zlib,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import medidas as MD
ARG=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]; ENTRA,PASTA=ARG[:2]; N=2048; M=1024; LADO=MD.LADO_JAN; X0=MD.X0; ZT=MD.ZT; rng=np.random.default_rng(41); f4=np.float32; QUEM=os.environ.get('DK_QUEM_ROSTO','Lendario'); RAFF=QUEM=='Raff'; MARIO=QUEM=='Mario'; ROVEDA=QUEM=='Roveda' # o Raff: barba loira e pele mais viva; o Mario: a mesma pele viva, com a boca, a sobrancelha e a barba rala da foto dele
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
b=open(ENTRA,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=b[28+n:]
def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]; return np.frombuffer(B,{5126:'<f4',5125:'<u4'}[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
if ARG[2:]: F=np.load(ARG[2]) # a foto já aberta, para repetir depressa
else:
    import bpy; v=G['bufferViews'][G['images'][0]['bufferView']]; im=bpy.data.images.new('x',1,1); im.pack(data=B[v['byteOffset']:v['byteOffset']+v['byteLength']],data_len=v['byteLength']); im.source='FILE'; im.colorspace_settings.name='Non-Color'; L,A=im.size; q=np.empty(L*A*4,f4); im.pixels.foreach_get(q); F=(q.reshape(A,L,4)[::-1,:,:3]*255+.5).astype(np.uint8)
# ---- a cor que o modelo já tem, vista de frente (glTF: X=esq, Y=cima, Z=frente)
p=G['meshes'][0]['primitives'][0]; P=ler(p['attributes']['POSITION']); U=ler(p['attributes']['TEXCOORD_0'])*F.shape[0]; I=ler(p['indices']).reshape(-1,3).astype(int); X=(P[:,0]-X0+LADO/2)/LADO*M; Y=(ZT-P[:,1])/LADO*M; Z=P[:,2]
cor=np.zeros((M,M,3),f4); fun=np.full((M,M),-9.,f4); q=np.stack([X,Y],1)[I]; I=I[(q.max(1)>0).all(1)&(q.min(1)<M).all(1)&(Z[I].min(1)>-.02)]
q=F[np.clip(U[:,1].astype(int),0,F.shape[0]-1),np.clip(U[:,0].astype(int),0,F.shape[0]-1)]/255.; I=I[~(q[I][...,1]>q[I][...,0]*1.12).any(1)] # as mechas verdes não tapam a testa
for t in I:
    x,y=X[t],Y[t]; x0,x1,y0,y1=max(int(x.min()),0),min(int(x.max())+2,M),max(int(y.min()),0),min(int(y.max())+2,M); det=(x[0]-x[2])*(y[1]-y[2])-(x[1]-x[2])*(y[0]-y[2])
    if abs(det)<1e-6 or x1<=x0 or y1<=y0: continue
    xx,yy=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5); a=((y[1]-y[2])*(xx-x[2])+(x[2]-x[1])*(yy-y[2]))/det; c=((y[2]-y[0])*(xx-x[2])+(x[0]-x[2])*(yy-y[2]))/det; w=np.stack([a,c,1-a-c],-1); z=w@Z[t]; d=(w.min(-1)>-.02)&(z>fun[y0:y1,x0:x1])
    if d.any(): uv=np.clip((w[d]@U[t]).astype(int),0,F.shape[0]-1); fun[y0:y1,x0:x1][d]=z[d]; cor[y0:y1,x0:x1][d]=F[uv[:,1],uv[:,0]]/255.
def borra(a,s,sy=None): # desfoque de gauss: s pontos na horizontal, sy na vertical
    A,L=a.shape[:2]; k=np.exp(-2*np.pi**2*((np.fft.rfftfreq(L)[None]*s)**2+(np.fft.fftfreq(A)[:,None]*(s if sy is None else sy))**2)).astype(f4)
    if a.ndim==3: return np.stack([borra(a[...,i],s,sy) for i in range(a.shape[2])],-1)
    return np.fft.irfft2(np.fft.rfft2(a)*k,a.shape).astype(f4)
g=(np.arange(M)+.5)/M*LADO; xr,zr=np.meshgrid(X0+g-LADO/2,ZT-g); xr,zr=xr.astype(f4),zr.astype(f4); axr=abs(xr-X0); pm=M/LADO # pontos por metro
# REGUA: de onde é no Raff para onde é no Boris (queixo, boca, base e ponta do nariz, olhos, sobrancelha, cabelo). Daqui para baixo x, dx, ax e z são os do Boris
z=np.interp(zr,(1.440,1.488,1.5345,1.554,1.5615,1.5898,1.602,1.645,1.70),(1.49,1.540,1.5898,1.6075,1.616,1.6537,1.670,1.728,1.79)).astype(f4); dx=((xr-X0)*np.interp(zr,(1.5345,1.554,1.5898),(1.315,1.12,.907))).astype(f4); x=X0+dx; ax=abs(dx)
vinco=lambda x_:1.5898-.8*np.minimum(abs(x_-X0),.036)**2-900*np.minimum(abs(x_-X0),.036)**4
lum=cor@np.array([.3,.59,.11],f4); quente=cor[...,0]-cor[...,2]; ha=fun>-5; esp=lambda a:a[:,::-1]
barbado=ha&(zr<1.556)&(lum<.47)|ha&(zr<1.512); FB=np.clip(borra(barbado.astype(f4),.0016*pm)*1.25,0,1)*(1-ss(1.548,1.558,zr)) # onde vale a barba da foto
if ROVEDA: FB*=.30*(1-ss(1.498,1.512,zr))+.0 # cara lisa: da foto fica só a sombra leve debaixo do queixo
pele=ha&(lum>.43)&(lum<.80)&(quente>.13)&(quente<.45)&(cor[...,1]<cor[...,0]*.86); oculos=(zr>1.566)&(zr<1.6135)&(axr<.064); nariz_=(abs(zr-1.557)<.009)&(axr<.019); labio=(abs(z-vinco(x))<.0105)&(ax<.034)
boa=(pele&~oculos&~nariz_&~labio&~(FB>.15)).astype(f4)
boa*=1-ss(.002,.0,borra(boa,3)*.004) # beiras de mancha não valem
s=.0060*pm; num=borra((cor*boa[...,None])+esp(cor*boa[...,None]),s); den=borra(boa+esp(boa),s); s2=.018*pm; n2=borra((cor*boa[...,None])+esp(cor*boa[...,None]),s2); d2=borra(boa+esp(boa),s2); longe=n2/np.maximum(d2,1e-4)[...,None]; base=np.where((den>.02)[...,None],num/np.maximum(den,.02)[...,None],longe); k=ss(.05,.5,den)[...,None]; base=base*k+longe*(1-k); base=borra(base,.0014*pm)
med=np.median(cor[boa>.5],0); print('LOG pele',med.round(3))
# o rosto ganha as cores que o sangue dá: nariz, maçãs e queixo mais quentes, testa mais clara e amarela, olheiras mais finas
g2=lambda cx,cz,rx,rz:np.exp(-((ax-cx)/rx)**2-((z-cz)/rz)**2)
base=base*.72+med*.28; q=np.clip(.75*g2(0,1.616,.016,.013)+.55*g2(.042,1.622,.022,.018)+.32*g2(0,1.556,.020,.012),0,1)[...,None]; base=base*(1-q*np.array([-.030,.072,.062],f4)); base*=1+.025*g2(0,1.698,.050,.022)[...,None]*np.array([1,1,.6],f4)
q=(.75*np.exp(-((ax-.031)/.017)**2-((z-1.6435)/.0055)**2)+.52*np.exp(-((ax-.032)/.020)**2-((z-1.6615)/.006)**2))[...,None]; base*=1-q*np.array([.11,.19,.14],f4) # em volta dos olhos a pele é fina
barba=np.clip(FB,0,1)*.55
foto_b=.5*cor+.5*borra(cor*ha[...,None],.0008*pm) # a barba é a da foto
if RAFF: # a da foto é preta: o claro e o escuro dela ficam, a cor vira loira
    lb=foto_b@np.array([.3,.59,.11],f4); k=ss(.06,.42,lb)[...,None]; loira=np.array([.375,.268,.172],f4)*(1-k)+np.array([.640,.480,.335],f4)*k; w=(1-ss(.24,.46,borra(lb,.0006*pm)))[...,None]; foto_b=base*(1-w)+loira*w # onde não há pelo fica a pele, senão a bochecha amarela
    v=np.clip(.55*g2(0,1.618,.013,.011)+.40*g2(.0125,1.612,.006,.006)+.42*g2(.046,1.619,.018,.013)+.22*g2(0,1.552,.018,.010),0,1)[...,None]; base=base*(1-v*np.array([-.018,.085,.070],f4)) # mais sangue na ponta e nas asas do nariz, nas maçãs e no queixo
    v=np.clip(.6*g2(.022,1.6055,.013,.010)+.5*g2(0,1.571,.026,.010),0,1)[...,None]; base=base*(1-v*np.array([.045,.030,.012],f4)) # e um tom mais frio em volta da boca
base=base*(1-FB[...,None])+foto_b*FB[...,None]
# lábios: cor medida no modelo do Boris
hc=.0046*np.sqrt(np.clip(1-(dx/.0290)**2,0,1))*(1-.14*np.exp(-(dx/.0030)**2)+.08*np.exp(-((ax-.007)/.004)**2)); hb=.0066*np.clip(1-(dx/.0275)**2,0,1)**.62; hc,hb=(hc*1.24,hb*1.38) if MARIO or ROVEDA else (hc,hb); dz=z-vinco(x); lab=np.where(dz>0,1-ss(.72,1.12,dz/np.maximum(hc,1e-4)),1-ss(.72,1.15,-dz/np.maximum(hb,1e-4)))*(ax<.0295); lab=borra(lab.astype(f4),.00045*pm)
clb=np.array([.620,.372,.338] if MARIO else [.640,.392,.372] if ROVEDA else [.630,.405,.360],f4); clb=np.where((dz>0)[...,None],clb*.90,clb*1.03); base=base*(1-.85*lab[...,None])+clb*.85*lab[...,None]; base*=1-.32*np.exp(-(dz/.0009)**2)[...,None]*(ax<.031)[...,None]; base*=1-.12*np.exp(-((dz+.0095)/.0028)**2-(dx/.013)**2)[...,None]
# a sobrancelha é dos fios (13_rosto.py): embaixo deles, só a sombra
sb=MD.sobrancelha(xr,zr); pelo=np.clip(borra(np.clip(sb,0,1).astype(f4),.0009*pm),0,1); base=base*(1-.62*pelo[...,None])+np.array([.330,.225,.135] if RAFF else [.150,.092,.066],f4)*(.62*pelo)[...,None]
# a raiz dos cílios, o vinco da pálpebra e as narinas
for o in MD.OLHO: # contornos de medidas.py
    m=(xr>o[0]-.001)&(xr<o[1]+.001); cto=ss(0,.45,MD.arco(xr,o)); c,d=zr-MD.alto(xr,o),MD.baixo(xr,o)-zr; base*=1-(.60*np.exp(-(abs(c)/.0009)**2)*m*cto+.30*np.exp(-(abs(d)/.0009)**2)*m*cto)[...,None]*np.array([.9,1.05,1.05],f4); base*=1-(.26*np.exp(-((c-.0030)/.0016)**2)*m*cto)[...,None] # a sombra debaixo da testa pesada
e=np.exp(-((ax-.0098)/.0034)**2-((z-1.6075)/.0017)**2); base*=1-.62*e[...,None]*np.array([.85,1,1],f4) # narinas
# onde a cor nova vale: na pele do rosto; a raiz do cabelo e os lados ficam com a foto do corpo
esv=np.clip(borra((ha&(cor[...,1]>cor[...,0]*1.10)).astype(f4),.0016*pm)*2,0,1); cab=np.zeros_like(xr)
cobre=(1-esv)*ss(1.486,1.496,zr)*(1-ss(1.640,1.652,zr))*(1-ss(.058,.067,axr))*(1-FB*ss(.034,.048,axr))
def grande(a): # de M para N, macio
    r=N//M; i=(np.arange(N)+.5)/r-.5; i0=np.clip(np.floor(i).astype(int),0,M-1); i1=np.clip(i0+1,0,M-1); t=(i-np.floor(i)).astype(f4); a=a.astype(f4); s=(1,)*(a.ndim-2); u=a[i0]*(1-t).reshape(-1,1,*s)+a[i1]*t.reshape(-1,1,*s); return u[:,i0]*(1-t).reshape(1,-1,*s)+u[:,i1]*t.reshape(1,-1,*s)
# ---- o que é miúdo, em N
PN=N/LADO; mm=PN/1000 # pontos por milímetro
def pinga(dens,sx,sy): # dens: quantos por cm2, em M. Cada um é uma manchinha de altura 1, com tamanho sorteado
    d=grande(dens)*(100/PN)**2; r=rng.random((N,N),dtype=f4); a=np.where(r<d,.55+.45*rng.random((N,N),dtype=f4),0).astype(f4); return np.clip(borra(a,sx,sy)*(2*np.pi*sx*sy),0,1.4)
t_=1-np.maximum(lab,cab); nariz=g2(0,1.616,.018,.016); mac=g2(.030,1.622,.022,.018); testa=g2(0,1.698,.05,.02)
poro=pinga((55+110*nariz+70*mac+25*testa)*t_*(1-.5*barba),.085*mm,.10*mm); poro2=pinga((160+90*mac)*t_,.055*mm,.06*mm)
branco=rng.standard_normal((N,N),dtype=f4); norma=lambda a:a/a.std(); malha=norma(borra(branco,.10*mm,.06*mm)-borra(branco,.30*mm,.22*mm)); onda=norma(borra(branco[::-1],1.1*mm)-borra(branco[::-1],3.5*mm)); mancha=norma(borra(branco[:,::-1],2.6*mm)-borra(branco[:,::-1],9*mm))
LB=grande(lab); BA=grande(barba); PL=grande(pelo)
sulco=norma(borra(rng.standard_normal((N,N),dtype=f4),.16*mm,2.2*mm)); sulco=np.minimum(sulco,0)*LB
toco=pinga(68*barba*(1-lab)*(1-.65*pelo),.055*mm,.17*mm); sarda=pinga(.85*t_*(mac+.4*testa+.1),.36*mm,.34*mm)
h=-.050*poro-.018*poro2+.0045*malha*(1-LB)+.012*onda*(1-LB)+.034*sulco+.028*toco # altura em mm
def ruga(cx,cz,dx_,dz_,larg,fundo): # um risco de (cx,cz) andando (dx_,dz_), em metros, dos dois lados do rosto
    c=np.hypot(dx_,dz_); u=(dx_/c,dz_/c); a=(ax-cx)*u[0]+(z-cz)*u[1]; b=-(ax-cx)*u[1]+(z-cz)*u[0]; e=np.exp(-(b/larg)**2)*ss(-.1*c,.2*c,a)*(1-ss(.7*c,1.1*c,a)); return (-fundo*e).astype(f4)
fixas=ruga(.023,1.613,.012,-.020,.0011,.15)+ruga(.049,1.6515,.010,.003,.0004,.045)+ruga(.049,1.6485,.010,-.003,.0004,.045)+ruga(.020,1.6445,.018,-.003,.0005,.055)
for k,zz in enumerate((1.690,1.698,1.706)): fixas+=(-.038*np.exp(-((z-zz-.0012*np.cos(dx*70+k))/.0006)**2)*(1-ss(.018,.042,ax))).astype(f4)
for o in MD.OLHO: fixas+=(-.20*np.exp(-((zr-MD.alto(xr,o)-.0030)/.0006)**2)*ss(0,.35,MD.arco(xr,o))).astype(f4)
h+=grande(borra(fixas,.00022*pm)); INC=.9 # inclinação máxima que cabe na imagem
incl=lambda h,esc=mm:(np.clip((np.roll(h,-1,1)-np.roll(h,1,1))/2*esc/INC*.5+.5,0,1),np.clip((np.roll(h,1,0)-np.roll(h,-1,0))/2*esc/INC*.5+.5,0,1)) # x cresce para a direita da imagem e z para cima
C=grande(base); C*=(1-.13*poro-.05*poro2+.008*malha*(1-LB)+.009*onda+.05*sulco)[...,None]; C*=1+(mancha*.012)[...,None]*np.array([.25,-1,-1],f4); C*=1-sarda[...,None]*np.array([.10,.17,.20],f4); C=C*(1-.58*np.clip(toco,0,1)[...,None])+np.array([.50,.37,.23] if RAFF else [.13,.10,.09],f4)*.58*np.clip(toco,0,1)[...,None]
if RAFF or MARIO or ROVEDA: # manchas de vários tamanhos, vasos bem finos no nariz e nas maçãs e sardas claras: pele de verdade nunca tem uma cor só
    larga=norma(borra(branco[::-1,::-1],5*mm)-borra(branco[::-1,::-1],16*mm)); C*=1+((mancha*.010+larga*.014)*grande(t_))[...,None]*np.array([.30,-1,-1.1],f4); vaso=norma(borra(branco.T,.22*mm,.55*mm)-borra(branco.T,.7*mm,1.6*mm)); vaso=np.clip(1-abs(vaso)*4.5,0,1)*grande(t_*np.clip(.9*g2(.013,1.613,.008,.009)+.55*g2(.044,1.620,.017,.012),0,1)); C*=1-vaso[...,None]*np.array([.005,.060,.050],f4)
    s2=pinga(1.7*t_*np.clip(mac+.55*g2(0,1.622,.014,.012)+.25*testa,0,1),.24*mm,.23*mm); C*=1-s2[...,None]*np.array([.050,.100,.125],f4)

asp=.56-.13*nariz-.07*testa-.05*mac+.04*barba-.20*lab; A_=np.clip(grande(asp)+.10*poro+.012*malha+.03*onda+.10*PL,.2,.95)
fz=ruga(.0050,1.6650,.0022,.017,.0012,.62)+ruga(.0105,1.6680,.0035,.012,.0010,.30)-(.40*np.exp(-((z-1.6605+.05*ax)/.0011)**2)*(1-ss(.006,.012,ax))).astype(f4)+ruga(.0125,1.628,.007,.006,.0008,.32)+ruga(.022,1.617,.014,-.025,.0015,.72)+ruga(.047,1.6535,.012,.006,.0006,.24)+ruga(.047,1.6505,.013,.000,.0006,.26)+ruga(.047,1.6475,.012,-.005,.0006,.22)+ruga(.019,1.643,.022,-.005,.0007,.22)
er=np.zeros_like(x)
for k,zz in enumerate((1.6835,1.6905,1.6975,1.7045)): er-=.55*np.exp(-((z-zz-.0014*np.cos(dx*62+k*1.3)-.10*ax*(ax<.05))/.0010)**2)*(1-ss(.026,.052,ax))
fz,er=borra(fz,.00025*pm),borra(er,.00025*pm) # rugas já nascem macias em 1024: salvar nativo evita 16x de memória desperdiçada
def png(nome,cs):
    a=np.stack([(np.clip(c,0,1)*255+.5).astype(np.uint8) for c in cs],-1); A,L,c=a.shape; d=a.copy(); d[:,1:]-=a[:,:-1]; r=np.concatenate([np.ones((A,1),np.uint8),d.reshape(A,-1)],1).tobytes(); k=lambda t,q:struct.pack('>I',len(q))+t+q+struct.pack('>I',zlib.crc32(t+q)); open(f'{PASTA}/{nome}.png','wb').write(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',L,A,8,6 if c==4 else 2,0,0,0))+k(b'IDAT',zlib.compress(r,4))+k(b'IEND',b'')); print('LOG',nome)
png('T_Rosto_'+QUEM,[C[...,0],C[...,1],C[...,2],grande(cobre)]); png(f'T_Rosto_{QUEM}_D',[*incl(h),A_,PL]); png(f'T_Rosto_{QUEM}_R',[*incl(fz,pm/1000),*incl(er,pm/1000)])

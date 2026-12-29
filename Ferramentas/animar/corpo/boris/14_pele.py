# pinta a pele do rosto do Boris, visto de frente numa janela de 22 cm: 93 pontos por centímetro (2K) em cor/poros e 1K nas rugas dinâmicas. Rode no Blender:
#   blender -b --factory-startup -P 14_pele.py -- SK_Boris.glb pasta_de_saida     SK_Boris.glb: como estava antes de 13_rosto.py
# T_Rosto_Boris: cor, e em A quanto ela cobre a foto do corpo. T_Rosto_Boris_D: inclinação do relevo (x, z), aspereza e onde há pelo. T_Rosto_Boris_R: as rugas de franzir a testa (x, z) e as de erguer (x, z), que o material acende com a expressão
import json,struct,sys,zlib,numpy as np
ARG=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]; ENTRA,PASTA=ARG[:2]; N=2048; M=1024; LADO=.22; X0=-.0045; ZT=1.745; rng=np.random.default_rng(13); f4=np.float32
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
b=open(ENTRA,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; G=json.loads(b[20:20+n]); B=b[28+n:]
def ler(i): a=G['accessors'][i]; v=G['bufferViews'][a['bufferView']]; c={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]; return np.frombuffer(B,{5126:'<f4',5125:'<u4'}[a['componentType']],a['count']*c,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,c)
if ARG[2:]: F=np.load(ARG[2]) # a foto já aberta, para repetir depressa
else:
    import bpy; v=G['bufferViews'][G['images'][0]['bufferView']]; im=bpy.data.images.new('x',1,1); im.pack(data=B[v['byteOffset']:v['byteOffset']+v['byteLength']],data_len=v['byteLength']); im.source='FILE'; im.colorspace_settings.name='Non-Color'; L,A=im.size; q=np.empty(L*A*4,f4); im.pixels.foreach_get(q); F=(q.reshape(A,L,4)[::-1,:,:3]*255+.5).astype(np.uint8)
# ---- a cor que o modelo já tem, vista de frente (glTF: X=esq, Y=cima, Z=frente)
p=G['meshes'][0]['primitives'][0]; P=ler(p['attributes']['POSITION']); U=ler(p['attributes']['TEXCOORD_0'])*F.shape[0]; I=ler(p['indices']).reshape(-1,3).astype(int); X=(P[:,0]-X0+LADO/2)/LADO*M; Y=(ZT-P[:,1])/LADO*M; Z=P[:,2]
cor=np.zeros((M,M,3),f4); fun=np.full((M,M),-9.,f4); q=np.stack([X,Y],1)[I]; I=I[(q.max(1)>0).all(1)&(q.min(1)<M).all(1)&(Z[I].min(1)>-.02)]
for t in I:
    x,y=X[t],Y[t]; x0,x1,y0,y1=max(int(x.min()),0),min(int(x.max())+2,M),max(int(y.min()),0),min(int(y.max())+2,M); det=(x[0]-x[2])*(y[1]-y[2])-(x[1]-x[2])*(y[0]-y[2])
    if abs(det)<1e-6 or x1<=x0 or y1<=y0: continue
    xx,yy=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5); a=((y[1]-y[2])*(xx-x[2])+(x[2]-x[1])*(yy-y[2]))/det; c=((y[2]-y[0])*(xx-x[2])+(x[0]-x[2])*(yy-y[2]))/det; w=np.stack([a,c,1-a-c],-1); z=w@Z[t]; d=(w.min(-1)>-.02)&(z>fun[y0:y1,x0:x1])
    if d.any(): uv=np.clip((w[d]@U[t]).astype(int),0,F.shape[0]-1); fun[y0:y1,x0:x1][d]=z[d]; cor[y0:y1,x0:x1][d]=F[uv[:,1],uv[:,0]]/255.
def borra(a,s,sy=None): # desfoque de gauss: s pontos na horizontal, sy na vertical
    A,L=a.shape[:2]; k=np.exp(-2*np.pi**2*((np.fft.rfftfreq(L)[None]*s)**2+(np.fft.fftfreq(A)[:,None]*(s if sy is None else sy))**2)).astype(f4)
    if a.ndim==3: return np.stack([borra(a[...,i],s,sy) for i in range(a.shape[2])],-1)
    return np.fft.irfft2(np.fft.rfft2(a)*k,a.shape).astype(f4)
g=(np.arange(M)+.5)/M*LADO; x,z=np.meshgrid(X0+g-LADO/2,ZT-g); x,z=x.astype(f4),z.astype(f4); dx=x-X0; ax=abs(dx); pm=M/LADO # pontos por metro
vinco=lambda x_:1.5898-.8*np.minimum(abs(x_-X0),.036)**2-900*np.minimum(abs(x_-X0),.036)**4
lum=cor@np.array([.3,.59,.11],f4); quente=cor[...,0]-cor[...,2]; ha=fun>-5
gola=ha&(lum>.54)&(quente<.11)&(z<1.605) # a gola alta branca não entra na pele
pele=ha&~gola&(lum>.43)&(lum<.82)&(quente>.14)&(quente<.42)
olho=((ax-.0311)/.0215)**2+((z-1.6537)/.0105)**2<1; labio=(abs(z-vinco(x))<.0105)&(ax<.034)
zona_pelo=((ax<.039)&(z>vinco(x)+.0025-.005*ss(.024,.034,ax))&(z<1.6085-.16*ax))|((ax>.010)&(ax<.060)&(z>1.662)&(z<1.679))|((ax<.014)&(z>1.571)&(z<1.581))|((ax<.044)&(z>1.545)&(z<1.5685))
boa=(pele&~olho&~labio&~(zona_pelo&(lum<.49))).astype(f4)
boa*=1-ss(.002,.0,borra(boa,3)*.004) # beiras de mancha não valem
esp=lambda a:a[:,::-1]; s=.0045*pm; num=borra((cor*boa[...,None])+esp(cor*boa[...,None]),s); den=borra(boa+esp(boa),s); s2=.016*pm; n2=borra((cor*boa[...,None])+esp(cor*boa[...,None]),s2); d2=borra(boa+esp(boa),s2); longe=n2/np.maximum(d2,1e-4)[...,None]; base=np.where((den>.02)[...,None],num/np.maximum(den,.02)[...,None],longe); k=ss(.05,.5,den)[...,None]; base=base*k+longe*(1-k); base=borra(base,.0012*pm)
med=np.median(cor[boa>.5],0); print('LOG pele',med.round(3))
# o rosto ganha as cores que o sangue dá: nariz, maçãs e queixo mais quentes, testa mais clara e amarela, olheiras mais finas
g2=lambda cx,cz,rx,rz:np.exp(-((ax-cx)/rx)**2-((z-cz)/rz)**2)
base=base*.72+med*.28; q=np.clip(.75*g2(0,1.616,.016,.013)+.55*g2(.042,1.622,.022,.018)+.32*g2(0,1.556,.020,.012),0,1)[...,None]; base=base*(1-q*np.array([-.030,.072,.062],f4)); base*=1+.025*g2(0,1.698,.050,.022)[...,None]*np.array([1,1,.6],f4)
q=(.75*np.exp(-((ax-.031)/.017)**2-((z-1.6435)/.0055)**2)+.52*np.exp(-((ax-.032)/.020)**2-((z-1.6615)/.006)**2))[...,None]; base*=1-q*np.array([.11,.19,.14],f4) # em volta dos olhos a pele é fina
# sombra leve de folículo só onde o Boris tem pelos (queixo, mosca e bigode): as bochechas dele são limpas
barba=np.clip(.75*g2(0,1.556,.032,.011)*ss(1.543,1.551,z)+.65*g2(0,1.576,.010,.0045)+.55*np.exp(-((z-1.599)/.0065)**2)*(1-ss(.028,.040,ax)),0,1); barba=borra(barba,.0030*pm)
base*=1-barba[...,None]*np.array([.085,.085,.080],f4)
# lábios: cor medida no modelo do Boris
hc=.0052*np.sqrt(np.clip(1-(dx/.0290)**2,0,1))*(1-.14*np.exp(-(dx/.0030)**2)+.08*np.exp(-((ax-.007)/.004)**2)); hb=.0076*np.clip(1-(dx/.0275)**2,0,1)**.62; dz=z-vinco(x); lab=np.where(dz>0,1-ss(.72,1.12,dz/np.maximum(hc,1e-4)),1-ss(.72,1.15,-dz/np.maximum(hb,1e-4)))*(ax<.0295); lab=borra(lab.astype(f4),.00045*pm)
clb=np.array([.645,.420,.430],f4); clb=np.where((dz>0)[...,None],clb*.90,clb*1.03); base=base*(1-.85*lab[...,None])+clb*.85*lab[...,None]; base*=1-.32*np.exp(-(dz/.0009)**2)[...,None]*(ax<.031)[...,None]; base*=1-.12*np.exp(-((dz+.0095)/.0028)**2-(dx/.013)**2)[...,None]
# embaixo dos fios de sobrancelha, bigode, mosca e barba no queixo (segue a foto real dele)
esc_sob=ha&(lum<.43)&((ax>.010)&(ax<.060)&(z>1.6648)&(z<1.679))
esc_big=ha&(lum<.45)&((ax<.039)&(z>vinco(x)+.0025-.005*ss(.024,.034,ax))&(z<1.6085-.16*ax))
esc_mos=ha&(lum<.43)&((ax<.014)&(z>1.571)&(z<1.581))
esc_qxo=ha&(lum<.42)&((ax<.044)&(z>1.545)&(z<1.5685))&(fun>.055)
pelo=(esc_sob|esc_big|esc_mos|esc_qxo).astype(f4); pelo=np.maximum(pelo*.65,esp(pelo)*.65)+.35*np.minimum(pelo,esp(pelo)); pelo=np.clip(borra(pelo,.0012*pm)*1.15,0,1)
# o queixo e a mosca são mais ralos que a sobrancelha: a sombra de fundo acompanha com suavidade
peso_pelo=np.where(z<1.570,.26,np.where(z<1.583,.38,np.where(z<1.620,.54,.64))); base=base*(1-peso_pelo[...,None]*pelo[...,None])+np.array([.135,.105,.092],f4)*(peso_pelo*pelo)[...,None]
# a raiz dos cílios, o vinco da pálpebra e as narinas
OLHO=[(-.0510,-.0210,1.6527,.0049,.0030),(.0118,.0412,1.6526,.0049,.0030)]
for o in OLHO: # contornos de 13_rosto.py
    arc=np.clip(1-((x-o[0])/(o[1]-o[0])*2-1)**2,0,None)**.72; m=(x>o[0]-.001)&(x<o[1]+.001); c,d=z-(o[2]+o[3]*arc),(o[2]-o[4]*arc)-z; cto=ss(0,.45,arc); base*=1-(.54*np.exp(-(abs(c)/.0008)**2)*m*cto+.22*np.exp(-(abs(d)/.0009)**2)*m*cto)[...,None]*np.array([.9,1.05,1.05],f4); base*=1-(.20*np.exp(-((c-.0046)/.0007)**2)*m*ss(0,.3,arc))[...,None] # o vinco da pálpebra
e=np.exp(-((ax-.0098)/.0034)**2-((z-1.6075)/.0017)**2); base*=1-.62*e[...,None]*np.array([.85,1,1],f4) # narinas
# onde a cor nova vale: só na pele do rosto (nunca no cabelo nem na gola branca)
cab=(ha&(lum<.32)&(quente<.24)&~zona_pelo&~olho&~labio&((z>1.665)|(ax>.065))).astype(f4); cab=np.clip(borra(cab,.0016*pm)*1.8,0,1)
linha=1.7280-2.6*ax**2-.030*ss(.046,.070,ax) # a LINHA da testa de cabelo.py: abaixo dela é pele, e a franja que a foto tinha pintada some
lado=ss(.054,.064,ax); cab*=lado+(1-lado)*ss(-.0015,.0035,z-linha)
gola_m=np.clip(borra(gola.astype(f4),.0020*pm)*2.0,0,1)
cobre=(1-cab)*(1-gola_m)*ss(1.535,1.547,z)*(1-(1-lado)*ss(-.001,.007,z-linha)-lado*ss(1.716,1.734,z))*(1-ss(.078,.090,ax))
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
for o in OLHO: arc=np.clip(1-((x-o[0])/(o[1]-o[0])*2-1)**2,0,None)**.72; fixas+=(-.22*np.exp(-((z-(o[2]+o[3]*arc)-.0046)/.0006)**2)*ss(0,.35,arc)).astype(f4)
h+=grande(borra(fixas,.00022*pm)); INC=.9 # inclinação máxima que cabe na imagem
incl=lambda h,esc=mm:(np.clip((np.roll(h,-1,1)-np.roll(h,1,1))/2*esc/INC*.5+.5,0,1),np.clip((np.roll(h,1,0)-np.roll(h,-1,0))/2*esc/INC*.5+.5,0,1)) # x cresce para a direita da imagem e z para cima
C=grande(base); C*=(1-.13*poro-.05*poro2+.008*malha*(1-LB)+.009*onda+.05*sulco)[...,None]; C*=1+(mancha*.012)[...,None]*np.array([.25,-1,-1],f4); C*=1-sarda[...,None]*np.array([.10,.17,.20],f4); C=C*(1-.58*np.clip(toco,0,1)[...,None])+np.array([.13,.10,.09],f4)*.58*np.clip(toco,0,1)[...,None]
asp=.56-.13*nariz-.07*testa-.05*mac+.04*barba-.20*lab; A_=np.clip(grande(asp)+.10*poro+.012*malha+.03*onda+.10*PL,.2,.95)
fz=ruga(.0050,1.6650,.0022,.017,.0012,.62)+ruga(.0105,1.6680,.0035,.012,.0010,.30)-(.40*np.exp(-((z-1.6605+.05*ax)/.0011)**2)*(1-ss(.006,.012,ax))).astype(f4)+ruga(.0125,1.628,.007,.006,.0008,.32)+ruga(.022,1.617,.014,-.025,.0015,.72)+ruga(.047,1.6535,.012,.006,.0006,.24)+ruga(.047,1.6505,.013,.000,.0006,.26)+ruga(.047,1.6475,.012,-.005,.0006,.22)+ruga(.019,1.643,.022,-.005,.0007,.22)
er=np.zeros_like(x)
for k,zz in enumerate((1.6835,1.6905,1.6975,1.7045)): er-=.55*np.exp(-((z-zz-.0014*np.cos(dx*62+k*1.3)-.10*ax*(ax<.05))/.0010)**2)*(1-ss(.026,.052,ax))
fz,er=borra(fz,.00025*pm),borra(er,.00025*pm) # rugas já nascem macias em 1024: salvar nativo evita 16x de memória desperdiçada
def png(nome,cs):
    a=np.stack([(np.clip(c,0,1)*255+.5).astype(np.uint8) for c in cs],-1); A,L,c=a.shape; d=a.copy(); d[:,1:]-=a[:,:-1]; r=np.concatenate([np.ones((A,1),np.uint8),d.reshape(A,-1)],1).tobytes(); k=lambda t,q:struct.pack('>I',len(q))+t+q+struct.pack('>I',zlib.crc32(t+q)); open(f'{PASTA}/{nome}.png','wb').write(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',L,A,8,6 if c==4 else 2,0,0,0))+k(b'IDAT',zlib.compress(r,4))+k(b'IEND',b'')); print('LOG',nome)
png('T_Rosto_Boris',[C[...,0],C[...,1],C[...,2],grande(cobre)]); png('T_Rosto_Boris_D',[*incl(h),A_,PL]); png('T_Rosto_Boris_R',[*incl(fz,pm/1000),*incl(er,pm/1000)])

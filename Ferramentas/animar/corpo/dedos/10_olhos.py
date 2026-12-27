# desenha Fonte/Arena/T_Olhos.png (ou, com DK_QUEM=Soberano, T_Olhos_Soberano.png), o mapa da visão de calor no rosto do Dedos: vermelho = perto dos olhos, verde = veias que saem das pálpebras, azul = a abertura dos olhos
# blender -b --factory-startup -P 10_olhos.py -- saida.png    A janela é a de TEXCOORD_1 em 9_junta.py: 18 cm de lado, com os olhos no meio
import os,bpy,sys,math,numpy as np
N=1024; ALC=.065/.18*N; rng=np.random.default_rng(11)
# contorno das pálpebras, em milésimos da janela, medido na foto do rosto de frente
OLHOS={'Dedos':[[(222,512),(240,500),(262,490),(290,478),(325,471),(355,477),(385,490),(408,512),(385,518),(350,523),(310,528),(270,524),(240,518)],[(800,514),(775,500),(755,488),(730,477),(700,471),(670,475),(640,485),(615,500),(612,515),(640,522),(680,526),(715,530),(750,528),(780,520)]],
 'Soberano':[[(210,492),(240,482),(280,474),(320,471),(360,477),(400,489),(430,503),(400,513),(350,519),(300,518),(250,508)],[(760,488),(735,475),(705,472),(670,477),(630,488),(585,500),(610,510),(650,517),(700,517),(740,505)]]}[os.environ.get('DK_QUEM','Dedos')]
Y,X=np.mgrid[0:N,0:N].astype(np.float32)+.5
def campo(pol): # distância até o contorno, negativa por dentro
    p=np.array(pol,float)*N/1000; d=np.full((N,N),1e9); den=np.zeros((N,N),bool)
    for a,b in zip(p,np.roll(p,-1,0)):
        e=b-a; t=np.clip(((X-a[0])*e[0]+(Y-a[1])*e[1])/(e@e),0,1); d=np.minimum(d,np.hypot(X-a[0]-e[0]*t,Y-a[1]-e[1]*t)); den^=((a[1]>Y)!=(b[1]>Y))&(X<(b[0]-a[0])*(Y-a[1])/((b[1]-a[1]) or 1e-9)+a[0])
    return np.where(den,-d,d)
D=np.minimum(*[campo(o) for o in OLHOS]); borda=np.clip(np.minimum.reduce([X,Y,N-X,N-Y])/60,0,1)
perto=np.clip(1-np.maximum(D,0)/ALC,0,1)*borda; olho=np.clip(.5-D/5,0,1)
veia=np.zeros((N,N),np.float32)
def carimba(x,y,r,f):
    a,b=int(max(0,x-r-3)),int(min(N,x+r+4)); c,d=int(max(0,y-r-3)),int(min(N,y+r+4))
    if a<b and c<d: q=np.hypot(X[c:d,a:b]-x,Y[c:d,a:b]-y); veia[c:d,a:b]=np.maximum(veia[c:d,a:b],f*np.clip(1.1-(q/(r+.9))**2,0,1))
def cresce(x,y,ang,comp,larg,nivel,rumo): # rumo: para onde ela tende, sempre para longe do olho
    giro=0; ramo=rng.uniform(25,60); s=0; lado=rng.choice([-1,1])
    while s<comp:
        k=s/comp; giro=.86*giro+rng.normal(0,.034); ang+=giro+.05*math.sin((rumo-ang+math.pi)%(2*math.pi)-math.pi); x+=math.cos(ang)*1.5; y+=math.sin(ang)*1.5; s+=1.5
        carimba(x,y,larg*(1-.75*k),1-.55*k**2); ramo-=1.5
        if ramo<0 and nivel<3 and k<.85: ramo=rng.uniform(30,75)*(1+.35*nivel); lado=-lado; a=rng.uniform(.4,.85)*lado; cresce(x,y,ang+a,(comp-s)*rng.uniform(.4,.75)+16,larg*(1-.75*k)*.68,nivel+1,rumo+.6*a)
for o in OLHOS:
    p=np.array(o,float)*N/1000; c=p.mean(0); f=np.concatenate([np.linspace(a,b,40,endpoint=False) for a,b in zip(p,np.roll(p,-1,0))]); corda=np.cumsum(np.r_[0,np.hypot(*(f[1:]-f[:-1]).T)]); n=13
    for i in range(n):
        q=f[np.searchsorted(corda,(i+rng.uniform(.2,.8))/n*corda[-1])%len(f)]; v=(q-c)/np.array([1.9,1]); a=math.atan2(v[1],v[0])+rng.normal(0,.16); meio=(.5*N-c[0])*math.cos(a)>0 and abs(math.sin(a))<.5 # para o nariz elas são curtas
        cresce(*(q-4*np.array([math.cos(a),math.sin(a)])),a,rng.uniform(60,95) if meio else rng.uniform(130,330),rng.uniform(2.,3.6),0,a)
veia*=np.clip(perto*3.5,0,1)*(1-olho)
im=bpy.data.images.new('o',N,N,alpha=False); im.colorspace_settings.name='Non-Color'; q=np.ones((N,N,4),np.float32); q[...,0]=perto; q[...,1]=veia; q[...,2]=olho; im.pixels.foreach_set(q[::-1].ravel()); im.filepath_raw=sys.argv[-1]; im.file_format='PNG'; im.save(); print('LOG veias',round(float((veia>.5).mean()),4))

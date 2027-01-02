# as cores do capacete do Roveda: o vermelho e o roxo de desenho do original viram o vinho acetinado e a prata escura do traje, com riscos finos, beiradas gastas até o metal e a sujeira só nas frestas
#   uv run --no-project --with numpy --with scipy --with pillow python 17_cores.py <pasta do modelo> <pasta de saída>
import sys,numpy as np; from PIL import Image; import scipy.ndimage as nd
DE,PARA=sys.argv[1:3]; N=2048; le=lambda n:np.asarray(Image.open(f'{DE}/textures/initialShadingGroup_{n}.png').convert('RGB')).astype(np.float32)/255; c,rm,nr=le('baseColor'),le('metallicRoughness'),le('normal')
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); g=nd.gaussian_filter; rng=np.random.default_rng(4); lum=c@[.3,.59,.11]
friso=g((c[...,2]>c[...,0]*1.05).astype(np.float32),1.1); dentro=g(((c.max(2)<.13)&(c[...,0]>=c[...,2])).astype(np.float32),2.5); dentro[:,:]=np.where(friso>.5,0,dentro)
solto=lum-g(lum,22) # só o miúdo da pintura: as manchas grandes é que davam o ar de desenho
ao=ss(.05,.85,rm[...,0]); n=nr[...,:2]*2-1; quina=np.clip(-(nd.sobel(n[...,0],1)-nd.sobel(n[...,1],0)),0,None); quina=ss(.25,1.1,quina/np.percentile(quina,99.3)) # beirada que aparece: gasta
def ruido(sx,sy): r=g(rng.standard_normal((N,N)).astype(np.float32),(sy,sx),mode='wrap'); return r/r.std()
escova=ruido(26,.6)*.5+ruido(.6,26)*.5; nuvem=ruido(70,70); fino=ruido(1.2,1.2)
risco=np.zeros((N,N),np.float32)
for _ in range(520):
    x,y=rng.uniform(0,N,2); a=rng.normal(.5,.9); k=int(rng.exponential(60))+12; t=np.arange(k); xx=(x+np.cos(a)*t+.0016*t*t*rng.normal()).astype(int)%N; yy=(y+np.sin(a)*t).astype(int)%N; risco[yy,xx]=np.maximum(risco[yy,xx],rng.uniform(.25,1)*np.sin(np.pi*(t+1)/(k+1)))
risco=np.clip(g(risco,.7)*1.9,0,1)
V=np.array([88,49,64])/255.; P=np.array([150,136,134])/255.; CLARA=np.array([205,196,186])/255.
vinho=V*(1+.10*nuvem+.05*escova+.9*np.clip(solto,-.12,.12)*1.)[...,None]; vinho=vinho*(1-.05*np.array([0,1,.3])*nuvem[...,None]); prata=P*(.62+.06*nuvem+.07*escova+.5*np.clip(solto,-.15,.2))[...,None]
gasto=np.clip(quina*ss(-.6,1.2,fino+nuvem*.8)+risco*.42,0,1)*(1-dentro); base=vinho*(1-friso[...,None])+prata*friso[...,None]; base=base*(1-gasto[...,None]*.75)+CLARA*gasto[...,None]*.75
base*=(.42+.58*ao)[...,None]; base=base*(1-dentro[...,None])+np.array([.030,.027,.032])*(1+.2*nuvem[...,None])*dentro[...,None]
asp=np.clip(.33+.045*nuvem+.035*escova-.07*friso+.22*(1-ao)-.08*gasto+.04*fino,.2,.9)*(1-dentro)+.72*dentro; met=(.80+.14*friso+.1*gasto)*(.55+.45*ao)*(1-dentro); met=np.clip(met,0,1)
sh=lambda a:Image.fromarray((np.clip(a,0,1)*255+.5).astype(np.uint8)); sh(base).save(PARA+'/T_Capacete_Roveda.png'); sh(np.stack([.35+.65*ao,asp,met],-1)).save(PARA+'/T_Capacete_Roveda_ARM.png')
h=escova*.010+fino*.006-risco*.16; gx,gy=np.gradient(h,axis=1),np.gradient(h,axis=0); q=np.stack([n[...,0]*.8-gx,n[...,1]*.8+gy],-1); z=np.sqrt(np.clip(1-(q**2).sum(-1),.05,1)); sh(np.concatenate([q,z[...,None]],-1)*.5+.5).save(PARA+'/T_Capacete_Roveda_N.png')
print('friso',friso.mean().round(3),'dentro',dentro.mean().round(3),'gasto',gasto.mean().round(3))

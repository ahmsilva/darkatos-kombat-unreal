# T_Ferro: ferro forjado escuro, com escama, martelada, riscos e um pouco de ferrugem; repete sem emenda e cobre 1 m
#   uv run --no-project --with numpy --with scipy --with pillow python ferro_foto.py Fonte/Arena
import sys,numpy as np; from PIL import Image; import scipy.ndimage as nd
N=1024; rng=np.random.default_rng(11); ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def ru(sx,sy=None): r=nd.gaussian_filter(rng.standard_normal((N,N)),(sy or sx,sx),mode='wrap'); return r/r.std()
p=rng.uniform(0,N,(420,2)); Y,X=np.mgrid[:N,:N]; d=np.full((N,N),1e9)
for q in p: dx=np.abs(X-q[0]); dx=np.minimum(dx,N-dx); dy=np.abs(Y-q[1]); dy=np.minimum(dy,N-dy); d=np.minimum(d,dx*dx+dy*dy)
batida=np.sqrt(d); batida/=batida.max() # a cava de cada martelada
grande,medio,miudo,esc=ru(90),ru(18),ru(1.3),ru(30,.8)*.5+ru(.8,30)*.5; casca=ss(.3,1.1,medio+.6*grande); rubro=ss(.9,2.,ru(26)+.5*ru(5)+.3*grande)
risco=np.zeros((N,N))
for _ in range(420): x,y=rng.uniform(0,N,2); a=rng.uniform(0,6.283); k=int(rng.exponential(70))+10; t=np.arange(k); risco[(y+np.sin(a)*t).astype(int)%N,(x+np.cos(a)*t).astype(int)%N]=rng.uniform(.3,1)
risco=np.clip(nd.gaussian_filter(risco,.8,mode='wrap')*2,0,1); h=batida*1.6+.25*medio+.10*miudo+.12*esc-.5*risco+.35*casca
ao=1-.45*ss(0,1.6,nd.gaussian_filter(h,9,mode='wrap')-h)
aco=np.array([.300,.295,.305])*(1+.10*grande+.09*esc+.05*miudo)[...,None]; aco=aco*(1-.42*casca[...,None])+np.array([.17,.155,.165])*.42*casca[...,None]; aco+=np.array([.34,.33,.33])*(risco*.55)[...,None]; cor=aco*(1-.6*rubro[...,None])+np.array([.30,.155,.085])*(1+.25*miudo[...,None])*.6*rubro[...,None]
asp=np.clip(.40+.05*grande+.10*casca+.05*esc+.28*rubro-.14*risco+.03*miudo,.18,.95); met=np.clip(.96-.10*casca-.62*rubro,0,1)
gx=(np.roll(h,-1,1)-np.roll(h,1,1))*.55; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*.55; n=np.stack([-gx,gy,np.ones_like(h)],-1); n/=np.linalg.norm(n,axis=-1,keepdims=True)
S=sys.argv[1]; sh=lambda a,f:Image.fromarray((np.clip(a,0,1)*255+.5).astype(np.uint8)).save(f'{S}/{f}.png'); sh(cor,'T_Ferro'); sh(np.stack([ao,asp,met],-1),'T_Ferro_ARM'); sh(n*.5+.5,'T_Ferro_N'); print('ferro',cor.mean((0,1)).round(3))

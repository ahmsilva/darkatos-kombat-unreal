# pinta o cabo e a bainha da espada do Boris (T_Espada_Boris*, 4096x1024): laca preta com veio, sulco violeta, raios entalhados e o emblema dele, um olho partido por um raio
# uv run --no-project --with numpy --with scipy --with pillow python espada_textura.py pasta
import sys,os,numpy as np
from PIL import Image,ImageDraw
from scipy import ndimage as nd
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from espada_molde import *
S=sys.argv[-1]; cor=np.zeros((A,L,3)); alt=np.zeros((A,L)); asp=np.full((A,L),.5); met=np.zeros((A,L)); ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def ruido(sx,sy,k): r=nd.gaussian_filter(np.random.default_rng(k).normal(0,1,(A,L)),(sy,sx),mode='wrap'); return r/r.std()
VEIO=ruido(150,1.1,1)*.6+ruido(420,2.6,2)*.4; MANCHA=ruido(70,40,3); MIUDO=ruido(1.2,1.2,4); RISCO=ruido(38,.6,5)
PRATA,VIOLETA=np.array([.70,.71,.76]),np.array([.36,.16,.72])
def poe(m,s,c,r,k,h=0.): # m: máscara; c: cor; r: aspereza; k: metal; h: altura
    q=m[...,None]; cor[s]=cor[s]*(1-q)+c*q; asp[s]=asp[s]*(1-m)+r*m; met[s]=met[s]*(1-m)+k*m; alt[s]+=h*m
def desenho(h,x0,x1,faz): # desenha quatro vezes maior e reduz, para a borda sair lisa
    im=Image.new('L',((x1-x0)*4,h*4),0); faz(ImageDraw.Draw(im)); m=np.zeros((h,L)); m[:,x0:x1]=np.asarray(im.resize((x1-x0,h),Image.LANCZOS)).astype(float)/255; return m
def laca(p):
    y0,h=p['lin']; s=slice(y0,y0+h); v=((np.arange(h)+.5)/h)[:,None]; q=quina(p); w=int(coluna(p,p['z1']))+8
    cor[s]=np.array([.098,.092,.118])*(1+.13*VEIO[s]+.05*MANCHA[s])[...,None]; asp[s]=.40+.05*VEIO[s]+.05*MANCHA[s]; alt[s]=.045*VEIO[s]
    gasto=np.maximum(np.exp(-((v-q)/.030)**2),np.exp(-((v-1+q)/.030)**2))*ss(-.2,1.5,MANCHA[s]+.5*RISCO[s]); poe(np.clip(gasto*.55,0,1),s,np.array([.27,.25,.29]),.34,.0) # a laca gasta nas quinas
    poe(ss(2.3,3.0,RISCO[s])*.5,s,np.array([.24,.23,.27]),.5,0.,-.10) # riscos de uso
    a,b=(coluna(p,z) for z in p['sulco']); X=np.arange(L)[None]+.5; esc=h/meia(p); d=np.hypot(np.maximum(np.maximum(a+LARGO*PONTO-X,X-b+LARGO*PONTO),0)/PONTO,(v-.5)*h/esc)
    poe(1-ss(LARGO*.60,LARGO*.80,d),s,VIOLETA*(1+.10*RISCO[s])[...,None],.30,.85); poe(np.exp(-((d-LARGO*1.12)/.00028)**2)*.8,s,PRATA*.8,.3,.9) # fundo de metal violeta e um fio de prata na beira
    return s,h,v
raio=lambda cx,cy,t,g:[(cx-t,cy+g*.15),(cx+t*.24,cy-g),(cx+t*.09,cy-g*.16),(cx+t,cy-g*.15),(cx-t*.24,cy+g),(cx-t*.09,cy+g*.16)] # dois dentes que se cruzam no meio
# ---- bainha
s,h,v=laca(BAINHA); a,b=int(coluna(BAINHA,.146)),int(coluna(BAINHA,.224)); m=desenho(h,a,b,lambda d:d.polygon([(x*4,y*4) for x,y in raio((b-a)/2,h/2,(b-a)/2-6,34)],fill=255)); poe(m,s,PRATA*(1+.06*RISCO[s])[...,None],.26,1.,.7)
# ---- cabo: raios entalhados dos dois lados do sulco, para a mão não escorregar
s,h,v=laca(CABO); X=np.arange(L)[None]+.5; za,zb=coluna(CABO,-.090),coluna(CABO,.058); P=46.
zig=lambda u:np.abs((u%1.)*2-1); den=ss(za,za+10,X)*(1-ss(zb-10,zb,X)); lado=np.maximum(ss(.215,.235,v)*(1-ss(.425,.440,v)),ss(.560,.575,v)*(1-ss(.765,.785,v)))
t=np.where(v<.5,v,1-v); f=((X/P)+.55*zig(t/.105)+.0)%1.; corte=(1-ss(.10,.17,np.abs(f-.5)))*den*lado; poe(corte,s,np.array([.035,.030,.045]),.62,0.,-1.1)
# ---- o emblema: um olho de tempestade, duas pálpebras e, no lugar da pupila, um raio que as corta
R,H=60,33; cx=int(coluna(CABO,.0770)); x0=cx-80; em_pe=lambda t,g:[((80+y)*4,(h/2+x)*4) for x,y in raio(0,0,t,g)]
def olho(d):
    for r,a,c in((R,H,255),(R-17,H-9,0)): x=np.linspace(-1,1,60); y=a*(1-np.abs(x)**1.8); d.polygon([((80+r*p)*4,(h/2-q)*4) for p,q in zip(x,y)]+[((80+r*p)*4,(h/2+q)*4) for p,q in zip(x[::-1],y[::-1])],fill=c)
    d.polygon(em_pe(H+24,24),fill=0)
poe(desenho(h,x0,x0+160,olho),s,PRATA*(1+.05*RISCO[s])[...,None],.25,1.,.7); poe(desenho(h,x0,x0+160,lambda d:d.polygon(em_pe(H+16,17),fill=255)),s,np.array([.56,.30,.96]),.25,.75,.8)
# ---- metais lisos e a corda
for k,(c,mt,r) in enumerate(((PRATA,1.,.27),(np.array([.17,.16,.20]),.9,.36),(np.array([.23,.12,.40]),0.,.80),(np.array([.68,.55,.34]),1.,.28))):
    q=(slice(470,770),slice(1500+k*250,1744+k*250)); cor[q]=c*(1+.06*RISCO[q]+.03*MANCHA[q])[...,None]; met[q]=mt; asp[q]=r+.04*RISCO[q]+.03*MANCHA[q]; alt[q]=.008*RISCO[q]
    if k==2: y,x=np.mgrid[0:300,0:244]; tr=np.sin((x+y)*.42)*np.sin((x-y)*.42); cor[q]*=(1+.28*tr)[...,None]; alt[q]=.8*tr
alt+=.02*MIUDO; alt=nd.gaussian_filter(alt,.6); gx=(np.roll(alt,-1,1)-np.roll(alt,1,1))*1.7; gy=(np.roll(alt,-1,0)-np.roll(alt,1,0))*1.7; n=np.dstack([-gx,-gy,np.ones_like(gx)]); n/=np.linalg.norm(n,axis=2)[...,None] # linha para baixo: relevo no jeito do DirectX
g=lambda p,nome:Image.fromarray((np.clip(p,0,1)*255+.5).astype(np.uint8)).save(S+'/'+nome+'.png'); g(cor,'T_Espada_Boris'); g(n*.5+.5,'T_Espada_Boris_N'); g(np.dstack([np.ones((A,L)),np.clip(asp,.12,1),np.clip(met,0,1)]),'T_Espada_Boris_ARM'); print('ok')

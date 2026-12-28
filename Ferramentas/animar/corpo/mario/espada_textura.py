# pinta a textura da espada e da bainha do Mario (T_Espada_Mario*, 4096x1024). O molde das faixas é o mesmo de espada.py
# uv run --no-project --with numpy --with scipy --with pillow python espada_textura.py pasta
import sys,numpy as np
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
S=sys.argv[-1]; L,A=4096,1024; rng=np.random.default_rng(3); cor=np.zeros((A,L,3)); alt=np.zeros((A,L)); asp=np.full((A,L),.5); met=np.zeros((A,L)); ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def ruido(sx,sy,k=0): r=np.random.default_rng(k).normal(0,1,(A,L)); r=nd.gaussian_filter(r,(sy,sx),mode='wrap'); return r/r.std()
X=np.arange(L)[None]+.5
# ---- lâmina: dois lados. x: da guarda à ponta; y: do gume (0) ao dorso (1)
def lamina(y0,h,vira,fonte):
    y=((np.arange(h)+.5)/h)[:,None]; x=X/L; s=slice(y0,y0+h)
    f=np.zeros((h,L)); onda=.0 # línguas de fogo que nascem no gume e se deitam para a ponta
    for per,alt_,fase,puxa in((250,.52,.0,.9),(163,.34,.37,1.1),(97,.22,.11,1.)):
        q=((X/per+fase-(y*.35+y*y*1.1)*puxa*250/per*.8)%1.); lingua=np.where(q<.80,(q/.80)**2.3,((1-q)/.20)**.7); f=np.maximum(f,lingua*alt_*(1+.25*np.sin(X/per*2.1+fase*9)))
    f=.10+f*ss(-.02,.10,x)*(1-.35*ss(.86,1,x)); d=f-y # >0 dentro do fogo
    aco=np.array([.105,.10,.115])*(1+.10*ruido(60,1,1)[s]+.05*ruido(400,.6,2)[s])[...,None]; aco=aco*(1+.7*np.exp(-((y-.62)/.025)**2))[...,None]; aco*=(1-.35*ss(.86,1,y))[...,None]
    fogo=np.array([.62,.035,.025])*(1+.10*ruido(25,3,5)[s])[...,None]; quente=np.array([.96,.33,.05]); borda=np.exp(-(d/.030)**2)[...,None]; miolo=(ss(.10,.34,d)*.55)[...,None]; fogo=fogo*(1-miolo)+np.array([.80,.12,.03])*miolo; w=ss(-.012,.012,d)[...,None]; c=aco*(1-w)+fogo*w; c=c*(1-borda*.8)+quente*borda*.8
    gume=(1-ss(.015,.07,y))[...,None]; c=c*(1-gume)+np.array([.93,.78,.68])*gume
    im=Image.new('L',(L,h),0); dr=ImageDraw.Draw(im); tam=int(h*.33); ft=ImageFont.truetype(fonte,tam)
    for k,g in enumerate('悪鬼滅殺'): # a gravura fica de pé com a ponta para cima: gira cada sinal
        t=Image.new('L',(tam*2,tam*2),0); ImageDraw.Draw(t).text((tam,tam),g,font=ft,fill=255,anchor='mm'); t=t.rotate(-90,resample=Image.BICUBIC); t=t.transpose(Image.FLIP_TOP_BOTTOM) if vira else t; px=int(150+(3-k)*tam*1.12); im.paste(255,(px-tam,int(h*.70)-tam),t)
    k_=np.asarray(im).astype(float)[...,None]/255; c=c*(1-k_)+np.array([.94,.92,.88])*k_
    cor[s]=c; alt[s]=w[...,0]*.10-k_[...,0]*.35; asp[s]=.24+.05*ruido(120,1,7)[s]+.10*w[...,0]+.25*k_[...,0]; met[s]=.92*(1-k_[...,0])*(1-.35*w[...,0])
fonte=next(f for f in('C:/Windows/Fonts/yumindb.ttf','C:/Windows/Fonts/YuGothB.ttc','C:/Windows/Fonts/msgothic.ttc','C:/Windows/Fonts/simsun.ttc','C:/Windows/Fonts/msyhbd.ttc') if __import__('os').path.exists(f)); lamina(0,208,False,fonte); lamina(208,208,True,fonte)
# ---- bainha: laca branca com montanhas pretas em zigue-zague; as pontas são laranja. y: meia volta, espelhada do outro lado
s=slice(420,780); h=360; y=((np.arange(h)+.5)/h)[:,None]; c=np.ones((h,L,3))*np.array([.90,.885,.86])*(1+.012*ruido(90,90,11)[s])[...,None]; preto=np.zeros((h,L))
tri=lambda x,p:abs((x/p)%1.*2-1)
for base,amp,esp,p,f in((.26,.26,.045,232,0),(.50,.26,.030,232,0),(.74,.26,.045,232,0)): q=base+amp*(tri(X+f,p)-.5); dist=abs(y-q)/np.sqrt(1+(2*amp*h/p)**2); preto=np.maximum(preto,1-ss(esp*.42,esp*.58,dist))
c=c*(1-preto[...,None])+np.array([.035,.03,.035])*preto[...,None]; lar=(1-ss(300,304,X)+ss(3780,3784,X))*np.ones((h,1)); fio=(np.exp(-((X-318)/7)**2)+np.exp(-((X-3766)/7)**2))*np.ones((h,1)); c=c*(1-lar[...,None])+np.array([.83,.27,.045])*(1+.05*ruido(30,8,13)[s])[...,None]*lar[...,None]; c=c*(1-fio[...,None])+np.array([.72,.52,.18])*fio[...,None]
cor[s]=c; asp[s]=.22+.05*ruido(60,60,17)[s]+.12*lar; met[s]=np.clip(fio+.35*lar,0,1)*.9; alt[s]=-.05*preto+.5*fio+.25*lar
# ---- cabo: couro claro com fita branca trançada em losangos. x até 1384; y: meia volta
s=slice(784,1024); h=240; w=1384; y=((np.arange(h)+.5)/h)[:,None]; x=X[:,:w]; p=138.; a=((x/p+y)%1.); b=((x/p-y)%1.); fa=1-ss(.33,.37,abs(a-.5)*1.); fb=1-ss(.33,.37,abs(b-.5)); cima=(np.floor(x/p+y)+np.floor(x/p-y))%2>.5
ra=np.sqrt(np.clip(1-(abs(a-.5)/.36)**2,0,1)); rb=np.sqrt(np.clip(1-(abs(b-.5)/.36)**2,0,1)); hh=np.maximum(np.where(cima,ra,ra*.72)*fa,np.where(cima,rb*.72,rb)*fb); dentro=np.maximum(fa,fb); trama=np.sin((x+y*h)*1.15)*np.sin((x-y*h)*1.15)
c=np.where(dentro[...,None]>.5,np.array([.86,.84,.80])*(.70+.30*hh)[...,None]*(1+.035*trama)[...,None],np.array([.70,.64,.55])*(1+.10*ruido(2,2,19)[s][:,:w])[...,None]); cor[s,:w]=c; alt[s,:w]=hh*1.0+trama*.03*dentro; asp[s,:w]=.78; met[s,:w]=0
# ---- cores chapadas: laranja, preto, amarelo e ouro, com gasto leve. Colunas de 240 a partir de 1400
for k,(q,m,r) in enumerate((((.86,.27,.035),.35,.32),((.045,.035,.035),.5,.30),((.93,.62,.10),.6,.26),((.80,.58,.22),1.,.24))): x0=1400+k*250; b=(s,slice(x0,x0+244)); cor[b]=np.array(q)*(1+.07*ruido(9,9,23+k)[b])[...,None]; met[b]=m; asp[b]=r+.05*ruido(14,14,31+k)[b]; alt[b]=.02*ruido(9,9,41+k)[b]
gx=(np.roll(alt,-1,1)-np.roll(alt,1,1))*2.4; gy=(np.roll(alt,-1,0)-np.roll(alt,1,0))*2.4; n=np.dstack([-gx,-gy,np.ones_like(gx)]); n/=np.linalg.norm(n,axis=2)[...,None] # linha para baixo: relevo no jeito do DirectX
g=lambda p,nome:Image.fromarray((np.clip(p,0,1)*255+.5).astype(np.uint8)).save(S+'/'+nome+'.png'); g(cor,'T_Espada_Mario'); g(n*.5+.5,'T_Espada_Mario_N'); g(np.dstack([np.ones((A,L)),np.clip(asp,.08,1),np.clip(met,0,1)]),'T_Espada_Mario_ARM')
br=np.zeros((A,L)); c=cor[:416]; br[:416]=np.clip((c[...,0]-c[...,1]*1.6-.16)*1.7,0,1); Image.fromarray((br*255).astype(np.uint8)).save(S+'/T_Espada_Mario_E.png'); print('ok',fonte)

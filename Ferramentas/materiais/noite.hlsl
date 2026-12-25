// céu noturno atrás do menu principal (src/vitrine.js). Os números já são cores de tela; no fim viram luz.
#define mix lerp
#define fract frac
#define md(a,b) ((a)-(b)*floor((a)/(b)))
#define passa(a,b,x) smoothstep(0.,1.,saturate(((x)-(a))/((b)-(a))))
struct Noite {
  float h3(float3 p){return fract(sin(dot(p,float3(41.3,289.1,97.7)))*43758.5);}
  float n3(float3 p){float3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(h3(i),h3(i+float3(1,0,0)),f.x),mix(h3(i+float3(0,1,0)),h3(i+float3(1,1,0)),f.x),f.y),mix(mix(h3(i+float3(0,0,1)),h3(i+float3(1,0,1)),f.x),mix(h3(i+float3(0,1,1)),h3(i+float3(1,1,1)),f.x),f.y),f.z);}
  float fb(float3 p){return n3(p)*.55+n3(p*2.1)*.3+n3(p*4.3)*.15;}
  float serra(float x,float s,float a,float b){float i=floor(x*s),f=fract(x*s),h=h3(float3(i,s,3.)),g=h3(float3(i,s,9.));float w=.3+.18*g,c=.5+(h-.5)*.2;float e=passa(w+.05,w-.07,abs(f-c));return a+b*(.35+.65*h)*e+.012*n3(float3(x*30.,s,0.));}
} N;
float2 q=float2(U0.x,1.-U0.y); float t=Tempo,asp=Asp,raio=Raio; float3 pe=Pe.rgb,cor=Cor.rgb;
float2 p=float2((q.x-.5)*asp,q.y); float hor=.3;
float3 c=mix(float3(.10,.15,.36),float3(.012,.02,.075),passa(hor,1.,q.y)); c+=cor*.10*passa(.75,.25,q.y);
float2 l=p-float2(-.23*min(asp,1.78),.79); float r=length(l),R=.125; float man=N.fb(float3(l*13.,2.)); float3 lua=mix(float3(.55,.68,.86),float3(.93,.97,1.),passa(.38,.6,man)); c+=float3(.32,.45,.8)*exp(-max(0.,r-R)*7.)*.75; c=mix(c,lua,passa(R,R-.004,r));
float est=step(.9965,N.h3(float3(floor(p*170.),1.)))*step(.45,q.y); c+=est*.5*step(R*1.3,r);
float n=N.fb(float3(p.x*1.7+t*.02,p.y*7.5+.5*N.fb(float3(p*2.4,t*.02)),t*.012)); float nu=passa(.47,.66,n)*passa(.32,.5,q.y); float bri=exp(-r*3.2); c=mix(c,mix(float3(.04,.06,.17),float3(.42,.52,.8),bri*.8+.16*passa(.6,.72,n))+cor*raio*.45,nu*.86); c+=raio*(float3(.16,.18,.32)+cor*.2)*(.4+n);
float s1=N.serra(p.x+3.,2.3,hor+.02,.24),s2=N.serra(p.x+7.3,1.45,hor-.01,.17); float g=N.fb(float3(p.x*9.,p.y*3.,5.));
c=mix(c,mix(float3(.17,.24,.46),float3(.07,.11,.27),passa(hor,s1+.0001,q.y))+(g-.5)*.07+raio*.1,passa(s1+.003,s1-.003,q.y)); c=mix(c,mix(float3(.12,.17,.34),float3(.035,.05,.13),passa(hor,s2+.0001,q.y))+(g-.5)*.05+raio*.05,passa(s2+.003,s2-.003,q.y));
if(q.y<hor){ float d=.34/(hor+.035-q.y); float2 f=float2(p.x*d*1.5,d*1.9); f.x+=.5*md(floor(f.y),2.); float2 k=abs(fract(f)-.5); float j=max(passa(.462,.49,k.x),passa(.44,.49,k.y)); float laje=N.h3(float3(floor(f),4.)),gr=N.fb(float3(f*3.5,1.)); float3 pi=mix(float3(.10,.125,.2),float3(.21,.245,.35),gr*.8+laje*.25); pi*=mix(1.,.4,j*passa(6.,1.5,d)); float a=(p.x-(pe.x-.5)*asp)*1.6; pi*=.65+.75*exp(-a*a); pi=mix(pi,float3(.13,.18,.35),passa(1.6,8.,d)); pi+=cor*raio*.07;
  float2 o=(p-float2((pe.x-.5)*asp+.03,pe.y-.004))/float2(.23,.034); pi*=1.-pe.z*.72*passa(1.,.25,length(o)); c=pi; }
c+=float3(.12,.17,.34)*exp(-abs(q.y-hor)*26.)*.55*(.6+.6*N.fb(float3(p.x*3.-t*.05,q.y*9.,7.)));
c*=1.-.55*passa(.36,-.02,q.x); c*=1.-.45*pow(abs(q.x-.5)*2.+1e-5,3.);
c=saturate(c); Alfa=1; return c<=.04045?c/12.92:pow((c+.055)/1.055,2.4);

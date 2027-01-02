# onde ficam os olhos e a boca no SK_Lendario (metros; X para a esquerda dele, Z para cima), medidos com o modelo parado. Servem para 13_rosto.py e 14_pele.py: se o modelo mudar, meça de novo
import os,numpy as np
X0=-.001; ZT=1.68; LADO_JAN=.22
OLHO=[(-.0520,-.0190,1.5898,.0043,.0040),(.0170,.0500,1.5898,.0043,.0040)] # de canto a canto, a altura do meio e quanto abre para cima e para baixo
INCLINA=.0026 # o canto de fora fica mais alto que o de dentro: é o olhar de raiva
if os.environ.get('DK_QUEM_ROSTO')=='Raff': OLHO=[(-.0502,-.0188,1.5896,.0043,.0042),(.0168,.0482,1.5896,.0043,.0042)]; INCLINA=.0016 # sem a transformação ele não vive com raiva: o olho é mais aberto e mais curto, e a fúria vem da expressão
if os.environ.get('DK_QUEM_ROSTO')=='Mario': OLHO=[(-.0490,-.0205,1.5898,.0047,.0045),(.0185,.0470,1.5898,.0047,.0045)]; INCLINA=.0006 # os cantos da foto dele, levados por mario/13_rosto.py
if os.environ.get('DK_QUEM_ROSTO')=='Roveda': OLHO=[(-.0480,-.0180,1.5896,.0037,.0036),(.0160,.0455,1.5896,.0037,.0036)]; INCLINA=.0008 # idem, por roveda/13_rosto.py
arco=lambda x,o:np.clip(1-((x-o[0])/(o[1]-o[0])*2-1)**2,0,None)
def meio(x,o): c,h=(o[0]+o[1])/2,(o[1]-o[0])/2; return o[2]+INCLINA*np.clip((x-c)/h,-1.1,1.1)*np.sign(c-X0)
alto=lambda x,o:meio(x,o)+o[3]*arco(x,o)**.62 # a de cima é quase reta
baixo=lambda x,o:meio(x,o)-o[4]*arco(x,o)**.80
LARGO=.0222; vinco=lambda x:1.5345-.8*np.minimum(abs(x-X0),.030)**2-900*np.minimum(abs(x-X0),.030)**4
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def sobrancelha(x,z): # quanto o ponto é sobrancelha (0 a 1): grossa e baixa perto do nariz, fina e alta para fora
    ax=abs(x-X0); c=np.interp(ax,(.010,.018,.030,.041,.055),(1.5993,1.6010,1.6050,1.6076,1.6052)); h=np.interp(ax,(.010,.016,.034,.055),(.0030,.0036,.0029,.0010)); return (1-ss(.75,1.15,abs(z-c)/h))*ss(.0095,.0125,ax)*(1-ss(.051,.055,ax))
if os.environ.get('DK_QUEM_ROSTO')=='Mario':
    def sobrancelha(x,z): # a da foto dele: fina, em arco, com a ponta comprida
        ax=abs(x-X0); c=np.interp(ax,(.015,.020,.027,.035,.042,.050,.058,.064),(1.6018,1.6026,1.6042,1.6061,1.6069,1.6054,1.6022,1.5996)); h=np.interp(ax,(.015,.020,.035,.050,.058,.064),(.0024,.0029,.0027,.0020,.0012,.0005)); return (1-ss(.75,1.15,abs(z-c)/h))*ss(.0140,.0185,ax)*(1-ss(.061,.065,ax))
if os.environ.get('DK_QUEM_ROSTO')=='Roveda':
    def sobrancelha(x,z): # a da foto dele: grossa e quase reta, com a ponta caída
        ax=abs(x-X0); c=np.interp(ax,(.008,.014,.025,.038,.046,.053),(1.6035,1.6044,1.6063,1.6080,1.6060,1.6018)); h=np.interp(ax,(.008,.014,.025,.038,.046,.053),(.0024,.0036,.0040,.0034,.0023,.0008)); return (1-ss(.75,1.15,abs(z-c)/h))*ss(.0080,.0125,ax)*(1-ss(.050,.054,ax))

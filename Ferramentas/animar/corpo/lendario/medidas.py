# onde ficam os olhos e a boca no SK_Lendario (metros; X para a esquerda dele, Z para cima), medidos com o modelo parado. Servem para 13_rosto.py e 14_pele.py: se o modelo mudar, meça de novo
import numpy as np
X0=-.001; ZT=1.68; LADO_JAN=.22
OLHO=[(-.0520,-.0190,1.5898,.0043,.0040),(.0170,.0500,1.5898,.0043,.0040)] # de canto a canto, a altura do meio e quanto abre para cima e para baixo
INCLINA=.0026 # o canto de fora fica mais alto que o de dentro: é o olhar de raiva
arco=lambda x,o:np.clip(1-((x-o[0])/(o[1]-o[0])*2-1)**2,0,None)
def meio(x,o): c,h=(o[0]+o[1])/2,(o[1]-o[0])/2; return o[2]+INCLINA*np.clip((x-c)/h,-1.1,1.1)*np.sign(c-X0)
alto=lambda x,o:meio(x,o)+o[3]*arco(x,o)**.62 # a de cima é quase reta
baixo=lambda x,o:meio(x,o)-o[4]*arco(x,o)**.80
LARGO=.0222; vinco=lambda x:1.5345-.8*np.minimum(abs(x-X0),.030)**2-900*np.minimum(abs(x-X0),.030)**4
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def sobrancelha(x,z): # quanto o ponto é sobrancelha (0 a 1): grossa e baixa perto do nariz, fina e alta para fora
    ax=abs(x-X0); c=np.interp(ax,(.010,.018,.030,.041,.055),(1.5993,1.6010,1.6050,1.6076,1.6052)); h=np.interp(ax,(.010,.016,.034,.055),(.0030,.0036,.0029,.0010)); return (1-ss(.75,1.15,abs(z-c)/h))*ss(.0095,.0125,ax)*(1-ss(.051,.055,ax))

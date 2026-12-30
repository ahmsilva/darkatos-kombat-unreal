# as 38 expressões do Raff, com os nomes do ARKit, iguais às do Marcão do Mal (lee/formas.py): para cada ponto da pele parada, quanto ele anda. Quem as mexe é ADKLutador::Expressao
# Quem chama é lendario/13_rosto.py, com DK_QUEM_ROSTO=Raff; por isso as medidas são as do Lendário (lendario/medidas.py), e raff/13_rosto.py leva o resultado para a cabeça dele. Metros: X para a esquerda dele, Y para trás, Z para cima
import numpy as np
from medidas import *
PARES=['eyeBlink','eyeSquint','eyeWide','eyeLookUp','eyeLookDown','browDown','browOuterUp','cheekSquint','noseSneer','mouthSmile','mouthFrown','mouthUpperUp','mouthLowerDown','mouthStretch','mouthPress']
EXPR=[n+l for n in PARES for l in('Right','Left')]+['browInnerUp','jawOpen','jawLeft','jawRight','mouthClose','mouthFunnel','mouthPucker','cheekPuff']
CILIO=(('eyeBlink',52,4),('eyeSquint',9,-6),('eyeLookDown',22,0),('eyeLookUp',-8,0),('eyeWide',-7,0)) # quantos graus o cílio de cima e o de baixo viram em cada uma
QUEIXO=np.array([.018,1.553]); ABRE=22. # eixo da mandíbula (y, z), na frente da orelha, e quantos graus ela abre com jawOpen em 1
g2=lambda dx,dz,rx,rz:np.exp(-(dx/rx)**2-(dz/rz)**2)
def mandibula(p,ang): y,z=p[:,1]-QUEIXO[0],p[:,2]-QUEIXO[1]; c,s=np.cos(ang),np.sin(ang); return np.stack([p[:,0]*0,y*c-z*s-y,y*s+z*c-z],1)
def move(p,lado,globo,J_=None,palp=None):
    """lado: 1 lábio de cima, -1 o de baixo; J_: quanto acompanha a mandíbula, para o que está dentro da boca; palp: 1 pálpebra de cima inteira, -1 a de baixo"""
    x,y,z=p.T; dx=x-X0; ax,sx=abs(dx),np.sign(dx); r={k:np.zeros_like(p) for k in EXPR}; d=z-vinco(x); fr=1-ss(-.036,-.014,y); E=ss(-.007,.007,dx); lados=(('Right',1-E),('Left',E)); lado=np.broadcast_to(lado,x.shape); cima,bx=lado>0,lado<0
    ab=np.sqrt(np.clip(1-(ax/LARGO)**2,0,1))
    if J_ is None:
        j=np.where(cima,.42*(1-ab)*(1-ss(0,.021,np.maximum(d,0))),1-(1-(.42+.58*ab))*(1-ss(0,.020,np.maximum(-d,0)))); j=np.where(ax>.045,j*(1-ss(.045,.068,ax)*.5),j)
        h=z-(1.498+.24*y); j=j*ss(-.024,-.004,h)*(1-ss(-.028,.024,y))*(1-ss(1.552,1.577,z))
    else: j=J_
    r['jawOpen']=mandibula(p,np.radians(ABRE)*j); r['jawOpen'][:,1]+=.0020*j
    for n,s in(('jawLeft',1),('jawRight',-1)): r[n][:,0]=s*.0056*j; r[n][:,2]=.0004*j*s*np.clip(dx/.04,-1,1)
    if J_ is not None: return r
    lab=np.exp(-(d/.0085)**2)*fr; canto=g2(np.where(ax<.0225,(ax-.0225)*.72,ax-.0225),d,.0105,.0112)*fr; mac=g2(ax-.037,z-1.565,.015,.014)*fr
    r['mouthClose']=-r['jawOpen']*(np.where(bx,np.exp(-(np.maximum(-d-.005,0)/.008)**2),np.exp(-(np.maximum(d,0)/.008)**2)))[:,None]*.96
    nz=g2(ax-.0135,z-1.560,.0065,.0075)*fr; dorso=g2(ax-.010,z-1.574,.007,.010)*fr; sulco=g2(ax-.022,z-1.551,.008,.011)*fr
    s1,s2,s3,s4=g2(ax-.016,z-1.6010,.012,.0075)*fr,g2(ax-.036,z-1.6065,.013,.0075)*fr,g2(ax-.051,z-1.6060,.010,.0075)*fr,g2(ax-.024,z-1.6190,.028,.012)*fr
    solta=np.ones(len(p)); m_=[(x>o[0]-.0015)&(x<o[1]+.0015)&(y<-.018) for o in OLHO]
    for e,o in enumerate(OLHO): xx=np.clip(x,o[0],o[1]); solta=np.where(m_[e],np.minimum(solta,np.where(z>o[2],ss(.0006,.0060,z-alto(xx,o)),ss(.0006,.0055,baixo(xx,o)-z))),solta) # a sobrancelha e a bochecha não arrastam a borda da pálpebra
    if palp is not None: solta=solta*0
    for (L,k),(e,o) in zip(lados,enumerate(OLHO)):
        firme=np.where(m_[e],solta,1)
        q=r['browDown'+L]; q[:,2]+=(-.0046*s1-.0027*s2-.0008*s3-.0015*s4)*k*solta; q[:,0]+=-sx*(.0038*s1*ss(.002,.010,ax)+.0015*s2)*k*solta; q[:,1]+=(-.0014*s1-.0005*s2)*k*solta
        q=r['browOuterUp'+L]; q[:,2]+=(.0046*s3+.0032*s2+.0018*g2(ax-.043,z-1.622,.019,.012)*fr)*k*solta
        q=r['cheekSquint'+L]; q[:,2]+=(.0034*mac+.0014*g2(ax-.034,z-1.5775,.016,.007)*fr)*k*solta; q[:,1]+=-.0021*mac*k*solta
        q=r['noseSneer'+L]; q[:,2]+=(.0031*nz+.0020*dorso+.0021*sulco)*k*firme; q[:,0]+=sx*.0010*nz*k; q[:,1]+=(-.0005*dorso-.0008*sulco)*k*firme; q[:,2]+=-.0012*s1*k*solta
        q=r['mouthSmile'+L]; q[:,2]+=(.0058*canto+.0030*mac+.0011*sulco)*k*firme; q[:,0]+=sx*(.0047*canto+.0008*mac)*k; q[:,1]+=(.0034*canto-.0025*mac-.0007*sulco)*k*firme
        q=r['mouthFrown'+L]; q[:,2]+=(-.0051*canto-.0010*mac)*k*firme; q[:,0]+=sx*.0009*canto*k; q[:,1]+=.0014*canto*k
        perf=ab*(.66+.34*ss(0,.010,ax)); q=r['mouthUpperUp'+L]; q[:,2]+=np.where(cima,.0062*np.exp(-(d/.0105)**2)*perf*fr,0)*k+(.0014*nz+.0015*sulco)*k; q[:,1]+=np.where(cima,.0010*lab*ab,0)*k-.0006*sulco*k
        q=r['mouthLowerDown'+L]; q[:,2]+=np.where(bx,-.0060*np.exp(-(d/.0110)**2)*perf*fr,0)*k; q[:,1]+=np.where(bx,.0009*lab*ab,0)*k
        q=r['mouthStretch'+L]; q[:,0]+=sx*.0057*canto*k; q[:,2]+=-.0019*canto*k+np.where(cima,.0008,-.0012)*lab*ab*k; q[:,1]+=.0028*canto*k
        q=r['mouthPress'+L]; q[:,2]+=-d*.42*np.exp(-(d/.0096)**2)*fr*k; q[:,1]+=(.0017*lab*ab+.0009*canto)*k; q[:,0]+=-sx*.0010*canto*k
        xx=np.clip(x,o[0],o[1]); a_,b_=alto(xx,o),baixo(xx,o); vao=np.maximum(a_-b_,0); m=(x>o[0]-.001)&(x<o[1]+.001)&(y<-.022); du,dl=z-a_,b_-z; u=np.where(m&(du>-.0004),1-ss(0,.0066,du),0.); l=np.where(m&(dl>-.0004)&(du<0),1-ss(0,.0070,dl),0.)
        if palp is not None: u,l=(palp>0)*m*1.,(palp<0)*m*1.
        for n,fu,fl in(('eyeBlink',-.90,.12),('eyeSquint',-.20,.30),('eyeWide',.24,-.09),('eyeLookUp',.20,.10),('eyeLookDown',-.38,-.12)):
            dz=vao*(fu*u+fl*l); q=r[n+L]; q[:,2]+=dz; q[:,1]+=np.where(u+l>0,globo(xx,z+dz,e)-globo(xx,z,e),0)*np.maximum(u,l)
        r['eyeSquint'+L][:,2]+=.0011*g2(ax-.034,z-1.5785,.016,.007)*fr*k*solta
    q=r['browInnerUp']; q[:,2]+=(.0052*s1+.0020*s2+.0025*g2(ax-.010,z-1.620,.021,.013)*fr)*solta; q[:,0]+=-sx*.0011*s1*ss(.002,.010,ax)*solta
    q=r['mouthFunnel']; q[:,0]+=-sx*.0039*np.minimum(ax/.019,1)*np.exp(-(d/.0105)**2)*(1-ss(.025,.040,ax))*fr; q[:,1]+=-.0050*lab*np.clip(1-(ax/.030)**2,0,1); q[:,2]+=np.where(cima,.0029,-.0035)*lab*ab
    q=r['mouthPucker']; q[:,0]+=-sx*.0082*np.minimum(ax/.019,1)*np.exp(-(d/.0110)**2)*(1-ss(.024,.042,ax))*fr; q[:,1]+=-.0056*lab*np.clip(1-(ax/.029)**2,0,1); q[:,2]+=np.where(cima,.0004,-.0005)*lab*ab
    bo=g2(ax-.041,z-1.541,.016,.018)*(1-ss(-.012,.022,y)); q=r['cheekPuff']; q[:,0]+=sx*.0050*bo; q[:,1]+=-.0034*bo
    return r

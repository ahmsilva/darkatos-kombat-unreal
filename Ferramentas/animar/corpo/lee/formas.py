# as 38 expressões do Marcão do Mal, com os nomes do ARKit: para cada ponto da pele parada, quanto ele anda. Quem as mexe é ADKLutador::Expressao
import numpy as np
from medidas import *
PARES=['eyeBlink','eyeSquint','eyeWide','eyeLookUp','eyeLookDown','browDown','browOuterUp','cheekSquint','noseSneer','mouthSmile','mouthFrown','mouthUpperUp','mouthLowerDown','mouthStretch','mouthPress']
EXPR=[n+l for n in PARES for l in('Right','Left')]+['browInnerUp','jawOpen','jawLeft','jawRight','mouthClose','mouthFunnel','mouthPucker','cheekPuff']
g2=lambda dx,dz,rx,rz:np.exp(-(dx/rx)**2-(dz/rz)**2); un=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
ABRE=17. # graus da mandíbula com jawOpen em 1
def mandibula(p,ang): y,z=p[:,1]-QUEIXO[0],p[:,2]-QUEIXO[1]; c,s=np.cos(ang),np.sin(ang); return np.stack([p[:,0]*0,y*c-z*s-y,y*s+z*c-z],1)
def move(p,lado,globo,J_=None,palp=None):
    """lado: 1 lábio de cima, -1 o de baixo; J_: quanto acompanha a mandíbula, para o que está dentro da boca; palp: 1 pálpebra de cima inteira, -1 a de baixo"""
    x,y,z=p.T; dx=x-X0; ax,sx=abs(dx),np.sign(dx); r={k:np.zeros_like(p) for k in EXPR}; d=z-vinco(x); fr=1-ss(-.050,-.012,y); E=ss(-.010,.010,dx); lados=(('Right',1-E),('Left',E)); cima,bx=lado>0,lado<0
    ab=np.sqrt(np.clip(1-(ax/LARGO)**2,0,1))
    if J_ is None:
        j=np.where(cima,.42*(1-ab)*(1-ss(0,.034,np.maximum(d,0))),1-(1-(.42+.58*ab))*(1-ss(0,.028,np.maximum(-d,0))))
        h=z-(1.497+.55*(y+.075)); j=j*ss(-.034,-.004,h)*(1-ss(-.040,.022,y))*(1-ss(1.572,1.606,z))
    else: j=J_
    r['jawOpen']=mandibula(p,np.radians(ABRE)*j); r['jawOpen'][:,1]+=.0025*j
    for n,s in(('jawLeft',1),('jawRight',-1)): r[n][:,0]=s*.0085*j; r[n][:,2]=.0006*j*s*np.clip(dx/.05,-1,1)
    if J_ is not None: return r
    lab=np.exp(-(d/.0125)**2)*fr; canto=g2(np.where(ax<.0355,(ax-.0355)*.72,ax-.0355),d,.0165,.0175)*fr; mac=g2(ax-.047,z-1.590,.021,.019)*fr; dentro=ss(0,LARGO,ax)
    r['mouthClose']=-r['jawOpen']*(np.where(bx,np.exp(-(np.maximum(-d-.008,0)/.012)**2),np.exp(-(np.maximum(d,0)/.012)**2)))[:,None]*.96
    nz=g2(ax-.026,z-1.588,.010,.011)*fr; dorso=g2(ax-.015,z-1.608,.010,.014)*fr; sulco=g2(ax-.036,z-1.578,.012,.016)*fr
    s1,s2,s3,s4=g2(ax-.021,z-1.6475,.016,.011)*fr,g2(ax-.042,z-1.6535,.015,.0105)*fr,g2(ax-.061,z-1.6510,.013,.0105)*fr,g2(ax-.030,z-1.6740,.034,.015)*fr
    solta=np.ones(len(p)); m_=[(x>c[0]-.002)&(x<c[1]+.002)&(y<-.030) for c in CANTO]
    for e in(0,1): solta=np.where(m_[e],np.minimum(solta,np.where(z>IRIS[e][1],ss(.0015,.0090,z-ALTO[e](x)),ss(.0015,.0080,BAIXO[e](x)-z))),solta) # a sobrancelha e a bochecha não arrastam a borda da pálpebra
    if palp is not None: solta=solta*0
    for (L,k),e in zip(lados,(0,1)):
        q=r['browDown'+L]; q[:,2]+=(-.0058*s1-.0034*s2-.0010*s3-.0020*s4)*k*solta; q[:,0]+=-sx*(.0046*s1*ss(.002,.012,ax)+.0018*s2)*k*solta; q[:,1]+=(-.0020*s1-.0006*s2)*k*solta
        q=r['browOuterUp'+L]; q[:,2]+=(.0058*s3+.0040*s2+.0022*g2(ax-.050,z-1.672,.022,.014)*fr)*k*solta
        q=r['cheekSquint'+L]; q[:,2]+=(.0050*mac+.0020*g2(ax-.042,z-1.612,.020,.009)*fr)*k*solta; q[:,1]+=-.0032*mac*k*solta
        q=r['noseSneer'+L]; q[:,2]+=(.0046*nz+.0030*dorso+.0030*sulco)*k; q[:,0]+=sx*.0014*nz*k; q[:,1]+=(-.0008*dorso-.0012*sulco)*k; q[:,2]+=-.0016*s1*k*solta
        q=r['mouthSmile'+L]; q[:,2]+=(.0088*canto+.0044*mac+.0016*sulco)*k*np.where(m_[e],solta,1); q[:,0]+=sx*(.0072*canto+.0012*mac)*k; q[:,1]+=(.0052*canto-.0036*mac-.0010*sulco)*k*np.where(m_[e],solta,1)
        q=r['mouthFrown'+L]; q[:,2]+=(-.0078*canto-.0016*mac)*k*np.where(m_[e],solta,1); q[:,0]+=sx*.0014*canto*k; q[:,1]+=.0022*canto*k
        perf=ab*(.66+.34*ss(0,.016,ax)); q=r['mouthUpperUp'+L]; q[:,2]+=np.where(cima,.0094*np.exp(-(d/.0165)**2)*perf*fr,0)*k+(.0022*nz+.0024*sulco)*k; q[:,1]+=np.where(cima,.0016*lab*ab,0)*k-.0010*sulco*k
        q=r['mouthLowerDown'+L]; q[:,2]+=np.where(bx,-.0092*np.exp(-(d/.0175)**2)*perf*fr,0)*k; q[:,1]+=np.where(bx,.0014*lab*ab,0)*k
        q=r['mouthStretch'+L]; q[:,0]+=sx*.0088*canto*k; q[:,2]+=(-.0030*canto)*k; q[:,1]+=.0044*canto*k; q[:,2]+=np.where(cima,.0012,-.0018)*lab*ab*k
        q=r['mouthPress'+L]; q[:,2]+=-d*.42*np.exp(-(d/.0150)**2)*fr*k; q[:,1]+=.0026*lab*ab*k; q[:,0]+=-sx*.0016*canto*k; q[:,1]+=.0014*canto*k
        a_,b_=ALTO[e](x),BAIXO[e](x); vao=np.maximum(a_-b_,0); m=(x>CANTO[e][0]-.001)&(x<CANTO[e][1]+.001)&(y<-.030); du,dl=z-a_,b_-z; u=np.where(m&(du>-.0004),1-ss(0,.0108,du),0.); l=np.where(m&(dl>-.0004)&(du<0),1-ss(0,.0095,dl),0.)
        if palp is not None: u,l=(palp>0)*m*1.,(palp<0)*m*1.
        xx=np.clip(x,*CANTO[e])
        for n,fu,fl in(('eyeBlink',-.90,.13),('eyeSquint',-.17,.31),('eyeWide',.24,-.09),('eyeLookUp',.21,.11),('eyeLookDown',-.40,-.12)):
            dz=vao*(fu*u+fl*l); q=r[n+L]; q[:,2]+=dz; q[:,1]+=np.where(u+l>0,globo(xx,z+dz,e)-globo(xx,z,e),0)*np.maximum(u,l)-(.0004*u if n=='eyeBlink' else 0)
        r['eyeSquint'+L][:,2]+=.0016*g2(ax-.042,z-1.6130,.020,.008)*fr*k*solta
    q=r['browInnerUp']; q[:,2]+=(.0068*s1+.0026*s2+.0032*g2(ax-.012,z-1.674,.026,.016)*fr)*solta; q[:,0]+=-sx*.0014*s1*ss(.002,.012,ax)*solta
    q=r['mouthFunnel']; q[:,0]+=-sx*.0060*np.minimum(ax/.030,1)*np.exp(-(d/.0165)**2)*(1-ss(.040,.062,ax))*fr; q[:,1]+=-.0078*lab*np.clip(1-(ax/.046)**2,0,1); q[:,2]+=np.where(cima,.0046,-.0056)*lab*ab
    q=r['mouthPucker']; q[:,0]+=-sx*.0130*np.minimum(ax/.030,1)*np.exp(-(d/.0175)**2)*(1-ss(.038,.066,ax))*fr; q[:,1]+=-.0088*lab*np.clip(1-(ax/.044)**2,0,1); q[:,2]+=np.where(cima,.0006,-.0008)*lab*ab
    bo=g2(ax-.054,z-1.562,.023,.026)*(1-ss(-.03,.02,y)); q=r['cheekPuff']; q[:,0]+=sx*.0070*bo; q[:,1]+=-.0048*bo
    return r

# a capa do Soberano: escreve em cada ponto da malha modelada o lugar dele numa grade de pano (coluna, linha e quanto ele sai dela). No jogo quem se mexe é a grade; a malha, com as dobras do modelo, vai junto (DKCapa.cpp)
# blender -b --factory-startup -P 9_capa.py -- pasta/capa Content/Dados/capa_soberano.malha Fonte/Arena    Deixa em pasta/capa/gola.json as linhas presas, para capa.mjs
import bpy,sys,os,json,struct,numpy as np
S,malha,arena=sys.argv[-3:]
COL,PRESAS,LIN,ALTAS=25,2,34,6; BARRA=.023 # ALTAS: linhas que passam por cima dos ombros, até a omoplata; dali para baixo é uma folha
bpy.ops.wm.open_mainfile(filepath=S+'/baixauv.blend'); m=bpy.data.objects['b'].data; nv=len(m.vertices)
co=np.empty(nv*3); m.vertices.foreach_get('co',co); co=co.reshape(-1,3)
# a folha das costas: um y suave para cada altura e largura; hw: metade da largura em cada altura
b_=co[co[:,2]<1.40]; b_=b_[b_[:,1]>.02]; zs=np.linspace(BARRA,1.36,40); hw=np.array([np.abs(b_[np.abs(b_[:,2]-z)<.03][:,0]).max() for z in zs]); hw=np.maximum.accumulate(hw[::-1])[::-1]; pw=np.polyfit(zs,hw,3); larg=lambda z:np.polyval(pw,z)+.002
def base(z,u): z=(z-.7)/.7; return np.stack([z**i*u**j for i in range(5) for j in(0,2,4)],-1)
u=np.clip(b_[:,0]/larg(b_[:,2]),-1,1); cf=np.linalg.lstsq(base(b_[:,2],u),b_[:,1],rcond=None)[0]; meio=lambda z,u:base(z,u)@cf
# meias linhas do meio das costas até a beira esquerda, em centímetros: a gola, da nuca à clavícula, e as que descem dela por cima do ombro
CURVAS=[[(0,12.5,148.2),(5.5,12,149.5),(10.4,9,153),(11.2,0,152),(9.8,-7.2,147.5)],
 [(0,14.3,145.3),(6,14.4,146.3),(12.3,12.3,150.6),(14.2,1,152.2),(12.2,-7.2,148.2)],
 [(0,15.1,141.3),(6.2,15,141.8),(13.4,14.2,145.4),(17.6,4.5,151),(15.4,-4.6,149)],
 [(0,15,136.8),(6.3,14.9,137),(13.6,14.7,139.4),(20.3,9.5,147.3),(19.5,.4,150)],
 [(0,14.9,132.2),(6.4,14.9,132.4),(13,14.6,133.6),(19.6,13.4,138.4),(23.8,8,145.9)]]
def curva(c,u):
    c=np.array(c,float)/100; x=min(max(u,0),1)*(len(c)-1); i=min(len(c)-2,int(x)); t=x-i; a,b,d,e=c[max(0,i-1)],c[i],c[i+1],c[min(len(c)-1,i+2)]; return .5*(2*b+(d-a)*t+(2*a-5*b+4*d-e)*t*t+(3*b-a-3*d+e)*t**3)
us=np.linspace(-1,1,COL); g0=np.zeros((LIN,COL,3))
for l in range(LIN):
    for k,q in enumerate(us):
        if l<ALTAS-1: p=curva(CURVAS[l],abs(q)); p[0]*=1 if q>=0 else -1
        else: w=(l-ALTAS+1)/(LIN-ALTAS); z=1.275+(BARRA-1.275)*w+(1-w)*.115*abs(q)**3; p=np.array((q*larg(z),float(meio(np.array(z),np.array(q))),z))
        g0[l,k]=p
for _ in range(2): h=g0.copy(); h[1:ALTAS+3]=.5*g0[1:ALTAS+3]+.25*(g0[:ALTAS+2]+g0[2:ALTAS+4]); g0=h # sem quina entre as linhas de cima e a folha
print('LOG meia largura',hw[[0,20,39]].round(3))
ue=lambda p:np.stack([p[...,0]*100,-p[...,1]*100,p[...,2]*100],-1); G=ue(g0)
def dobra(G): # a grade com os pontos do meio, como em UDKCapa::Desenhar
    L,C=G.shape[:2]; D=np.zeros((L*2-1,C*2-1,3)); D[::2,::2]=G
    def m_(A): # ao longo do primeiro eixo
        n=len(A); r=np.zeros((n-1,)+A.shape[1:]); 
        for i in range(n-1): B,C_=A[i],A[i+1]; a=A[i-1] if i else 2*B-C_; d=A[i+2] if i+2<n else 2*C_-B; r[i]=((B+C_)*9-a-d)/16
        return r
    D[::2,1::2]=m_(G.transpose(1,0,2)).transpose(1,0,2); D[1::2]=m_(D[::2]); return D
def nos(D):
    l0=np.maximum(0,np.arange(len(D))-1); l1=np.minimum(len(D)-1,np.arange(len(D))+1); k0=np.maximum(0,np.arange(D.shape[1])-1); k1=np.minimum(D.shape[1]-1,np.arange(D.shape[1])+1)
    U=D[:,k1]-D[:,k0]; W=D[l1]-D[l0]; N=np.cross(U,W); SU=np.linalg.norm(U,axis=-1); SW=np.linalg.norm(W,axis=-1); return U/SU[...,None],W/SW[...,None],N/np.linalg.norm(N,axis=-1)[...,None],SU,SW
D=dobra(G); Ud,Wd,Nd,SU,SW=nos(D); L2,C2=D.shape[:2]; pts=ue(co)
from mathutils.kdtree import KDTree
kd=KDTree(L2*C2); [kd.insert(p,i) for i,p in enumerate(D.reshape(-1,3))]; kd.balance(); ini=np.array([kd.find(p)[1] for p in pts]); y,x=(ini//C2).astype(float),(ini%C2).astype(float)
def em(A,x,y): k=np.minimum(x.astype(int),C2-2); l=np.minimum(y.astype(int),L2-2); a,b=(x-k)[:,None],(y-l)[:,None]; return A[l,k]*(1-a)*(1-b)+A[l,k+1]*a*(1-b)+A[l+1,k]*(1-a)*b+A[l+1,k+1]*a*b
e3=lambda A:A[...,None] if A.ndim==2 else A
for _ in range(40): # o lugar de cada ponto na grade é aquele de onde ele sai reto para fora
    O,N_,U_,W_=em(D,x,y),em(Nd,x,y),em(Ud,x,y),em(Wd,x,y); r=pts-O; M_=np.stack([U_*em(e3(SU),x,y)/2,W_*em(e3(SW),x,y)/2,N_],-1); d=np.linalg.solve(M_,r[...,None])[...,0]
    x=np.clip(x+np.clip(d[:,0],-1,1)*.6,0,C2-1); y=np.clip(y+np.clip(d[:,1],-1,1)*.6,0,L2-1)
O,N_,U_,W_=em(D,x,y),em(Nd,x,y),em(Ud,x,y),em(Wd,x,y); sai=((pts-O)*N_).sum(1)/(N_*N_).sum(1); erro=np.linalg.norm(pts-O-N_*sai[:,None],axis=1); print('LOG sai da folha',np.percentile(sai,[0,5,50,95,100]).round(2),'erro cm',np.percentile(erro,[50,95,99,100]).round(2))
A_=lambda i:[round(float(v),3) for v in i]
json.dump(dict(colunas=COL,presas=PRESAS,linhas=LIN,comprimento=float(np.linalg.norm(np.diff(G[PRESAS-1:,COL//2],axis=0),axis=1).sum()),barra=float(larg(BARRA))*200,bacia=52,pontos=[A_(p) for p in G[:PRESAS].reshape(-1,3)],grade=[A_(p) for p in G.reshape(-1,3)]),open(S+'/gola.json','w'))
# um ponto por canto diferente da folha de textura
m.calc_tangents(); nl=len(m.loops); vi=np.empty(nl,np.int32); m.loops.foreach_get('vertex_index',vi); uv=np.empty(nl*2,np.float32); m.uv_layers.active.data.foreach_get('uv',uv); uv=uv.reshape(-1,2); tg=np.empty(nl*3,np.float32); m.loops.foreach_get('tangent',tg); tg=tg.reshape(-1,3); sg=np.empty(nl,np.float32); m.loops.foreach_get('bitangent_sign',sg)
nn=np.empty(nv*3,np.float32); m.vertices.foreach_get('normal',nn); nn=nn.reshape(-1,3); assert all(p.loop_total==3 for p in m.polygons)
ch=np.c_[vi,np.round(uv*8192).astype(np.int64),sg>0]; _,prim,inv=np.unique(ch,axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); v=vi[prim]
t=np.zeros((len(prim),3)); np.add.at(t,inv,tg); t/=np.maximum(np.linalg.norm(t,axis=1),1e-6)[:,None]; g=lambda a:np.c_[a[:,0],-a[:,1],a[:,2]]
eixos=np.stack([U_,N_,-W_],-1)[v]; local=lambda a:np.linalg.solve(eixos,g(a)[...,None])[...,0] # nos eixos do próprio pano: ao longo da linha, para fora, para cima
tab=np.c_[x[v]/2,y[v]/2,sai[v],local(nn[v]),local(t),np.sign(sg[prim]),uv[prim,0],1-uv[prim,1]].astype('<f4'); assert tab.shape[1]==12 and np.isfinite(tab).all()
with open(malha,'wb') as f: f.write(b'DKC2'+struct.pack('<4i',COL,LIN,len(tab),len(inv))); f.write(SU.astype('<f4').tobytes()); f.write(SW.astype('<f4').tobytes()); f.write(tab.tobytes()); f.write(inv.astype('<i4').tobytes())
print('LOG pontos',len(tab),'triângulos',len(inv)//3,'grade',COL,LIN)
# texturas
def enche(p):
    a=p[...,3]>.5; c=p[...,:3]*a[...,None]
    pir=[(c,a.astype(np.float32))]
    while pir[-1][1].shape[0]>8: q,w=pir[-1]; h=w.shape[0]//2; pir.append((q.reshape(h,2,h,2,3).sum((1,3)),w.reshape(h,2,h,2).sum((1,3))))
    q=pir[-1][0]/np.maximum(pir[-1][1],1e-6)[...,None]
    for x,w in pir[-2::-1]: q=q.repeat(2,0).repeat(2,1); q=np.where((w>0)[...,None],x/np.maximum(w,1e-6)[...,None],q)
    return q
def grava(p,nome):
    p=np.clip(p,0,1).astype(np.float32); A,L=p.shape[:2]; im=bpy.data.images.new(nome,L,A,alpha=False); im.colorspace_settings.name='Non-Color'; q=np.ones((A,L,4),np.float32); q[...,:3]=p; im.pixels.foreach_set(q.ravel()); im.filepath_raw=os.path.join(arena,nome+'.png'); im.file_format='PNG'; im.save()
K={k:np.load(S+'/bake/'+k+'.npy').astype(np.float32) for k in('cor','nor','rm','ao')}
c=K['cor']; r=c[...,:3]; tem=c[...,3]>.5; bom=(r[...,1]<.5*r[...,0])&(r[...,2]<.62*r[...,0]); print('LOG fora da cor',float((tem&~bom).sum()/tem.sum())); c[...,3]=np.where(bom,c[...,3],0) # azul e pele que vieram do corpo
meia=lambda p:p.reshape(p.shape[0]//2,2,p.shape[1]//2,2,-1).mean((1,3))
rm,ao=enche(K['rm']),enche(K['ao']); grava(meia(enche(c)),'T_Capa_Soberano'); grava(meia(enche(K['nor'])),'T_Capa_Soberano_N'); grava(np.dstack([.3+.7*ao[...,0],np.clip(rm[...,1],.45,1),0*rm[...,2]]),'T_Capa_Soberano_ARM'); print('LOG fim')

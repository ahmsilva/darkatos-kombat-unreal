# abre a foto do corpo (PNG) que vem dentro do .glb, só com o numpy
import struct,zlib,numpy as np
def png(q):
    p=8; dad=b''
    while p<len(q):
        n,t=struct.unpack('>I4s',q[p:p+8])
        if t==b'IHDR': L,A,bits,cor=struct.unpack('>IIBB',q[p+8:p+18])
        if t==b'IDAT': dad+=q[p+8:p+8+n]
        p+=12+n
    c={2:3,6:4}[cor]; r=np.frombuffer(zlib.decompress(dad),np.uint8).reshape(A,1+L*c); s=np.zeros((A,L*c),np.uint8); ant=np.zeros(L*c,np.uint8)
    for y in range(A):
        f=r[y,0]; x=r[y,1:]
        if f==1: x=np.cumsum(x.reshape(L,c).astype(np.uint32),0).astype(np.uint8).ravel()
        elif f==2: x=x+ant
        elif f in(3,4):
            x=x.reshape(L,c).tolist(); up=ant.reshape(L,c).tolist(); e=[0]*c; ue=[0]*c; o=[]
            for i in range(L):
                n=[]
                for k in range(c):
                    aa,bb,cc=e[k],up[i][k],ue[k]
                    if f==3: pr=(aa+bb)>>1
                    else: pp=aa+bb-cc; pa,pb,pc=abs(pp-aa),abs(pp-bb),abs(pp-cc); pr=aa if pa<=pb and pa<=pc else bb if pb<=pc else cc
                    n.append((x[i][k]+pr)&255)
                o.append(n); e=n; ue=up[i]
            x=np.array(o,np.uint8).ravel()
        s[y]=x; ant=s[y]
    return s.reshape(A,L,c)[...,:3]
def abre(G,B): v=G['bufferViews'][G['images'][0]['bufferView']]; return png(B[v['byteOffset']:v['byteOffset']+v['byteLength']])

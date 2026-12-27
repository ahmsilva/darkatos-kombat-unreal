# abre a malha reduzida numa folha de textura só
import os,bpy,sys,math,numpy as np,time
S=sys.argv[-1]; bpy.ops.wm.open_mainfile(filepath=S+'/baixa.blend'); o=bpy.data.objects['b']; m=o.data; t0=time.time()
def log(*a): print('LOG',round(time.time()-t0,1),*a,flush=True)
bpy.context.view_layer.objects.active=o; o.select_set(True)
while m.uv_layers: m.uv_layers.remove(m.uv_layers[0])
m.uv_layers.new(name='UV'); nf=len(m.polygons)
def modo(x): bpy.ops.object.mode_set(mode=x)
modo('EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(60),island_margin=0,area_weight=.4); modo('OBJECT')
co=np.array([v.co[:] for v in m.vertices]); tri=np.array([p.vertices[:] for p in m.polygons]); nor=np.array([p.normal[:] for p in m.polygons]); area=np.array([p.area for p in m.polygons]); cen=co[tri].mean(1)
def luv(): u=np.empty(nf*6,np.float32); m.uv_layers[0].data.foreach_get('uv',u); return u.reshape(nf,3,2)
# vizinhas por aresta
E={}
for f in range(nf):
    for k in range(3): a,b=tri[f,k],tri[f,(k+1)%3]; E.setdefault((min(a,b),max(a,b)),[]).append((f,k))
par=[(v[0],v[1],np.linalg.norm(co[k[0]]-co[k[1]])) for k,v in E.items() if len(v)==2]
def ilhas(U):
    P=list(range(nf))
    def r(x):
        while P[x]!=x: P[x]=P[P[x]]; x=P[x]
        return x
    for (f,k),(g,j),_ in par:
        if abs(U[f,k]-U[g,(j+1)%3]).max()<1e-6 and abs(U[f,(k+1)%3]-U[g,j]).max()<1e-6: P[r(f)]=r(g)
    return np.array([r(x) for x in range(nf)])
PLANA=luv(); lab=ilhas(PLANA); base=lab.copy(); log('smart',len(set(lab)))
def junta(lab,minimo,amin):
    for it in range(12):
        ids,inv,cont=np.unique(lab,return_inverse=True,return_counts=True); ar=np.bincount(inv,area); viz={}; N=np.stack([np.bincount(inv,nor[:,k]*area) for k in range(3)],1); N/=np.linalg.norm(N,axis=1)[:,None]+1e-12
        for (f,_),(g,_),w in par:
            a,b=inv[f],inv[g]
            if a!=b:
                c=w*(1.2+N[a]@N[b])
                viz.setdefault(a,{}).setdefault(b,0); viz[a][b]+=c; viz.setdefault(b,{}).setdefault(a,0); viz[b][a]+=c
        peq=[i for i in np.argsort(ar) if (cont[i]<minimo or ar[i]<amin) and i in viz]
        if not peq: break
        para=np.arange(len(ids)); mexeu=set()
        for i in peq:
            if i in mexeu: continue
            j=max(viz[i],key=viz[i].get)
            if para[j]!=j: continue
            para[i]=j; mexeu.add(j); mexeu.add(i)
        lab=ids[para[inv]]
    return lab
def abre(lab,quais=None):
    m.edges.foreach_set('use_seam',np.zeros(len(m.edges),bool)); cha={tuple(sorted(e.vertices)):e.index for e in m.edges}; s=np.zeros(len(m.edges),bool)
    for (f,k),(g,_),_w in par:
        if lab[f]!=lab[g]: a,b=tri[f,k],tri[f,(k+1)%3]; s[cha[(min(a,b),max(a,b))]]=True
    m.edges.foreach_set('use_seam',s); m.polygons.foreach_set('select',np.ones(nf,bool) if quais is None else quais); m.update()
    modo('EDIT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.unwrap(method='ANGLE_BASED',margin=0,fill_holes=True); modo('OBJECT')
def ruins(U,lab):
    s=np.cross(U[:,1]-U[:,0],U[:,2]-U[:,0])/2; R=set()
    ids,inv=np.unique(lab,return_inverse=True); ordem=np.argsort(inv); cort=np.split(ordem,np.cumsum(np.bincount(inv))[:-1])
    for i,fs in zip(ids,cort):
        a=s[fs]; tot=abs(a).sum()
        if min(a[a>0].sum(),-a[a<0].sum())>.015*tot: R.add(i); continue
        k=np.sqrt(abs(a)/tot/(area[fs]/area[fs].sum())+1e-12); 
        if (area[fs]*((k<.45)|(k>2.6))).sum()>.04*area[fs].sum(): R.add(i); continue
        # sobreposição: pinta numa grade
        u=U[fs]; mn=u.reshape(-1,2).min(0); L=(u.reshape(-1,2).max(0)-mn).max()+1e-9; g=160; q=(u-mn)/L*g; G=np.zeros((g+1,g+1),np.int16)
        for t in q:
            x0,y0=np.floor(t.min(0)).astype(int); x1,y1=np.ceil(t.max(0)).astype(int); xs,ys=np.meshgrid(np.arange(x0,min(x1,g)+1)+.5,np.arange(y0,min(y1,g)+1)+.5)
            d=(t[1,0]-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(t[1,1]-t[0,1])
            if abs(d)<1e-9: continue
            w1=((xs-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(ys-t[0,1]))/d; w2=((t[1,0]-t[0,0])*(ys-t[0,1])-(xs-t[0,0])*(t[1,1]-t[0,1]))/d; ok=(w1>0)&(w2>0)&(w1+w2<1)
            G[np.minimum(ys[ok].astype(int),g),np.minimum(xs[ok].astype(int),g)]+=1
        if (G>1).sum()>.02*(G>0).sum(): R.add(i)
    return R
cur=junta(lab,40,.0006); log('juntas',len(set(cur))); abre(cur); U=luv(); R=ruins(U,cur); log('ruins',len(R))
for mn,am in ((14,.00015),(5,.00003),(0,0)):
    if not R: break
    mal=np.isin(cur,list(R)); sub=base.copy(); sub[~mal]=-1-cur[~mal]
    # junta só dentro das ruins
    nova=sub if mn==0 else np.where(mal,junta(np.where(mal,base+0,10**7+cur),mn,am),cur)
    nova=np.where(mal,nova+10**8*(1+len(R)%7),cur); ids,nova=np.unique(nova,return_inverse=True); cur=nova; abre(cur,mal); U=luv(); R=ruins(U,cur); log('de novo',len(set(cur)),'ruins',len(R))
# as que nem assim abrem ficam esmagadas em poucos pontos, e tudo o que está nelas sai de uma cor só: voltam para a projeção plana do começo, que nunca esmaga
def plana(U,mal,lab): U=U.copy(); U[mal]=PLANA[mal]; m.uv_layers[0].data.foreach_set('uv',U.astype(np.float32).ravel()); m.update(); return np.unique(np.where(mal,base+10**9,lab),return_inverse=True)[1]
if R: cur=plana(U,np.isin(cur,list(R)),cur)
def esmagadas():
    U=luv().astype(np.float64); s=abs((U[:,1,0]-U[:,0,0])*(U[:,2,1]-U[:,0,1])-(U[:,1,1]-U[:,0,1])*(U[:,2,0]-U[:,0,0]))/2; inv=np.unique(cur,return_inverse=True)[1]; A=np.bincount(inv,area); B=np.bincount(inv,s)+1e-15; k=np.sqrt(s/B[inv]/(area/A[inv])+1e-12); return U,(k<.3)&(area>1e-9),inv
U,e,inv=esmagadas(); ruim=np.bincount(inv,area*e)>np.maximum(.02*np.bincount(inv,area),2e-5); log('ilhas com parte esmagada',int(ruim.sum()),'área',round(float(area[e].sum()),5))
if ruim.any(): cur=plana(U,ruim[inv],cur); U,e,inv=esmagadas(); log('depois da projeção plana, área esmagada',round(float(area[e].sum()),5))
# tamanho de cada ilha na folha
U=luv().astype(np.float64); s=abs(np.cross(U[:,1]-U[:,0],U[:,2]-U[:,0]))/2; ids,inv=np.unique(cur,return_inverse=True); A=np.bincount(inv,area); B=np.bincount(inv,s)+1e-12; C=np.stack([np.bincount(inv,cen[:,k]*area) for k in range(3)],1)/A[:,None]; Nn=np.bincount(inv,nor[:,1]*area)/A
K=np.sqrt(A/B); QUEIXO=float(os.environ.get('DK_QUEIXO','1.56')) # o rosto ganha mais textura: daqui para cima
for i,c in enumerate(C):
    if os.environ.get('DK_PECA')=='capa': break # o pano ganha textura por igual
    if abs(c[0])>.36 and c[2]<.955: K[i]*=1.8
    elif c[2]>QUEIXO and abs(c[0])<.085 and c[1]<.01 and c[2]<1.73: K[i]*=2.
    elif c[2]>1.6: K[i]*=.95
    elif .045<c[2]<.5: K[i]*=.9
U=(U*K[inv][:,None,None]).astype(np.float32); m.uv_layers[0].data.foreach_set('uv',U.ravel()); m.polygons.foreach_set('select',np.ones(nf,bool)); m.update()
modo('EDIT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True,scale=True,margin_method='FRACTION',margin=.0014,shape_method='CONVEX'); modo('OBJECT')
U=luv(); log('uso da folha',round(float(abs(np.cross(U[:,1]-U[:,0],U[:,2]-U[:,0])).sum()/2),3),'ilhas',len(ids)); bpy.ops.wm.save_as_mainfile(filepath=S+'/baixauv.blend')

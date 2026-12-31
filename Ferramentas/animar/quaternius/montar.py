# Animações grátis da Quaternius (Universal Animation Library 1 e 2, CC0: uso livre, até comercial) para o nosso esqueleto.
# Os pacotes não ficam no projeto. O 2 é o "Universal Animation Library 2[Standard].zip", de https://quaternius.itch.io/universal-animation-library-2 (usa Unreal-Godot/UAL2_Standard_RM.glb).
# O 1 pode ser o GLB grátis do site ou a cópia do ozz-animation (media/fbx/quaternius/ual.fbx), passada para GLB no Blender.
# Grava em Content/Dados: capturas_quaternius.json (os golpes e o levantar que entram na luta; passam na frente dos de capturas_golpes.json) e mostruario.json (todas, para ver no Treino com F6).
# Não gostou de um golpe? Apague a linha dele em capturas_quaternius.json: volta o de antes, sem compilar.
# Uso, da raiz do projeto: python -I Ferramentas/animar/quaternius/montar.py <UAL2_Standard_RM.glb> <ual1.glb>
import json, os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from glb import Pacote, Clipe
import conv, corpo
from conv import suave, liso, INTEIRA
FIO=18
# ---------- os golpes: pacote, animação, começo, instante em que a lâmina (ou o membro) cruza a frente e fim, em segundos da animação. Em dois toques, os nós são [tempo novo, tempo da animação]
GOLPES={
 'sobe@boris':(2,'Sword_Regular_A',0.,.245,.43),'passoCorte@boris':(2,'Sword_Regular_B',0.,.262,.53),'saque@boris':(2,'Sword_Dash',.05,.322,.85),'lua@boris':(2,'Sword_Heavy_Combo',.82,1.125,1.40),'desce@boris':(2,'Sword_Regular_C',.40,.655,1.),
 'cruzCortada@boris':(2,'Sword_Regular_Combo',[[0,0],[.245,.245],[.285,.30],[.345,.56],[.445,.69],[.721,.95]],.245,None),
 'fogueira@mario':(2,'Sword_Dash',.05,.322,.75),'faisca@mario':(2,'Sword_Heavy_Combo',.20,.475,.72),'passoFogo@mario':(2,'Sword_Regular_B',0.,.262,.53),'anelFogo@mario':(2,'Sword_Heavy_Combo',1.45,1.79,2.10),'solNasce@mario':(1,'Sword_Attack',.55,.86,1.10),
 'solPoente@mario':(2,'Sword_Heavy_Combo',2.25,2.61,3.10),'fenixGiro@mario':(2,'Sword_Regular_Combo',.82,1.14,1.42),
 'chamaDupla@mario':(2,'Sword_Regular_Combo',[[0,.43],[.262,.69],[.32,.78],[.38,1.03],[.462,1.14],[.738,1.36]],.262,None),
 'cruzado@marcao':(2,'Melee_Hook',0.,.255,.47),'marreta':(2,'OverhandThrow',.12,.47,.95,'espelha'),'atropelo':(2,'Shield_Dash',0.,.125,.60)}
ESPADA=lambda n:n.split('@')[-1] in('boris','mario')
# ---------- o mostruário: o que é cada uma, em português
PT={'Chest_Open':'abrir um baú','ClimbUp_1m':'subir num muro de 1 m','Consume':'comer ou beber','Farm_Harvest':'colher','Farm_PlantSeed':'plantar','Farm_Watering':'regar','Hit_Knockback':'levar um golpe e ser jogado longe','Idle_FoldArms_Loop':'parado de braços cruzados','Idle_Lantern_Loop':'parado com lanterna','Idle_No_Loop':'dizer que não','Idle_Rail_Call':'chamar alguém, encostado na grade','Idle_Rail_Loop':'encostado na grade','Idle_Shield_Break':'guarda quebrada','Idle_Shield_Loop':'guarda com escudo','Idle_TalkingPhone_Loop':'falar ao telefone','LayToIdle':'levantar do chão','Melee_Hook':'gancho de punho','Melee_Hook_Rec':'volta do gancho à guarda','NinjaJump_Idle_Loop':'salto ninja: no ar','NinjaJump_Land':'salto ninja: pouso','NinjaJump_Start':'salto ninja: impulso','OverhandThrow':'arremesso por cima','Shield_Dash':'investida com escudo','Shield_OneShot':'bloqueio rápido com escudo','Slide_Exit':'carrinho: fim','Slide_Loop':'carrinho: deslizando','Slide_Start':'carrinho: começo','Sword_Block':'espada: bloqueio','Sword_Dash':'espada: corte em investida','Sword_Heavy_Combo':'espada: combo pesado, 4 cortes','Sword_Regular_A':'espada: corte 1','Sword_Regular_A_Rec':'espada: volta do corte 1','Sword_Regular_B':'espada: corte 2','Sword_Regular_B_Rec':'espada: volta do corte 2','Sword_Regular_C':'espada: corte 3, com salto','Sword_Regular_Combo':'espada: combo de 3 cortes','TreeChopping_Loop':'machado na árvore','Walk_Carry_Loop':'andar carregando peso','Yes':'dizer que sim','Zombie_Idle_Loop':'zumbi parado','Zombie_Scratch':'zumbi: unhada','Zombie_Walk_Fwd_Loop':'zumbi andando',
 'Crouch_Fwd_Loop':'andar agachado','Crouch_Idle_Loop':'agachado','Dance_Loop':'dança','Death01':'morrer','Driving_Loop':'dirigir','Fixing_Kneeling':'consertar algo de joelhos','Hit_Chest':'levar no peito','Hit_Head':'levar na cabeça','Idle_Loop':'parado','Idle_Talking_Loop':'conversar','Idle_Torch_Loop':'parado com tocha','Interact':'mexer em algo','Jog_Fwd_Loop':'trote','Jump_Land':'salto: pouso','Jump_Loop':'salto: no ar','Jump_Start':'salto: impulso','PickUp_Table':'pegar algo na mesa','Pistol_Aim_Down':'pistola: mira baixa','Pistol_Aim_Neutral':'pistola: mira','Pistol_Aim_Up':'pistola: mira alta','Pistol_Idle_Loop':'pistola: parado','Pistol_Reload':'pistola: recarregar','Pistol_Shoot':'pistola: tiro','Punch_Cross':'soco direto','Punch_Enter':'entrar na guarda de boxe','Punch_Jab':'jab','Push_Loop':'empurrar','Roll':'cambalhota','Sitting_Enter':'sentar','Sitting_Exit':'levantar da cadeira','Sitting_Idle_Loop':'sentado','Sitting_Talking_Loop':'conversar sentado','Spell_Simple_Enter':'magia: preparar','Spell_Simple_Exit':'magia: guardar','Spell_Simple_Idle_Loop':'magia: mão erguida','Spell_Simple_Shoot':'magia: disparar','Sprint_Loop':'corrida','Swim_Fwd_Loop':'nadar','Swim_Idle_Loop':'boiar','Sword_Attack':'espada: corte de cima e volta','Sword_Idle':'espada: guarda','Walk_Formal_Loop':'andar formal','Walk_Loop':'andar'}
FORA=('A_TPose','Roll_RM','Sword_Attack_RM') # a pose de repouso e as repetidas
FICHA=json.load(open('Content/Dados/golpes.json',encoding='utf-8'))['golpes']
def numeros(s,pulso=False,duas=None):
    r=[]
    for i in range(len(s['q'])):
        v=[round(float(x),2 if e[0]=='n' else 1)+0. for e in INTEIRA for x in s[e][i]]
        if pulso: v+=[round(float(x),1)+0. for x in s['maos'][i]]+[round(float(duas[i]),2)+0. if duas is not None else 0.]
        r.append(v)
    return r
def amostra(c,nos):
    """troca o relógio do clipe: nós [tempo novo, tempo da animação]"""
    N=np.array(nos,float); n=int(round(N[-1,0]*30))+1; t=np.clip(np.interp(np.arange(n)/30,N[:,0],N[:,1])*30,0,c.n-1.001); i=t.astype(int); w=(t-i)[:,None]
    for j in c.p: c.p[j]=c.p[j][i]*(1-w)+c.p[j][i+1]*w
    for j in c.r:
        a,b=c.r[j][i],c.r[j][i+1]; b=b*np.where((a*b).sum(-1,keepdims=True)<0,-1,1); q=a*(1-w)+b*w; c.r[j]=q/np.linalg.norm(q,axis=-1,keepdims=True)
    c.n=n; c.dur=(n-1)/30; return c
def golpe(nome,op):
    pac,clipe,a,bate,b=op[:5]; c=Clipe(P[pac],clipe,'anda')
    if isinstance(a,list): c=amostra(c,a); a,b=0.,c.dur
    s=corpo.converte(c,a,b,anda=.25,reto=True); i=min(len(s['q'])-1,int(round((bate-a)*30)))
    s['q'][:,4]-=360*np.round(s['q'][i,4]/360); s['q'][:,:2]=np.clip(s['q'][:,:2],-26,26); s['q'][:,2]=np.minimum(s['q'][:,2],10)
    olho=(180-(s['q'][:,4]+s['t'][:,1]))%360-180; s['c'][:,1]+=(np.clip(olho,-70,70)-s['c'][:,1])*.7 # o rosto não larga o rival
    if 'espelha' in op: s=conv.vira(s)|{'maos':s['maos'][:,[2,3,0,1]]}
    duas=None
    if nome.endswith('@mario'): d=np.linalg.norm(c.p['hand_r']-c.p['hand_l'],axis=1); d=np.interp(a*30+np.arange(len(s['q'])),np.arange(c.n),d); duas=liso(1-suave(50,95,d),1.2) # as duas mãos no cabo; na parte aberta do corte a esquerda solta
    return dict(dur=round((len(s['q'])-1)/30,3),impacto=round(bate-a,3),duas=0,fio=FIO if ESPADA(nome) else 0,md=[0,0],de=clipe,quadros=numeros(s,ESPADA(nome),duas)),(s,c)
def escreve(arq,topo,grupos):
    L=['{','"_leia":'+json.dumps(topo,ensure_ascii=False)+',']
    for g,(k,v) in enumerate(grupos.items()): d=list(v.items()); L.append(json.dumps(k)+':{'); L+=[json.dumps(a,ensure_ascii=False)+':'+json.dumps(b,ensure_ascii=False,separators=(',',':'))+(',' if j+1<len(d) else '') for j,(a,b) in enumerate(d)]; L.append('}'+(',' if g+1<len(grupos) else ''))
    t='\n'.join(L+['}'])+'\n'; json.loads(t); open(arq,'w',encoding='utf-8',newline='\n').write(t)
P={2:Pacote(sys.argv[1]),1:Pacote(sys.argv[2])}
VER={}; golpes={}
for n,op in GOLPES.items(): assert n.split('@')[0] in FICHA,n; golpes[n],VER[n]=golpe(n,op)
c=Clipe(P[2],'LayToIdle'); lev=corpo.converte(c); inteiras={'Levanta_Zonzo':dict(dur=round(c.dur,3),quadros=numeros(lev))}
USO={}
for n,op in GOLPES.items(): USO.setdefault((op[0],op[1]),[]).append(n)
USO[2,'LayToIdle']=['quem se levanta machucado']
mostra={}
for pac in(2,1):
    for n in P[pac].clipes:
        if n in FORA: continue
        c=Clipe(P[pac],n); s=corpo.converte(c); ciclo=n.endswith('_Loop') or n in('Sword_Idle','Pistol_Aim_Down','Pistol_Aim_Neutral','Pistol_Aim_Up'); mostra[n]=dict(nome=PT[n],pacote=pac,uso=USO.get((pac,n),[]),ciclo=ciclo,espada=n.startswith('Sword') or n=='TreeChopping_Loop',fio=FIO,quadros=numeros(s,True))
if __name__=='__main__':
    escreve('Content/Dados/capturas_quaternius.json','Golpes e o levantar tirados das animações grátis da Quaternius (CC0) por Ferramentas/animar/quaternius/montar.py. Passam na frente dos de capturas_golpes.json: apague a linha de um golpe e volta o de antes. Quadros como os de lá e, nos de espada, mais cinco números: pulso direito [torce, dobra], pulso esquerdo e quanto a esquerda segura o cabo. de: a animação de onde veio.',dict(golpes=golpes,inteiras=inteiras))
    escreve('Content/Dados/mostruario.json','Todas as animações grátis da Quaternius (CC0), para ver no Treino com F6. Só é lido quando se abre o mostruário. Feito por Ferramentas/animar/quaternius/montar.py.',dict(animacoes=mostra))
    print(len(golpes),'golpes',len(mostra),'no mostruário',[os.path.getsize('Content/Dados/'+f)//1024 for f in('capturas_quaternius.json','mostruario.json')],'KB')

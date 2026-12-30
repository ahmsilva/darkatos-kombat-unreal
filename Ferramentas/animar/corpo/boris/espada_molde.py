# as medidas da espada do Boris, usadas por espada.py (a forma) e espada_textura.py (a pintura). Metros; a lâmina sai do cabo para +Z e o gume olha para +Y
import math
L,A=4096,1024                                   # a folha da textura
CABO=dict(z0=-.1200,z1=.1125,rx=.0130,ry=.0185,rc=.0055,sulco=(-.088,.056),lin=(470,310))   # lin: primeira linha e altura da faixa na folha
BAINHA=dict(z0=.1150,z1=.8800,rx=.0138,ry=.0245,rc=.0052,sulco=(.300,.822),lin=(8,440))
LARGO,FUNDO=.0019,.0011                         # o sulco: meia largura e profundidade
PONTO=4080/(BAINHA['z1']-BAINHA['z0'])          # pontos da folha por metro
CHAPAS=['prata','escuro','corda','latao']       # metais e corda, em quadrados de 240 a partir da coluna 1500
def meia(p): return 2*(p['rx']-p['rc'])+2*(math.pi/2*p['rc'])+2*(p['ry']-p['rc'])   # meia volta, do meio do gume ao meio do dorso
def quina(p): return ((p['rx']-p['rc'])+math.pi/4*p['rc'])/meia(p)                  # onde fica a quina nessa meia volta
def coluna(p,z): return 8+(z-p['z0'])*PONTO

# onde ficam os olhos, a boca, a gola, os pulsos e a faixa no SK_Lee (metros; X para a esquerda dele, Y para trás, Z para cima), medidos na foto do rosto com o modelo parado. Se o modelo mudar, meça de novo
import numpy as np
from scipy.interpolate import PchipInterpolator
def curva(p): p=np.array(p)/1000.; f=PchipInterpolator(p[:,0],p[:,1]); a,b=p[0,0],p[-1,0]; return lambda x:f(np.clip(x,a,b))
X0=.0025 # o meio do rosto
# direito (0) e esquerdo (1): cantos, borda da pálpebra de cima e da de baixo
ALTO=[curva([(-52.5,1630.6),(-50,1632.4),(-47,1634.2),(-43,1635.4),(-38,1636),(-33,1635.8),(-29,1634.8),(-25,1632.6),(-21.5,1630),(-18.5,1627.6)]),curva([(24,1629.5),(28.5,1632),(31,1634.6),(35,1636),(41,1636.3),(46,1635.8),(50,1634.9),(54,1633),(57.5,1631),(59,1630)])]
BAIXO=[curva([(-52.5,1630.4),(-50,1629),(-47,1627),(-43,1625.5),(-39,1625.2),(-35,1625.7),(-31,1627.1),(-27,1628.3),(-22,1628),(-18.5,1627.4)]),curva([(24,1629.2),(26,1628.9),(29,1629.6),(32,1629.5),(36,1627.3),(41,1626),(46,1626),(50,1627),(54,1628.5),(59,1629.9)])]
CANTO=[(-.0525,-.0185),(.024,.059)]; IRIS=[(-.0380,1.6310),(.0433,1.6320)]; R_IRIS=.0074
# boca: a linha entre os lábios
LARGO=.0355; vinco=curva([(-33,1549.8),(-28,1549.8),(-24,1551),(-20,1552.6),(-16,1553.9),(-10,1554.6),(-4,1554.6),(3,1554.2),(10,1554.3),(16,1554.3),(22,1553.7),(27,1552.4),(30,1551),(34,1549.9),(38,1549.8)])
QUEIXO=np.array([.012,1.590]) # eixo da mandíbula, (y, z), na frente da orelha
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))

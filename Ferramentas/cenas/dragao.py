"""O dragão das cenas (Content/Dados/fera.bin), esculpido por conta a partir de dragões chineses antigos: a cabeça de perfil é a dos Nove Dragões de Chen Rong (1244) e o corpo, as patas e a crista são os da Parede dos Nove Dragões de Beihai.

    uv run --no-project --with numpy --with scikit-image python Ferramentas/cenas/dragao.py

As peças continuam as de Regras/Fera.cpp, cada uma no seu lugar: 0-32 os espinhos das costas, 33-36 o encaixe das patas, 37 a ponta da cauda, 38 o crânio, 39 o queixo, 40-57 os bigodes, 58-61 as coxas, 62-65 as canelas com a mão. O tubo do corpo é do jogo (DKCena.cpp).
Metros do dragão com esc = 1; x para o lado, y para cima, z para a frente.
Arquivo: [pontos, índices, 2] + lugar (3) + face (3) + (dobra, calor, volta, fileira) (4), tudo em float; depois peça + tipo * 256 e os índices, em uint32.
tipo: 0 couro, 1 chifre, dente e garra, 2 olho, 3 escama, 4 crina, 5 língua
"""
import os
import sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from skimage.measure import marching_cubes

RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
COURO, CHIFRE, OLHO, ESCAMA, CRINA, LINGUA = range(6)
sorte = np.random.default_rng(1244)
A = lambda *v: np.array(v, float)
pecas = []  # (pontos, faces, extra, triângulos, peça, tipo)


# ---------- escultura: distâncias que se fundem como argila ----------
def junta(a, b, k):
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


def tira(a, b, k):
    return -junta(-a, b, k)


def ovo(p, c, r, giro=None):
    q = p - A(*c)
    if giro is not None:
        q = q @ giro
    r = A(*r)
    k0 = np.linalg.norm(q / r, axis=-1)
    return k0 * (k0 - 1) / np.maximum(1e-6, np.linalg.norm(q / (r * r), axis=-1))


def cadeia(p, pontos, raios, k=0.03):
    """uma fileira de cones redondos"""
    d = None
    for (a, b), (r0, r1) in zip(zip(pontos, pontos[1:]), zip(raios, raios[1:])):
        a, b = A(*a), A(*b)
        ba = b - a
        h = np.clip(((p - a) @ ba) / (ba @ ba), 0, 1)
        e = np.linalg.norm(p - a - h[..., None] * ba, axis=-1) - (r0 + (r1 - r0) * h)
        d = e if d is None else junta(d, e, k)
    return d


def ruido(p, f, s=0.0):
    q = p * f + s
    return (np.sin(q[..., 0] * 1.7 + np.sin(q[..., 1] * 2.1)) * np.sin(q[..., 1] * 1.9 + np.sin(q[..., 2] * 1.3 + 1)) + np.sin(q[..., 2] * 2.3 + np.sin(q[..., 0] * 1.1 + 2)) * 0.6) / 1.6


def esculpe(conta, de, ate, passo, peca, tipo, quente=None, volta=None):
    eixos = [np.arange(a, b + passo, passo) for a, b in zip(de, ate)]
    g = np.stack(np.meshgrid(*eixos, indexing='ij'), -1)
    with ThreadPoolExecutor(6) as ex:
        v = np.concatenate(list(ex.map(conta, np.array_split(g, 6, 0))), 0)
    P, T, _, _ = marching_cubes(v.astype(np.float32), 0, spacing=(passo,) * 3)
    P = P + A(*de)
    e = passo * 0.6
    N = np.stack([conta(P + A(*d) * e) - conta(P - A(*d) * e) for d in np.eye(3)], -1)
    N /= np.maximum(1e-9, np.linalg.norm(N, axis=-1, keepdims=True))
    dobra = np.ones(len(P))  # quanto o ponto está no fundo de uma dobra: 0 escondido, 1 exposto
    for k in (0.02, 0.045, 0.09, 0.15):
        dobra -= np.clip(k - conta(P + N * k), 0, k) / k * 0.30
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    if (n * N[T[:, 0]]).sum() < 0:
        T = T[:, ::-1]
    poe(P, N, T, peca, tipo, np.clip(dobra, 0, 1), quente(P) if quente else 0, *(volta(P) if volta else (0, 0)))


def poe(P, N, T, peca, tipo, dobra=1.0, calor=0.0, volta=0.0, fila=0.0):
    ex = np.stack([np.broadcast_to(np.asarray(x, float), (len(P),)) for x in (dobra, calor, volta, fila)], -1)
    pecas.append((P, N, ex, np.asarray(T), peca, tipo))


# ---------- peças de lâmina: chifres, dentes, garras, crina ----------
def curva(pontos, n):
    p = np.asarray(pontos, float)
    p = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]])
    s = np.linspace(0, len(p) - 3 - 1e-9, n)
    i = s.astype(int)
    f = (s - i)[:, None]
    a, b, c, d = p[i], p[i + 1], p[i + 2], p[i + 3]
    return 0.5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f ** 2 + (3 * b - a - 3 * c + d) * f ** 3)


def varre(P, larg, grosso, peca, tipo, lado=None, m=10, dobra=None, calor=0.0, quina=False, fila=None):
    """passa uma seção pela curva P: larg para o lado, grosso para cima; quina: seção de folha, com nervura no meio"""
    P = np.asarray(P, float)
    n = len(P)
    D = np.gradient(P, axis=0)
    D /= np.linalg.norm(D, axis=1, keepdims=True)
    L = np.broadcast_to(A(*(lado if lado is not None else (0.31, 0.9, 0.2))), P.shape)
    L = L - D * (L * D).sum(1, keepdims=True)
    L = L / np.linalg.norm(L, axis=1, keepdims=True)
    C = np.cross(D, L)
    g = np.linspace(0, 2 * np.pi, m + 1)
    x, y = np.cos(g), np.sin(g)
    if quina:
        y = np.sign(y) * (1 - np.abs(x)) ** 1.15
    larg, grosso = np.broadcast_to(larg, n), np.broadcast_to(grosso, n)
    V = P[:, None] + L[:, None] * (larg[:, None] * x)[..., None] + C[:, None] * (grosso[:, None] * y)[..., None]
    k = m + 1
    i, j = np.meshgrid(np.arange(n - 1), np.arange(m), indexing='ij')
    a = (i * k + j).ravel()
    T = np.vstack([np.stack([a, a + 1, a + k], 1), np.stack([a + 1, a + k + 1, a + k], 1)])
    du, dv = np.gradient(V, axis=0), np.roll(V[:, :-1], -1, 1) - np.roll(V[:, :-1], 1, 1)
    dv = np.concatenate([dv, dv[:, :1]], 1)
    N = np.cross(dv, du)
    N /= np.maximum(1e-9, np.linalg.norm(N, axis=-1, keepdims=True))
    fora = V - P[:, None]
    N *= -1 if (N * fora).sum() < 0 else 1
    V, N = V.reshape(-1, 3), N.reshape(-1, 3)
    nt = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    if (nt * N[T[:, 0]]).sum() < 0:
        T = T[:, ::-1]
    s = np.linspace(0, 1, n)
    db = np.clip(0.3 + s * 2.2, 0, 1) if dobra is None else dobra
    poe(V, N, T, peca, tipo, np.repeat(np.broadcast_to(db, n), k), np.repeat(np.broadcast_to(calor, n), k), np.tile(np.abs(np.linspace(-1, 1, k)), n), np.repeat(s if fila is None else fila, k))


def espelha(p, l):
    p = np.array(p, float)
    p[..., 0] *= l
    return p


def mecha(base, vai, comp, larg, peca, lado, onda=0.12, sobe=0.0, fase=0.0, n=16, tipo=CRINA):
    """uma mecha chata em S, larga perto da raiz e em ponta no fim, como a crina dos dragões pintados"""
    base, vai, lado = A(*base), A(*vai), A(*lado)
    vai /= np.linalg.norm(vai)
    lado = lado - vai * (lado @ vai)
    lado /= np.linalg.norm(lado)
    s = np.linspace(0, 1, n)[:, None]
    P = base + vai * comp * s + lado * comp * onda * np.sin(s * 5.2 + fase) * s ** 0.7 + A(0, 1, 0) * comp * sobe * s ** 2
    w = larg * np.minimum(1, 0.45 + s[:, 0] * 3.2) * (1 - s[:, 0] ** 1.7) + 0.0015
    varre(P, w, w * 0.34, peca, tipo, lado, 6, np.clip(0.2 + s[:, 0] * 1.5, 0, 1), np.clip(s[:, 0] - 0.1, 0, 1), True)


# ---------- a cabeça ----------
def cranio(p):
    x = np.abs(p[..., 0])
    q = np.stack([x, p[..., 1], p[..., 2]], -1)
    z, y = q[..., 2], q[..., 1]
    d = ovo(q, (0, .13, .17), (.235, .215, .30))
    d = junta(d, cadeia(q, [(0, .04, .1), (0, .0, -.12), (0, -.01, -.38)], [.235, .25, .235]), .10)
    d = junta(d, ovo(q, (0, .315, .27), (.095, .075, .15)), .07)  # o calombo da testa
    d = junta(d, cadeia(q, [(0, .125, .46), (0, .075, .70), (0, .085, .90)], [.155, .118, .10]), .06)  # o focinho, côncavo em cima
    d = junta(d, cadeia(q, [(.05, .03, .50), (.055, -.005, .72), (.045, .01, .90)], [.12, .09, .075]), .05)
    d = junta(d, ovo(q, (0, .150, .965), (.135, .088, .095)), .045)  # o nariz, mais alto que o focinho
    d = junta(d, cadeia(q, [(0, .185, .92), (0, .222, .985), (0, .238, .965)], [.060, .036, .016]), .04)  # e virado para cima
    d = junta(d, ovo(q, (.100, .150, .975), (.062, .064, .078)), .025)  # as asas do nariz
    d = tira(d, ovo(q, (.118, .150, 1.040), (.030, .034, .050)), .014)
    d = junta(d, cadeia(q, [(.150, .185, .955), (.168, .145, .895), (.140, .095, .855)], [.016, .020, .010]), .016)
    for i, zz in enumerate((.60, .665, .73, .79)):  # as rugas do focinho
        d = junta(d, cadeia(q, [(0, .205 - .018 * i, zz + .02), (.075, .185 - .018 * i, zz + .012), (.128, .118 - .014 * i, zz - .03)], [.017, .021, .008]), .022)
    d = junta(d, cadeia(q, [(.0, -.030, 1.015), (.070, -.022, .985), (.112, -.055, .88), (.122, -.030, .76), (.150, -.070, .64), (.178, -.060, .52), (.215, -.115, .41)], [.036, .040, .036, .034, .036, .034, .040]), .03)  # o lábio, ondulado
    d = junta(d, cadeia(q, [(.125, .055, .70), (.190, .062, .56), (.240, .050, .42), (.265, .045, .28)], [.022, .040, .048, .040]), .035)  # a maçã do rosto
    d = junta(d, ovo(q, (.185, -.035, .235), (.125, .155, .165)), .05)  # a bochecha, o ponto mais largo
    d = junta(d, cadeia(q, [(.17, -.16, .36), (.235, -.10, .20), (.235, .02, .04)], [.03, .045, .04]), .04)
    d = tira(d, ovo(q, (.205, .172, .505), (.062, .058, .085)), .025)  # a órbita
    d = junta(d, cadeia(q, [(.105, .165, .625), (.165, .118, .588), (.222, .112, .515), (.245, .142, .430)], [.012, .021, .022, .016]), .018)
    d = junta(d, cadeia(q, [(.045, .190, .655), (.120, .238, .610), (.200, .246, .530), (.262, .212, .410), (.285, .150, .300)], [.034, .046, .044, .036, .018]), .025)  # a sobrancelha: um degrau
    d = junta(d, cadeia(q, [(.112, .200, .612), (.172, .222, .582), (.232, .206, .500), (.254, .165, .420)], [.012, .022, .022, .014]), .014)  # a pálpebra pesada
    d = junta(d, cadeia(q, [(.0, .225, .58), (.05, .275, .50), (.13, .315, .40), (.19, .30, .25)], [.022, .034, .032, .02]), .03)
    for i in range(3):  # dobras atrás do canto da boca
        d = junta(d, cadeia(q, [(.262 + .006 * i, .03 - .02 * i, .33 - .075 * i), (.292, -.045, .285 - .075 * i), (.250, -.135 + .01 * i, .285 - .07 * i)], [.010, .020, .009]), .02)
    ceu = np.maximum(ovo(q, (0, -.115, .60), (.112, .098, .44)), -(z - .16))  # o céu da boca
    d = tira(d, ceu, .02)
    d = tira(d, np.maximum(np.maximum(y + .085, -(z - .455)), x - .4), .03)  # abaixo do lábio não há nada: é o queixo que mora ali
    for i in range(5):  # cristas do palato
        d = junta(d, cadeia(q, [(0, -.028, .52 + .08 * i), (.07, -.045, .505 + .08 * i)], [.010, .008]), .012)
    return d + .0032 * ruido(q, 31) + .0016 * ruido(q, 71, 3) * np.clip(1 - z, 0, 1)


def queixo(p):  # em relação à dobradiça
    x = np.abs(p[..., 0])
    q = np.stack([x, p[..., 1], p[..., 2]], -1)
    d = cadeia(q, [(.185, .01, .02), (.172, -.050, .20), (.140, -.060, .42), (.100, -.048, .62), (.052, -.018, .78)], [.070, .072, .056, .050, .050])
    d = junta(d, ovo(q, (0, -.075, .43), (.135, .050, .40)), .05)
    d = junta(d, ovo(q, (0, -.030, .800), (.078, .058, .070)), .04)
    d = junta(d, ovo(q, (0, -.100, .765), (.045, .045, .055)), .035)
    d = junta(d, cadeia(q, [(.165, .000, .26), (.140, .012, .42), (.112, -.004, .56), (.074, .026, .72), (.0, .038, .815)], [.020, .024, .021, .024, .025]), .02)  # o lábio de baixo
    d = tira(d, ovo(q, (0, .025, .42), (.105, .062, .37)), .02)
    for i in range(4):
        d = junta(d, cadeia(q, [(0, -.128, .24 + .11 * i), (.08, -.112, .225 + .11 * i), (.14, -.075, .19 + .11 * i)], [.012, .013, .006]), .02)
    return d + .003 * ruido(q, 33, 5)


def cabeca():
    fundo = lambda P: np.clip((.62 - P[:, 2]) / .4, 0, 1) * (np.abs(P[:, 0]) < .125) * np.clip((-.0 - P[:, 1]) / .05, 0, 1) * (P[:, 2] > .12) + .5 * (np.linalg.norm((np.abs(P) - A(.118, .150, 1.035)) / A(.034, .036, .05), axis=1) < 1)
    esculpe(cranio, (-.36, -.32, -.44), (.36, .42, 1.09), .0135, 38, COURO, fundo)
    esculpe(queixo, (-.30, -.20, -.08), (.30, .12, .92), .0140, 39, COURO, lambda P: np.clip((.40 - P[:, 2]) / .4, 0, 1) * (np.abs(P[:, 0]) < .10) * (P[:, 1] > -.055))
    for l in (1, -1):
        # olho
        u, v = np.meshgrid(np.linspace(0, np.pi, 15), np.linspace(0, 2 * np.pi, 25), indexing='ij')
        n = np.stack([np.sin(u) * np.cos(v), np.cos(u), np.sin(u) * np.sin(v)], -1).reshape(-1, 3)
        i, j = np.meshgrid(np.arange(14), np.arange(24), indexing='ij')
        a = (i * 25 + j).ravel()
        T = np.vstack([np.stack([a, a + 1, a + 25], 1), np.stack([a + 1, a + 26, a + 25], 1)])
        olha = A(.80 * l, .10, .60)
        olha /= np.linalg.norm(olha)
        poe(A(.180 * l, .172, .507) + n * .064, n, T, 38, OLHO, 1, 0, np.arccos(np.clip(n @ olha, -1, 1)) / np.pi, 0)
        # galhada: sai de trás da testa e corre para trás
        E = lambda pts: espelha(pts, l)
        torto = 1 + .06 * l
        c = curva(E([(.115, .285, .13), (.165, .400, -.02), (.215, .475, -.24), (.255, .590, -.50), (.330, .780 * torto, -.72), (.350, .960 * torto, -.80)]), 40)
        s = np.linspace(0, 1, 40)
        no = 1 + .10 * np.sin(s * 75) * (1 - s) + .35 * np.exp(-(s / .05) ** 2)
        varre(c, (.056 * (1 - s) ** .75 + .004) * no, (.050 * (1 - s) ** .75 + .004) * no, 38, CHIFRE, m=12)
        for onde, pts, r in ((13, [(.33, .56, -.27), (.430, .69, -.36), (.460, .83, -.48)], .030), (24, [(.300, .575, -.62), (.345, .60, -.80), (.38, .69, -.95)], .021)):
            b = c[onde]
            s2 = np.linspace(0, 1, 20)
            varre(curva(np.vstack([b, E(pts)]), 20), r * (1 - s2) ** .8 + .003, r * .9 * (1 - s2) ** .8 + .003, 38, CHIFRE, m=9)
        # orelha de boi
        s = np.linspace(0, 1, 16)
        w = .062 * np.sin(np.pi * np.clip(s * .86 + .12, 0, 1)) ** .8 + .002
        varre(curva(E([(.235, .185, .10), (.335, .235, .02), (.430, .245, -.10), (.505, .215, -.22)]), 16), w, w * .30, 38, COURO, E((0, 1, .25)), 10, np.clip(.35 + s, 0, 1), quina=True)
        # dentes de cima: presa na frente, outra atrás, e os miúdos desiguais entre elas
        def dente(peca, x, y, z, comp, r, cima, tomba=0.0):
            s = np.linspace(0, 1, 9)
            sinal = 1 if cima else -1
            varre(curva(E([(x, y, z), (x + .012, y + sinal * comp * .55, z + .012 + tomba * .5), (x + .004, y + sinal * comp, z - .018 + tomba)]), 9), r * (1 - s) ** .7 + .0015, r * .85 * (1 - s) ** .7 + .0015, peca, CHIFRE, m=7, dobra=np.clip(.25 + s * 2, 0, 1))
        dente(38, .080, -.030, .950, .150, .024, False, -.02)
        dente(38, .150, -.075, .600, .120, .021, False, -.02)
        for z in (1.00, .885, .840, .795, .750, .705, .655, .545, .505):
            dente(38, .038 if z > .98 else np.interp(z, (.5, .65, .9), (.165, .135, .098)), -.040, z, sorte.uniform(.035, .062), sorte.uniform(.012, .016), False)
        dente(39, .062, .030, .745, .135, .023, True, -.01)
        dente(39, .150, .005, .330, .085, .019, True)
        for z in (.805, .68, .63, .585, .54, .49, .44, .39, .285, .24):
            dente(39, .030 if z > .8 else np.interp(z, (.2, .5, .7), (.165, .118, .078)), .012, z, sorte.uniform(.032, .058), sorte.uniform(.011, .015), True)
        # sobrancelhas de fogo
        for i in range(6):
            u = i / 5
            mecha(E((.09 + .185 * u, .262 - .05 * u * u, .60 - .24 * u)), E((.35 + .45 * u, .95 - .35 * u, -.35 - .55 * u)), sorte.uniform(.17, .27), .030, 38, E((.3, -.2, 1)), .10, .05, sorte.uniform(-.6, .6) + (0 if l > 0 else .7), 12)
        # a crina: três camadas, da nuca ao canto do queixo, tudo levado para trás
        for camada, (quantas, comp, larg, recua) in enumerate(((10, .62, .060, -.02), (9, .88, .068, -.13), (8, 1.10, .074, -.26))):
            for i in range(quantas):
                u = (i + .5) / quantas + sorte.uniform(-.03, .03)
                g = np.interp(u, (0, 1), (1.45, -1.15))  # do alto da nuca até embaixo da bochecha
                b = A(.235 * np.cos(g), .035 + .235 * np.sin(g), recua + .05 * (u > .6))
                vai = A(.42 * np.cos(g), .46 * np.sin(g) + .10, -1)
                mecha(E(b * A(1.02, 1.02, 1)), E(vai), comp * sorte.uniform(.72, 1.2) * (1 - .25 * abs(u - .45)), larg * sorte.uniform(.8, 1.15), 38, E((-np.sin(g), np.cos(g), .1)), sorte.uniform(.08, .15), sorte.uniform(-.02, .12), sorte.uniform(-1, 1), 18)
        for i in range(6):  # os fios curtos na linha do queixo
            u = i / 5
            mecha(E((.205 - .10 * u, -.05 - .05 * u, .10 + .50 * u)), E((.55 - .3 * u, -.8, -.75)), sorte.uniform(.15, .24), .022, 39, E((.4, .1, 1)), .10, .04, sorte.uniform(-1, 1), 10)
    for i in range(7):  # a barba
        x = (i - 3) / 3
        mecha((.055 * x, -.105 + .02 * abs(x), .765 - .05 * abs(x)), (.28 * x, -1, -.45 - .2 * sorte.random()), sorte.uniform(.26, .42) * (1 - .3 * abs(x)), .026, 39, (1, .1, .3), .13, .0, sorte.uniform(-1, 1), 14)
    s = np.linspace(0, 1, 26)  # a língua, em S e com a ponta para cima
    varre(curva([(0, -.035, .10), (0, .005, .30), (0, .050, .50), (0, .035, .68), (.02, .040, .82), (.045, .110, .93)], 26), .066 * (1 - s ** 3.0) ** .8 + .003, .020 * (1 - s ** 3) ** .7 + .003, 39, LINGUA, (1, 0, 0), 12, np.clip(.4 + s, 0, 1), np.clip(1 - s * 1.6, 0, 1))


def bigodes():
    s = np.linspace(0, 1, 5)
    for l, de in ((1, 40), (-1, 49)):
        for i in range(9):
            r = .019 * (1 - (i + s) / 9.0) ** .7 + .0035
            c = np.stack([0 * s, 0 * s, .34 * s], 1)
            varre(c, r, r, de + i, CRINA, (0, 1, 0), 8, 1.0, (i + s) / 9.0 * .9, fila=(i + s) / 9.0)


# ---------- as costas ----------
def dorso():
    for i in range(33):
        k = (.5 + i * .36) / 13
        alto = np.interp(k, (0, .1, .4, .7, 1), (.24, .33, .40, .32, .20)) * sorte.uniform(.78, 1.25)
        r = grossura(k)
        for j in range(2):  # duas labaredas por osso, para a crista não ter passo certo
            z = .09 - .18 * j + sorte.uniform(-.03, .03)
            h = alto * (1 if j == 0 else sorte.uniform(.55, .85))
            s = np.linspace(0, 1, 13)
            c = curva([(0, r * 1.02, z + .10), (0, r * 1.05 + h * .42, z - .02), (0, r * 1.05 + h * .75, z - .17), (0, r * 1.05 + h * (.92 + .16 * sorte.random()), z - .20 - h * .55)], 13)
            w = (.125 + .05 * h) * (1 - s ** 1.25) + .002
            varre(c, w, .034 * (1 - s) ** .8 + .002, i, CRINA, (0, .25, 1), 8, np.clip(.15 + s * 1.7, 0, 1), np.clip(s * 1.1 - .15, 0, 1), True)


def grossura(k):
    return float(np.interp(k, *PERFIL))


PERFIL = ((0, .06, .13, .20, .28, .40, .50, .56, .66, .78, .88, .97, 1), (.245, .25, .29, .355, .345, .38, .365, .37, .285, .20, .135, .07, .05))  # o mesmo de Fera::grossura


def cauda():
    for i in range(11):  # a ponta: uma folha de fogo
        g = (i - 5) / 5
        mecha((0, .02 * g, .10 - .05 * abs(g)), (.18 * np.sin(i * 2.4), .75 * g, -1), (1.45 - .75 * abs(g)) * sorte.uniform(.85, 1.1), .075 - .02 * abs(g), 37, (.15, 1, .75 * g), .11, .05 * g, sorte.uniform(-.8, .8), 20)


# ---------- as patas ----------
JOELHO, PUNHO = A(.36, -.44, -.20), A(.0, -.46, .16)


def coxa(p):
    d = cadeia(p, [(.0, .02, .02), (.17, -.16, -.03), tuple(JOELHO)], [.215, .185, .105], .06)
    d = junta(d, ovo(p, (.20, -.13, .05), (.14, .17, .13)), .06)
    return d + .002 * ruido(p, 25)


def canela(p):
    d = cadeia(p, [(0, 0, 0), (.0, -.16, .03), tuple(PUNHO)], [.108, .112, .068], .05)
    d = junta(d, ovo(p, (0, -.10, -.045), (.085, .14, .075)), .04)
    d = junta(d, cadeia(p, [tuple(PUNHO), (0, -.525, .26)], [.070, .088]), .04)  # a palma
    for g, c in DEDOS:
        a, b, e = dedo(g, c)
        d = junta(d, cadeia(p, [a, b, e], [.050, .046, .036], .012), .022)
        for q in (b, e):
            d = junta(d, ovo(p, q + A(0, .016, 0), (.050, .044, .050)), .016)  # os nós
    for i in range(3):
        d = junta(d, cadeia(p, [(-.06, -.36 - .05 * i, .16 + .03 * i), (0, -.35 - .05 * i, .20 + .03 * i), (.06, -.36 - .05 * i, .16 + .03 * i)], [.006, .014, .006]), .015)
    return d + .0025 * ruido(p, 37)


DEDOS = ((-.95, 1.0), (-.33, 1.15), (.28, 1.18), (.88, 1.02), (2.95, .80))


def dedo(g, c):
    d = A(np.sin(g), 0, np.cos(g))
    a = A(0, -.525, .235) + d * .05
    return a, a + d * .135 * c + A(0, .055, 0), a + d * .245 * c + A(0, -.015, 0)


def enrola(eixo, r):
    """a volta em torno da perna e a fileira de escamas, para o desenho seguir o membro"""
    e = [A(*q) for q in eixo]
    def conta(P):
        ba = e[1] - e[0]
        t = (P - e[0]) @ ba / (ba @ ba)
        q = P - e[0] - t[:, None] * ba
        u = np.cross(ba, A(0, 0, 1))
        u /= np.linalg.norm(u)
        w = np.cross(ba, u)
        w /= np.linalg.norm(w)
        return np.arctan2(q @ w, q @ u) / np.pi, t * np.linalg.norm(ba) / r
    return conta


def patas():
    for i in range(4):
        l = 1 if i % 2 == 0 else -1
        n0 = len(pecas)
        esculpe(coxa, (-.26, -.60, -.36), (.52, .28, .28), .024, 58 + i, ESCAMA, volta=enrola(((0, .02, .02), JOELHO), .22))
        esculpe(canela, (-.34, -.68, -.20), (.34, .14, .66), .0195, 62 + i, COURO, volta=enrola(((0, 0, 0), PUNHO), .13))
        for g, c in DEDOS:  # as garras, em gancho
            _, b, e = dedo(g, c)
            d = A(np.sin(g), 0, np.cos(g))
            s = np.linspace(0, 1, 14)
            varre(curva([e - d * .02, e + d * .075 + A(0, .030, 0), e + d * .150 + A(0, -.010, 0), e + d * .175 + A(0, -.095, 0)], 14), .034 * (1 - s) ** .7 + .002, .036 * (1 - s) ** .7 + .002, 62 + i, CHIFRE, m=9)
        for j in range(5):  # o tufo do cotovelo
            u = (j - 2) / 2
            mecha((.05 * u, -.02 - .03 * abs(u), -.06), (.35 * u, .30 + .15 * sorte.random(), -1), sorte.uniform(.32, .52), .040, 62 + i, (1, .3, .2), .12, .08, sorte.uniform(-1, 1), 13)
        for j in range(4):  # e as fitas de fogo do ombro
            mecha((.10, .06 - .05 * j, -.10 + .05 * j), (.25 + .1 * j, .55 - .2 * j, -1), sorte.uniform(.5, .85), .048, 58 + i, (.2, 1, .4), .14, .05, sorte.uniform(-1, 1), 16)
        if l < 0:  # a outra é o espelho
            for k in range(n0, len(pecas)):
                P, N, ex, T, a, b = pecas[k]
                pecas[k] = (P * A(-1, 1, 1), N * A(-1, 1, 1), ex, T[:, ::-1], a, b)


def grava(onde):
    cabeca(), bigodes(), dorso(), cauda(), patas()
    P, N, X = (np.vstack([p[i] for p in pecas]).astype(np.float32) for i in range(3))
    G = np.concatenate([np.full(len(p[0]), p[4] + p[5] * 256, np.uint32) for p in pecas])
    de = np.cumsum([0] + [len(p[0]) for p in pecas])
    T = np.vstack([p[3] + d for p, d in zip(pecas, de)]).astype(np.uint32)
    assert np.isfinite(P).all() and np.isfinite(N).all() and np.isfinite(X).all()
    with open(onde, 'wb') as f:
        f.write(np.array([len(P), T.size, 2], np.uint32).tobytes() + P.tobytes() + N.tobytes() + X.tobytes() + G.tobytes() + T.tobytes())
    print(f'{len(P)} pontos, {len(T)} triângulos em {onde}')


if __name__ == '__main__':
    grava(sys.argv[1] if len(sys.argv) > 1 else os.path.join(RAIZ, 'Content', 'Dados', 'fera.bin'))

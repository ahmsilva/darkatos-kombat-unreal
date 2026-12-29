# o cabelo do Boris em cachos abertos. Quem chama é 13_rosto.py, com o modelo parado: metros, X para a esquerda dele, Y para trás, Z para cima.
# O cabelo esculpido do modelo fica: é ele que dá a silhueta, as têmporas, a nuca e a linha do cabelo. Encolhe uns milímetros e, por cima, vão cachos largos de fitas que giram em volta de um eixo, como uma fita de presente.
# LINHA é a linha da testa: nenhum cacho desce dela, e a franja esculpida que passava dali é alisada e vira testa. Para subir ou descer a testa, mude só LINHA (14_pele.py usa a mesma para pintar a pele).
# Os fios de cada fita são desenhados por Ferramentas/materiais/cabelo.hlsl, a partir de U0 (de lado a lado, da raiz à ponta) e U1 (sorteio, quanto está por cima das outras: 0 fundo, 1 fora).
import numpy as np
X0 = -.0045
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
un = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)

def alisa(P, I, quem, vezes):
    """tira os gomos: cada ponto vai para a média dos vizinhos; quem não é cabelo segura a beira"""
    _, g = np.unique(np.round(P * 2e5), axis=0, return_inverse=True); g = g.ravel(); n = g.max() + 1; c = np.bincount(g)[:, None]; X = np.zeros((n, 3)); np.add.at(X, g, P); X /= c; sel = np.zeros(n, bool); sel[g[quem]] = True
    T = g[I]; E = np.unique(np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1), axis=0); E = E[E[:, 0] != E[:, 1]]; E = E[sel[E].any(1)]; gr = np.bincount(E.ravel(), minlength=n)[:, None]
    for k in range(vezes):
        s = np.zeros((n, 3)); np.add.at(s, E[:, 0], X[E[:, 1]]); np.add.at(s, E[:, 1], X[E[:, 0]]); X = np.where(sel[:, None], X + (s / np.maximum(gr, 1) - X) * .6, X)
    f = np.cross(X[T[:, 1]] - X[T[:, 0]], X[T[:, 2]] - X[T[:, 0]]); N = np.zeros((n, 3)); [np.add.at(N, T[:, k], f) for k in range(3)]; return X[g], un(N)[g]

class Casco:
    """a superfície lisa por onde as mechas correm"""
    def __init__(s, P, N): s.P, s.N = P, N
    def acha(s, q):
        pos = np.empty_like(q); nor = np.empty_like(q)
        for a in range(0, len(q), 400):
            b = q[a:a + 400]; d = ((b[:, None] - s.P[None]) ** 2).sum(2); k = np.argpartition(d, 8, 1)[:, :8]; dd = np.take_along_axis(d, k, 1); w = 1 / (dd + 4e-6); w /= w.sum(1)[:, None]; nor[a:a + 400] = un((s.N[k] * w[..., None]).sum(1)); m = (s.P[k] * w[..., None]).sum(1); pos[a:a + 400] = b - nor[a:a + 400] * ((b - m) * nor[a:a + 400]).sum(1)[:, None]
        return pos, nor

def LINHA(x):
    """altura da linha da testa em cada x: no modelo original ela fica em 1,722 no meio; aqui, 6 mm acima, caindo em arco para as têmporas"""
    a = np.abs(x - X0); return 1.7280 - 2.6 * a ** 2 - .030 * ss(.046, .070, a)

def rumo(p, n):
    """para onde o cacho corre: no topo, da coroa para fora e para a frente; nos lados e atrás, para baixo"""
    dx = p[:, :1] - X0; t = ss(1.700, 1.750, p[:, 2:3]); cima = np.concatenate([dx * 9, np.where(p[:, 1:2] < .02, -.8, .8), np.full_like(dx, -.2)], 1); baixo = np.concatenate([dx * 2, p[:, 1:2] * 2, np.full_like(dx, -1.)], 1)
    d = un(cima) * t + un(baixo) * (1 - t); return un(d - n * (d * n).sum(1)[:, None])

def beira(P, sim, nao):
    """distância de cada ponto de cabelo até a pele mais próxima"""
    r = np.zeros(len(P)); i = np.where(sim)[0]; Q = P[nao]
    for a in range(0, len(i), 500): r[i[a:a + 500]] = np.sqrt(((P[i[a:a + 500], None] - Q[None]) ** 2).sum(2).min(1))
    return r

def faz(P, I, claro, rng):
    """P e I: a pele inteira; claro: a luz da foto em cada ponto. Devolve o fundo, quem é cabelo, quem mudou de lugar e as fitas"""
    _, g = np.unique(np.round(P * 2e5), axis=0, return_inverse=True); g = g.ravel(); m = np.full(g.max() + 1, 9.); np.minimum.at(m, g, claro); claro = m[g] # cópias do mesmo ponto andam juntas, senão a pele abre uma fresta
    ax = np.abs(P[:, 0] - X0); lin = LINHA(P[:, 0]); frente = (P[:, 1] < -.040) & (ax < .068)
    rosto = (P[:, 1] < -.048) & (P[:, 2] < 1.690); orelha = (P[:, 1] > -.028) & (P[:, 1] < .034) & ((P[:, 2] < 1.655) | ((P[:, 2] < 1.672) & (ax > .070)))
    bochecha = (P[:, 1] <= -.012) & (P[:, 2] < 1.640 - 1.50 * (P[:, 1] + .025)); fora_dele = rosto | orelha | bochecha | (P[:, 2] < 1.593) | (frente & (P[:, 2] < lin))
    cab = (claro < .28) & ~fora_dele
    for _ in range(3): t = cab[I].sum(1) >= 2; v = np.zeros_like(cab); v[I[t]] = True; cab |= v & ~fora_dele
    m = np.zeros(g.max() + 1, bool); np.logical_or.at(m, g, cab); cab = m[g]
    cab |= (P[:, 2] > 1.740) & (ax < .11) & ~fora_dele
    # a franja esculpida que passava da linha vira testa lisa
    testa = frente & (P[:, 2] > 1.700) & (P[:, 2] < lin + .030) & ~cab; sem, _ = alisa(P, I, testa, 160)
    MEIO = np.array([X0, .012, 1.682]); perto = (P[:, 2] > 1.57) & (P[:, 2] < 1.80) & (np.abs(P[:, 1]) < .16) & (ax < .13); dist = beira(sem, cab, perto & ~cab); firme = ss(0, .018, dist)
    macio, _ = alisa(sem, I, cab, 2); fundo = np.where(cab[:, None], macio - un(macio - MEIO) * (.0050 * firme)[:, None], sem)
    # a franja esculpida é de pedaços soltos da malha: recolhe até o crânio, que é um ovo do tamanho da testa medida em cada x, para os cachos novos ficarem na frente
    OVO, RAIO = np.array([X0, .013, 1.686]), np.array([.082, .100, .094]); r_ = lambda q: np.linalg.norm((q - OVO) / RAIO, axis=1); limpa = (claro > .50) & (P[:, 1] < -.070) & (P[:, 2] > 1.690) & (P[:, 2] < 1.708) & (ax < .056)
    ovo = np.polynomial.Polynomial.fit(ax[limpa], r_(P[limpa]), 2, domain=[0, .056]); print('LOG crânio na testa', ovo(np.array([0, .03, .056])).round(3), 'sobra', (r_(P[limpa]) - ovo(ax[limpa])).std().round(4))
    cabe_ = ovo(np.minimum(ax, .056)) - np.where(cab, .010, np.where(claro < .45, .022, 0)); passa = np.minimum(1, cabe_ / np.maximum(r_(fundo), .3)); peso = (cab | testa | (frente & (P[:, 2] > lin))) * ss(-.040, -.055, P[:, 1]) * (1 - ss(.026, .046, P[:, 2] - lin)) * (1 - ss(.056, .068, ax)); fundo = OVO + (fundo - OVO) * (1 + (passa - 1) * peso)[:, None]
    # por onde os cachos correm: o mesmo volume, sem os gomos
    liso, N = alisa(fundo, I, cab, 40); de_fora = un(liso - MEIO); vale = cab & ((N * de_fora).sum(1) > .30); casco = Casco(liso[vale], N[vale])
    T = I[cab[I].all(1)]; f = np.cross(liso[T[:, 1]] - liso[T[:, 0]], liso[T[:, 2]] - liso[T[:, 0]]); area = np.linalg.norm(f, axis=1) / 2; c = liso[T].mean(1); fora = (un(f) * un(c - MEIO)).sum(1) > .30; T, area, c = T[fora], area[fora], c[fora]; dc = dist[T].mean(1)
    print('LOG cabelo Boris: pontos', int(cab.sum()), 'testa', int(testa.sum()), 'área cm2', round(area.sum() * 1e4), 'de', c.min(0).round(3), 'a', c.max(0).round(3))

    def semeia(n, peso):
        w = np.maximum(area * peso(c, dc), 0.) + 1e-15; q = rng.choice(len(T), n, p=w / w.sum()); u = rng.random((n, 2)); u = np.where((u.sum(1) > 1)[:, None], 1 - u, u); w = np.c_[1 - u.sum(1), u]
        return np.einsum('ni,nij->nj', w, liso[T[q]]), np.einsum('ni,ni->n', w, dist[T[q]])

    def espalha(n, peso, raio):
        """como semeia, mas sem dois cachos nascendo colados: raio(dist) é o espaço de cada um"""
        p, d = semeia(n * 12, peso); r = raio(d); fica = []
        for i in range(len(p)):
            if len(fica) >= n: break
            if not fica or (((p[fica] - p[i]) ** 2).sum(1) > (r[i]) ** 2).all(): fica.append(i)
        return p[fica], d[fica]

    saida = []
    def guarda(E, larg, lado, normal, fora_, sorte, arco):
        """fita com um vinco no meio, para o brilho rolar: E eixo (n, passos, 3), larg (n, passos)"""
        n, m = E.shape[:2]; k = np.linspace(0, 1, m); w = larg[..., None] / 2; v = np.stack([E - lado * w, E + normal * w * arco, E + lado * w], 2).reshape(n, -1, 3); nv = np.stack([un(normal - lado * .55), normal, un(normal + lado * .55)], 2).reshape(n, -1, 3)
        i = (np.arange(m - 1)[:, None] * 3 + np.arange(2)).ravel(); ff = np.concatenate([np.stack([i, i + 1, i + 4], 1), np.stack([i, i + 4, i + 3], 1)]); tri = (ff[None] + np.arange(n)[:, None, None] * m * 3).reshape(-1, 3)
        u0 = np.stack([np.tile([0., .5, 1.], (n, m, 1)), np.tile(k[None, :, None], (n, 1, 3))], -1).reshape(-1, 2); u1 = np.stack([np.repeat(sorte, m * 3), np.repeat(np.clip(fora_, 0, 1).ravel(), 3)], 1); saida.append((v.reshape(-1, 3), tri, u0, u1, nv.reshape(-1, 3), np.repeat(E[:, 0], m * 3, 0)))

    def cabe(E):
        """nenhum cacho desce da linha da testa nem entra no rosto e na orelha"""
        x, y, z = E[..., 0], E[..., 1], E[..., 2]; a = np.abs(x - X0); ruim = (y < -.040) & (a < .068) & (z < LINHA(x) - .001); ruim |= (y < -.020) & (z < 1.700) & (y < -.052 + .75 * (1.700 - z)); ruim |= (y > -.032) & (y < .036) & (z < 1.665); ruim |= z < 1.600
        return ~ruim.any(1)

    def cachos(n, peso, raio, espaco, volta, anda, passos, fitas, larg, alto, onde=None):
        """cada cacho gira em volta de um eixo deitado na cabeça e um pouco levantado; as fitas dele giram juntas"""
        r, d = espalha(n, peso, espaco) if onde is None else (onde, np.full(len(onde), .02)); n = len(r); p, nn = casco.acha(r) if onde is None else (r, un((r - OVO) / RAIO ** 2)); R = raio(d) * rng.uniform(.80, 1.20, n); k = np.linspace(0, 1, passos)
        dr = un(rumo(p, nn) + rng.normal(0, .48, (n, 3))); dr = un(dr - nn * (dr * nn).sum(1)[:, None]); tomba = rng.uniform(.05, .75, n)[:, None]; eixo = un(dr + nn * tomba); a1 = un(nn - eixo * (nn * eixo).sum(1)[:, None]); a2 = np.cross(eixo, a1)
        gira = rng.choice([-1., 1.], n); vt = rng.uniform(*volta, n); f0 = rng.uniform(2.2, 4.1, n); compr = R * rng.uniform(*anda, n) * vt; sobe = R * alto; ok = np.ones(n, bool); feitas = []
        for j in range(fitas):
            fase = f0 + (j * .55 + rng.normal(0, .12, n)) * (j > 0); a = fase[:, None] + 2 * np.pi * (vt * rng.uniform(.93, 1.05, n))[:, None] * k[None]; rr = R[:, None] * (1 - .16 * j) * (.72 + .28 * ss(0, .25, k) - .22 * ss(.7, 1, k))[None]
            meio = p[:, None] + nn[:, None] * sobe[:, None, None] + eixo[:, None] * (compr[:, None] * (k[None] - .35) + (j * .30 * larg * R)[:, None])[..., None]; meio -= nn[:, None] * (120 * ((meio - p[:, None]) ** 2).sum(2) * .045)[..., None]
            sai = a1[:, None] * np.cos(a)[..., None] + a2[:, None] * (np.sin(a) * gira[:, None])[..., None]; E = meio + sai * rr[..., None]; ok &= cabe(E); tg = un(np.gradient(E, axis=1)); la = un(np.cross(tg, sai)); no_ = un(np.cross(la, tg)); no_ *= np.sign((no_ * sai).sum(2))[..., None]
            alt = ((E - p[:, None]) * nn[:, None]).sum(2) / (R[:, None] * (1 + alto)); feitas.append((E, (R * larg)[:, None] * (.62 + .38 * ss(0, .2, k) - .62 * ss(.72, 1, k))[None] * np.ones((n, 1)), la, un(no_ * .75 + nn[:, None] * .45), .16 + .84 * ss(-.25, .95, alt)))
        for E, w, la, no_, al in feitas: guarda(E[ok], w[ok], la[ok], no_[ok], al[ok], rng.random(int(ok.sum())), .35)
        print('LOG cachos', int(ok.sum()), 'de', n)

    # 1. os cachos grandes, abertos, no topo, na coroa, dos lados e atrás
    cachos(290, lambda q, d: ss(.006, .016, d), lambda d: .0060 + .0032 * ss(.006, .030, d), lambda d: .0090 + .0040 * ss(.006, .030, d), (1.10, 1.70), (1.4, 2.2), 15, 2, .66, .30)
    # 2. cachos menores entre eles e perto da beira
    cachos(210, lambda q, d: ss(.002, .008, d) * (1.5 - ss(.012, .030, d)), lambda d: .0042 + .0016 * ss(.004, .020, d), lambda d: np.full(len(d), .0070), (1.0, 1.5), (1.3, 2.0), 11, 2, .80, .25)
    # 3. a franja: três fileiras de cachos soltos plantadas no crânio logo acima da linha da testa
    onde = []
    for sobe_, quantos in ((.0100, 14), (.0185, 14), (.0275, 13)):
        x = X0 + np.linspace(-.060, .060, quantos) + rng.normal(0, .0022, quantos); z = LINHA(x) + sobe_ + rng.normal(0, .0016, quantos); e = ovo(np.minimum(np.abs(x - X0), .056)) - .010
        y = OVO[1] - RAIO[1] * np.sqrt(np.clip(e ** 2 - ((x - OVO[0]) / RAIO[0]) ** 2 - ((z - OVO[2]) / RAIO[2]) ** 2, .02, None)); onde.append(np.stack([x, y, z], 1))
    cachos(0, None, lambda d: np.full(len(d), .0080), None, (1.0, 1.5), (1.5, 2.3), 15, 2, .58, .60, np.concatenate(onde))

    def fios(n, peso, comp, larg, ergue, passos, jeito):
        """mechinhas deitadas (a passagem da pele para o cabelo) e fios soltos"""
        r, d = semeia(n, peso); p, nn = casco.acha(r); k = np.linspace(0, 1, passos); dr = rumo(p, nn) + jeito(p) + rng.normal(0, .35, (n, 3)); dr = un(dr - nn * (dr * nn).sum(1)[:, None]); la = np.cross(dr, nn); cp = comp * rng.uniform(.6, 1.2, n); al = ergue * rng.uniform(.5, 1.3, n); s = rng.normal(0, .22, n)
        E = p[:, None] + dr[:, None] * (cp[:, None] * k)[..., None] + nn[:, None] * (.0004 + al[:, None] * np.sin(k * 2.3))[..., None] + la[:, None] * ((s * cp)[:, None] * np.sin(k * 3.4))[..., None]; ok = cabe(E); E, nn, n = E[ok], nn[ok], int(ok.sum()); tg = un(np.gradient(E, axis=1)); nor = np.repeat(nn[:, None], passos, 1); lado = un(np.cross(tg, nor))
        guarda(E, larg * (1 - .7 * k ** 1.5)[None] * np.ones((n, 1)), lado, nor, rng.uniform(.45, .95, n)[:, None] * np.ones((1, passos)), rng.random(n), .2)
    # 4. beira macia nas têmporas, na costeleta e na nuca; na testa os fios sobem e somem dentro dos cachos
    testa_ = lambda p: ss(-.040, -.055, p[:, 1:2]) * np.array([0, .3, 2.2])
    fios(520, lambda q, d: (1 - ss(.005, .013, d)) + .01, .0105, .0050, .0014, 4, testa_)
    # 5. fios soltos quebrando a silhueta
    fios(130, lambda q, d: ss(.010, .020, d), .024, .00045, .0110, 5, lambda p: 0)

    v, tri, u0, u1, nn, rz = [], [], [], [], [], []; tot = 0
    for a in saida: v.append(a[0]); tri.append(a[1] + tot); u0.append(a[2]); u1.append(a[3]); nn.append(a[4]); rz.append(a[5]); tot += len(a[0])
    pele = frente & (P[:, 2] > 1.695) & (fundo[:, 2] < LINHA(fundo[:, 0]) + .0015) # quem ficou abaixo da linha depois de recolher é testa, não cabelo
    return fundo, cab & ~pele, cab | testa | pele, dict(testa=(testa | pele) & (fundo[:, 2] < LINHA(fundo[:, 0]) + .0015), frente=un((fundo - OVO) / RAIO ** 2), p=np.concatenate(v), i=np.concatenate(tri), u=np.concatenate(u0), v=np.concatenate(u1), n=np.concatenate(nn), raiz=np.concatenate(rz))

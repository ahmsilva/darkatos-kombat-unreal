"""As peças soltas da armadura do Marcão: ombreiras e abas do saiote. Cada uma tem um osso, e o giro dele sai do braço ou das coxas.
É a mesma conta de FDKArmadura (Source/Darkatos/DKArmadura.cpp), que vale na luta; esta grava nos clipes, para o menu e os retratos. Mudou numa, mude na outra.
Eixos do glTF: X é a esquerda do lutador, Y para cima, Z a frente. Quatérnios [x,y,z,w].
"""
import numpy as np

PECAS = ('LeftOmbreira', 'RightOmbreira', 'AbaFrente', 'AbaTras', 'LeftAba', 'RightAba')


def suave(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def leva(q, v):
    """gira v por cada quatérnio de q"""
    u, w = q[:, :3], q[:, 3:]
    c = np.cross(u, np.broadcast_to(v, u.shape))
    return v + 2 * (w * c + np.cross(u, c))


def em_eixo(eixo, graus):
    r = np.radians(np.asarray(graus, float)) / 2
    return np.concatenate([np.asarray(eixo, float) * np.sin(r)[:, None], np.cos(r)[:, None]], 1)


def vezes(a, b):
    ax, ay, az, aw = a.T
    bx, by, bz, bw = b.T
    return np.stack([aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx, aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz], 1)


def ombreira(braco, reto):
    """braco: giros do braço em relação ao ombro; reto: para onde o braço aponta em repouso. A ombreira sobe com ele, cada vez menos, até uns 40 graus"""
    reto = np.asarray(reto, float) / np.linalg.norm(reto)
    vai = leva(braco, reto)
    eixo = np.cross(np.broadcast_to(reto, vai.shape), vai)
    s = np.linalg.norm(eixo, axis=1)
    ang = np.degrees(np.arctan2(s, vai @ reto))
    giro = eixo / np.maximum(s, 1e-6)[:, None] * (40 * np.tanh(ang * 0.42 / 40))[:, None]
    giro[:, 1] *= 0.35  # quase não roda para dentro: amassaria contra a gola
    g = np.linalg.norm(giro, axis=1)
    return em_eixo(giro / np.maximum(g, 1e-6)[:, None], g)


def _coxa(q, reto, s):
    """[quanto a coxa vai para a frente, quanto abre], em graus, contando do repouso"""
    reto = np.asarray(reto, float) / np.linalg.norm(reto)

    def mede(v):
        abre = np.degrees(np.arcsin(np.clip(v[:, 0] * s, -1, 1)))
        return np.degrees(np.arctan2(v[:, 2], -v[:, 1])) * np.cos(np.radians(abre)), abre
    f, a = mede(leva(q, reto))
    f0, a0 = mede(reto[None])
    return f - f0, a - a0


def _maior(a, b, folga):
    return (a + b + np.sqrt((a - b) ** 2 + folga ** 2) - folga) / 2


def abas(coxa_e, coxa_d, reto_e, reto_d):
    """giros das coxas em relação ao quadril -> giros de AbaFrente, AbaTras, LeftAba e RightAba"""
    fe, ae = _coxa(coxa_e, reto_e, 1)
    fd, ad = _coxa(coxa_d, reto_d, -1)
    X, Z = (1, 0, 0), (0, 0, 1)
    frente = np.minimum(_maior(_maior(fe, fd, 12), 0, 8), 125)
    tras = np.minimum(_maior(_maior(-fe, -fd, 12), 0, 8), 80)
    return {'AbaFrente': em_eixo(X, -frente), 'AbaTras': em_eixo(X, tras),
            'LeftAba': vezes(em_eixo(Z, np.clip(ae + 0.1 * np.maximum(fe, 0), -4, 80)), em_eixo(X, -0.2 * fe)),
            'RightAba': vezes(em_eixo(Z, -np.clip(ad + 0.1 * np.maximum(fd, 0), -4, 80)), em_eixo(X, -0.2 * fd))}

"""Fonte/Arena/T_Chao_Altura.png: a altura de verdade das pedras e dos torrões, tirada dos mapas de relevo do chão. O chão sobe e desce por ela (Ferramentas/materiais/chao_alto.hlsl).
Uso: python Ferramentas/arena/altura.py   (precisa de numpy e pillow)

O mapa de relevo guarda para onde cada ponto está virado; somando essas inclinações volta a altura (Frankot e Chellappa). Como a foto se repete, a emenda sai lisa.
vermelho = terra (T_Terra_N, 4,76 m por repetição), verde = chão de grama (T_Grama_N, 5,26 m). 128 = o nível do chão; cada unidade = 8 cm / 255."""
from pathlib import Path

import numpy as np
from PIL import Image

AQUI = Path(__file__).resolve().parents[2] / 'Fonte' / 'Arena'
LADO, FAIXA = 1024, 0.08


def altura(nome, metros):
    n = np.asarray(Image.open(AQUI / nome).convert('RGB'), np.float64) / 127.5 - 1
    n[..., 2] = np.maximum(n[..., 2], 0.2)
    gx, gy = -n[..., 0] / n[..., 2], n[..., 1] / n[..., 2]  # verde para cima (OpenGL), e a linha da imagem desce
    lado = n.shape[0]
    f = np.fft.fftfreq(lado, metros / lado) * 2 * np.pi
    u, v = np.meshgrid(f, f)
    q = u * u + v * v
    q[0, 0] = 1
    h = -1j * (u * np.fft.fft2(gx) + v * np.fft.fft2(gy)) / q
    h[0, 0] = 0
    largo = 1 - np.exp(-q / (2 * (2 * np.pi / 1.3) ** 2))  # a ondulação maior que um passo largo fica de fora: o pé do lutador pisa no plano
    h = np.fft.ifft2(h * largo).real
    print(nome, lado, 'desvio %.1f mm, de %.1f a %.1f mm' % (h.std() * 1e3, h.min() * 1e3, h.max() * 1e3), 'percentis', (np.percentile(h, [1, 5, 50, 95, 99]) * 1e3).round(1))
    return h


if __name__ == '__main__':
    pares = [altura('T_Terra_N.png', 1 / 0.21), altura('T_Grama_N.png', 1 / 0.19)]
    out = np.full((LADO, LADO, 3), 128, np.uint8)
    for i, h in enumerate(pares):
        h = h - np.median(h)
        h = h / np.percentile(np.abs(h), 99.5) * 0.036  # as pedras mais altas passam uns 3,5 cm do chão
        h = np.asarray(Image.fromarray(h.astype(np.float32)).resize((LADO, LADO), Image.BOX))
        out[..., i] = np.clip(np.round(h / FAIXA * 255 + 128), 0, 255)
    Image.fromarray(out).save(AQUI / 'T_Chao_Altura.png')

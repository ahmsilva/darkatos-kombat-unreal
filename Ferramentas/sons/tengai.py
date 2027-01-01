"""Monta os sons do Tengai Shinsei do Boris (`tengai_*.ogg`), cada um na medida da tomada dele em Regras/Cena.cpp.
Uso: uv run --with numpy --with scipy python Ferramentas/sons/tengai.py [começo do nome]   (precisa do ffmpeg)
Depois apague de Content/Sons os que mudaram e rode importar.py com `sons`: ele só importa os que faltam.

As camadas foram geradas no ElevenLabs e estão em Fonte/Sons/tengai. Nada de outra obra entra aqui: as referências, ouvidas no navegador, só serviram de medida.
O Rinnegan, o Sharingan e o Amaterasu não estão aqui: o André quis os de antes (`rinnegan`, `sharingan`, `amaterasu`, `fogao`…).
O que se mediu nelas. Meteoro caindo: ronco que não para, com o corpo em 70 a 180 Hz e o agudo 13 dB ou mais abaixo. Meteoro batendo: quase só grave, cai uns 30 dB em 5 s, sem estalo.
Prédio caindo: o corpo abaixo de 200 Hz, o ferro e o vidro uns 10 dB abaixo, e o entulho que demora a acabar. Meteoro de verdade (Cheliabinsk): primeiro o silêncio, depois o estrondo; por isso no espaço tudo é abafado.
"""
import os
import subprocess
import sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from brasa_e_socos import SONS, SR, TIMBRES, camada, filtra, sala, segura, timbre, volume

TIMBRES.update(espaco=(0, -2, -10, -17, -26, -32), queda=(-2, 0, -4, -9, -13, -22), bate=(0, -2, -6, -11, -16, -21), carvao=(-13, -8, -6, -3, 0, -3), pedra=(0, -2, -4, -5, -9, -15), vento=(-4, 0, -4, -11, -18, -26))
I = {'de': 0}  # a tomada inteira, desde o começo
# c: as camadas; curva: (segundo, dB) no som pronto; dura, entra e some em segundos; volume: a parte mais forte, em LUFS
R = {
    # no espaço: ela passa rente, enorme, e vai sumindo; no fim, abafado, o ar começa a pegar fogo
    'tengai_espaco_1': dict(c=[('espaco_2', 0, 0, {'pico': 0.55}), ('pressao_1', -9, 0, {'pico': 0.5, 'abaixo': 700}), ('vacuo_1', -8, 0, I), ('entra_2', -13, 2.1, {'abaixo': 500})], timbre='espaco', muito=7, dura=2.95, entra=0.05, some=0.18, volume=-11),
    # três tomadas: 0 s, atrás dela, com a Terra ainda longe (abafado); 1,1 s, de frente, a pedra branca de quente; 2,45 s, de baixo, o risco que atravessa o céu e o estrondo que chega depois
    'tengai_entra_1': dict(c=[('entra_2', -5, 0, {'abaixo': 600}), ('pressao_1', -9, 0.1, {'de': 0.2, 'abaixo': 500}), ('bolido_1', 0, 1.06), ('entra_1', -1, 1.05), ('rugido_1', -4, 1.2), ('ceurasga_2', -5, 2.4), ('bolido_2', 0, 2.42, {'pico': 0.6}), ('entra_2', -3, 2.5)], timbre='queda', muito=7, curva=[(0, -9), (1.0, -6), (1.1, 0), (2.3, -2), (2.5, -3), (3.0, 0)], dura=3.75, entra=0.08, some=0.25, volume=-8),
    # cresce até a pedra chegar às mãos do rival, 0,6 s depois do corte
    'tengai_queda_1': dict(c=[('queda_1', 0, 0, {'de': 0.4}), ('queda_2', -2, 0.4, {'de': 0.6}), ('entra_1', -5, 1.5), ('rugido_2', -7, 1.2), ('ceurasga_1', -6, 2.0)], timbre='queda', muito=7, curva=[(0, -13), (1.0, -8), (2.4, -2), (3.3, 0)], dura=3.5, entra=0.15, some=0.15, volume=-7),
    'tengai_segura_1': dict(c=[('segura_1',), ('segura_2', -3), ('bate_2', -5, 0.0, {'abaixo': 300}), ('pressao_2', -7, 0.5, I), ('pressao_1', -8, 2.2, I)], timbre='pedra', muito=6, dura=5.2, some=1.6, volume=-5.5),
    'tengai_racha_1': dict(c=[('pressao_1', 0, 0, {'pico': 0.18}), ('cede_1', -4), ('segura_2', -6, 0, {'abaixo': 500})], timbre='pedra', muito=8, dura=1.6, some=0.8, volume=-9.5),
    'tengai_carvao_1': dict(c=[('carvao_1', 0, 0.0, {'de': 0.9}), ('carvao_2', -1, 0.3, {'de': 0.3}), ('carvao_1', -3, 1.5, {'de': 0.9, 'vel': 0.8}), ('chiado_1', -15, 0, I), ('chama_2', -5, 0, I)], timbre='carvao', muito=8, curva=[(0, -6), (0.5, 0), (2.4, 0), (3.3, -5)], dura=3.5, entra=0.1, some=0.9, volume=-15),
    'tengai_cede_1': dict(c=[('cede_1',), ('cede_2', -2, 0.05), ('pressao_2', -2, 0, {'pico': 0.45}), ('terra_2', -6, 0.2)], timbre='pedra', muito=8, dura=0.95, some=0.35, volume=-8),
    'tengai_bate_1': dict(c=[('impacto_1',), ('impacto_2', -2, 0.06), ('bate_1', -1), ('bate2_1', -4, 0, {'pico': 0.12}), ('terra_2', -4, 0.2), ('terra_1', -6, 0.6), ('predio_perto_1', -8, 0.35)], timbre='bate', muito=6, satura=3.2, dura=4.5, some=3.2, volume=-4.5),
    # toca 0,8 s depois da pancada. A rua desaba dos dois lados; em 1,8 s a câmera corta para o prédio (que tem som próprio), e em 3,6 s para o alto, com a onda já longe
    'tengai_cidade_1': dict(c=[('cidade_2', 0, 0, {'pico': 0.9}), ('predio_1', -1, 0.25, {'de': 1.9}), ('aco_1', -9, 1.0), ('vidros_1', -12, 0.2), ('predio_2', -2, 2.5, {'de': 2.9}), ('predio_perto_1', -4, 3.6), ('vidros_2', -15, 3.8), ('entulho_cai_1', -6, 3.9)], timbre='pedra', muito=6, curva=[(0, 0), (1.7, 0), (2.0, -4), (3.4, -4), (3.8, -2), (5.5, -5), (7, -9)], satura=2.2, dura=7.2, some=2.4, volume=-7),
    # o prédio que cai em cima da câmera: o ferro cede, o corpo desce, e o entulho chega na lente
    'tengai_predio_1': dict(c=[('aco_2', -4, 0), ('predio_perto_2', 0, 0.05, {'pico': 0.75}), ('predio_perto_1', -1, 0.45), ('vidros_1', -10, 0.3), ('entulho_cai_1', -5, 0.9, {'de': 0.9}), ('impacto_1', -4, 1.25)], timbre='pedra', muito=6, satura=2.4, dura=3.1, some=1.3, volume=-6),
    # o que sobra: vento, fogo perto, entulho que ainda escorre e um prédio que acaba de cair lá longe
    'tengai_vento_1': dict(c=[('vento_2', 0, 0, I), ('vento_1', -2, 2.5, I), ('brasas_1', -5, 0.5, I), ('vento_2', -2, 5.5, {'de': 0, 'vel': 0.9}), ('entulho_cai_2', -9, 0.3, {'abaixo': 2500}), ('predio_1', -7, 3.6, {'de': 1.9, 'abaixo': 320}), ('entulho_cai_1', -13, 5.2, {'abaixo': 1800})], timbre='vento', muito=5, dura=11.0, entra=0.9, some=4.0, volume=-18, janela=1.0),
}


def monta(r, semente):
    L = [camada(c, 20) for c in r['c']]
    x = np.zeros((max(map(len, L)), 2))
    for y in L:
        x[:len(y)] += y
    x = timbre(x, r['timbre'], r['muito'])
    if 'curva' in r:
        t, g = zip(*r['curva'])
        x *= 10 ** (np.interp(np.arange(len(x)) / SR, t, g) / 20)[:, None]
    x = np.tanh(x / np.abs(x).max() * r.get('satura', 1.5))  # satura de leve: os harmônicos fazem o grave aparecer também em caixa pequena
    if 'sala' in r:
        x = sala(x, *r['sala'], semente)
    n = int(r['dura'] * SR)
    x = x[:n] if len(x) >= n else np.vstack([x, np.zeros((n - len(x), 2))])
    f, a = int(r['some'] * SR), int(r.get('entra', 0.003) * SR)
    x[-f:] *= (np.cos(np.linspace(0, np.pi, f)) * 0.5 + 0.5)[:, None]
    x[:a] *= np.linspace(0, 1, a)[:, None]
    baixo = filtra(x, 'lowpass', 130)
    x = x - baixo + baixo.mean(1)[:, None]  # o grave fica no meio
    for _ in range(3):
        x = segura(x * 10 ** ((r['volume'] - volume(x, r.get('janela', 0.4))) / 20))
    return x


if __name__ == '__main__':
    for k, (nome, r) in enumerate(R.items()):
        if sys.argv[1:] and not nome.startswith(tuple(sys.argv[1:])):
            continue
        x = monta(r, k)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-i', '-', '-c:a', 'libvorbis', '-q:a', '6', os.path.join(SONS, nome + '.ogg')], input=x.astype(np.float32).tobytes(), check=True)
        e = [int(round(20 * np.log10(np.sqrt((p ** 2).mean()) + 1e-5))) for p in np.array_split(x, 12)]
        print(f'{nome:22s} {len(x) / SR:5.2f} s {volume(x):6.1f} LUFS  {e}', flush=True)

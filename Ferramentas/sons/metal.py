"""Monta os sons do Roveda (`metal_*.ogg`): ferro que se junta, voa, crava e desaba, e o campo magnético.
Uso: uv run --no-project --with numpy --with scipy python Ferramentas/sons/metal.py [começo do nome]   (precisa do ffmpeg)
Depois apague de Content/Sons os que mudaram e rode importar.py com `sons`: ele só importa os que faltam.

As camadas foram geradas no ElevenLabs e estão em Fonte/Sons/metal. Quem mistura é brasa_e_socos.py, com as mesmas contas dos sons do Mario.
O ferro soa grosso de propósito: o agudo fica abaixo do médio e toda pancada tem uma nota grave que cai por baixo. Tinido fino, de talher, cansa, porque ele joga metal o tempo todo.
"""
import os
import subprocess
import sys
import numpy as np
import brasa_e_socos as b

b.TIMBRES.update({'fio': (-16, -10, -5, -2, 0, -6), 'ferro': (-4, -1, 0, -3, -6, -13), 'massa': (0, -1, -2, -5, -9, -16), 'campo': (0, -2, -4, -12, -22, -32)})
b.R.clear()
T = lambda nome, ganho=0, em=0, **o: ('metal_' + nome, ganho, em, o)
FIO = dict(acima=1500)
NOTA = lambda de, ate, ganho, some=0.12, em=0.002: ((de, ate, 0.04, some), ganho, em)  # o peso por baixo da pancada
v = b.varios

# ---- o que ele joga
v('metal_chama', dict(timbre='ferro', muito=6, dura=0.55, volume=-15, some=0.3), [[T('encaixa_01'), T('campo_sobe_01', -6, 0, de=0.9, abaixo=900)], [T('encaixa_02', vel=0.9), T('campo_sobe_02', -6, 0, de=1.0, abaixo=900)], [T('encaixa_04', vel=0.85), T('campo_sobe_01', -6, 0, de=1.2, abaixo=900)]])
v('metal_monta', dict(timbre='ferro', muito=6, dura=1.1, volume=-12.5, some=0.4), [[T('monta_01', vel=0.9), T('tranca_02', -5, 0.55)], [T('monta_02', vel=0.9), T('tranca_01', -6, 0.75)], [T('monta_03', vel=0.8), T('tranca_02', -5, 0.45)]])
v('metal_solta', dict(timbre='ferro', muito=6, dura=0.8, volume=-10.5, some=0.45), [[T('abre_01', 0, 0, abaixo=3500), T('lamina_voa_04', -3)], [T('abre_02', 0, 0, abaixo=3500), T('lamina_voa_02', -7, 0, pico=0.1)]])
v('metal_tiro', dict(timbre='fio', muito=7, dura=0.5, volume=-13.5, abaixo=20, some=0.25), [[T('lamina_voa_04', vel=0.85), T('bloco_02', -6, 0, pico=0.1)], [T('lamina_voa_02', -2, 0, pico=0.1, vel=0.8), T('bloco_01', -5, 0, pico=0.1)], [T('lamina_voa_03', -2, 0, pico=0.1, vel=0.75), T('bloco_02', -5, 0, pico=0.1, vel=1.1)], [T('lamina_voa_01', -2, 0, vel=0.75), T('bloco_01', -5, 0, pico=0.08, vel=1.15)]])
v('metal_lanca', dict(timbre='ferro', muito=6, dura=0.8, volume=-11.5, some=0.4), [[T('lamina_voa_04', vel=0.7), T('bloco_02', -2, 0, pico=0.14)], [T('lamina_voa_03', -2, 0, pico=0.14, vel=0.65), T('bloco_01', -1, 0, pico=0.14)]])
v('metal_lanca_forte', dict(timbre='massa', muito=7, dura=1.3, volume=-7.5, some=0.6), [[T('bloco_02', 0, 0, pico=0.2, vel=0.85), T('abre_01', -4, 0, abaixo=2500), T('lamina_voa_04', -8, 0.05, vel=0.6)], [T('bloco_01', 0, 0, pico=0.2, vel=0.85), T('abre_02', -4, 0, abaixo=2500), T('lamina_voa_03', -9, 0.03, pico=0.15, vel=0.6)]])
v('metal_bloco', dict(timbre='massa', muito=7, dura=1.4, volume=-8, some=0.6), [[T('bloco_01', 0, 0, pico=0.3, vel=0.75), T('range_02', -7)], [T('bloco_02', 0, 0, pico=0.3, vel=0.75), T('range_01', -8)]])
v('metal_feixe', dict(timbre='ferro', muito=8, dura=1.9, volume=-8, some=0.7), [[T('feixe_01', 0, 0, abaixo=6000), T('abre_01', -2, 0, abaixo=1500), T('gira_02', -3, 0, de=3.5)], [T('feixe_02', 0, 0, abaixo=6000), T('abre_02', -2, 0, abaixo=1500), T('gira_02', -3, 0, de=5)]])
# ---- o que bate
v('metal_acerto', dict(timbre='ferro', muito=5, dura=0.6, volume=-10, some=0.35, satura=1.8), [[T('lamina_entra_01', vel=0.85), T('crava_01', -5, 0, abaixo=1800), T('prende_01', -5, 0, pico=0.02, vel=0.7, acima=500), NOTA(170, 80, -12)], [T('lamina_entra_02', vel=0.85), T('crava_03', -4, 0, abaixo=1800), T('prende_03', -5, 0, pico=0.02, vel=0.7, acima=500), NOTA(190, 90, -12)], [T('lamina_entra_03', vel=0.8), T('crava_01', -4, 0, abaixo=1600, vel=1.1), T('apara_03', -5, 0, vel=0.7, acima=500), NOTA(150, 75, -12)], [T('lamina_entra_04', vel=0.85), T('crava_03', -4, 0, abaixo=1700, vel=1.12), T('prende_02', -5, 0, pico=0.02, vel=0.65, acima=500), NOTA(205, 95, -12)], [T('lamina_entra_01', vel=0.72), T('crava_02', -5, 0, abaixo=1700), T('apara_02', -5, 0, vel=0.68, acima=500), NOTA(160, 85, -12)]])
v('metal_crava', dict(timbre='massa', muito=8, dura=1.3, volume=-8, some=0.7, satura=1.8), [[T('crava_01'), T('lamina_entra_01', -6), NOTA(140, 55, -8, 0.2)], [T('crava_02'), T('lamina_entra_02', -7), NOTA(150, 60, -8, 0.2)], [T('crava_03'), T('lamina_entra_04', -7), NOTA(130, 52, -8, 0.2)]])
v('metal_fura', dict(timbre='ferro', muito=8, dura=0.8, volume=-9, some=0.45, satura=1.8), [[T('lamina_entra_01', vel=0.9), T('crava_02', -3, 0, vel=1.15), NOTA(180, 70, -9)], [T('lamina_entra_02', vel=0.9), T('crava_01', -3, 0, vel=1.15), NOTA(165, 72, -9)], [T('lamina_entra_04', vel=0.9), T('crava_03', -3, 0, vel=1.2), NOTA(195, 78, -9)]])
v('metal_apara', dict(timbre='ferro', muito=6, dura=0.6, volume=-12, some=0.4), [[T('apara_02', vel=0.8), NOTA(190, 100, -12, 0.08)], [T('apara_03', vel=0.85), NOTA(210, 110, -12, 0.08)], [T('apara_01', vel=0.85), NOTA(200, 100, -10, 0.08)]])
v('metal_prende', dict(timbre='ferro', muito=8, dura=0.9, volume=-10, some=0.45), [[T('prende_01', vel=0.8), T('tranca_02', -3, 0.02)], [T('prende_03', vel=0.8), T('tranca_01', -3, 0.02)]])
v('metal_desaba', dict(timbre='massa', muito=9, dura=2.6, volume=-7, some=1.2), [[T('desaba_01', vel=0.85), T('esmaga_01', -3), NOTA(120, 42, -6, 0.3)], [T('desaba_02', vel=0.85), T('crava_02', -3), NOTA(130, 45, -6, 0.3)], [T('desaba_03', vel=0.8), T('esmaga_02', -3), NOTA(115, 40, -6, 0.3)]])
v('metal_espinho', dict(timbre='massa', muito=7, dura=1.4, volume=-8, some=0.7), [[T('espinho_01'), T('lamina_entra_01', -8, 0.05)], [T('espinho_02'), T('lamina_entra_03', -8, 0.05)], [T('espinho_03'), T('lamina_entra_04', -8, 0.04)]])
v('metal_arranca', dict(timbre='massa', muito=7, dura=1.7, volume=-8.5, some=0.8), [[T('arranca_01'), T('range_01', -7)], [T('arranca_02'), T('range_02', -6)]])
# ---- o capacete e o campo
v('metal_encaixa', dict(timbre='ferro', muito=6, dura=0.4, volume=-13.5, some=0.22), [[T('encaixa_01', vel=0.8), T('tranca_02', -7)], [T('encaixa_02', vel=0.8), T('tranca_01', -7)], [T('encaixa_04', vel=0.75), T('tranca_02', -7, 0, vel=1.2)], [T('encaixa_01', vel=0.68), T('tranca_01', -7, 0, vel=1.15)], [T('encaixa_02', vel=0.7), T('tranca_02', -8, 0, vel=1.3)]])
v('metal_tranca', dict(timbre='massa', muito=7, dura=1.1, volume=-7.5, some=0.6, satura=1.8), [[T('tranca_01'), T('encaixa_01', -6, 0, vel=0.6), T('prende_01', -10, 0, vel=0.7), NOTA(120, 48, -6, 0.22)]])
v('metal_olhos', dict(timbre='campo', muito=8, dura=1.3, volume=-10.5, some=0.7), [[T('olhos_02'), T('range_02', -14, 0, acima=300), T('lamina_voa_03', -20, 0.05, vel=0.5)]])
v('metal_campo_sobe', dict(timbre='campo', muito=6, dura=1.9, volume=-10, some=0.6), [[T('campo_sobe_02', 0, 0, pico=1.1), T('range_02', -13)], [T('campo_sobe_01', 0, 0, pico=0.9), T('range_01', -13)]])
v('metal_abre', dict(timbre='massa', muito=8, dura=2.6, volume=-6, some=1.3), [[T('abre_02'), T('abre_01', -4, 0.04), T('desaba_03', -12, 0.15, vel=1.1), NOTA(110, 36, -5, 0.35)]])
# ---- os Ultimates
v('metal_range', dict(timbre='ferro', muito=6, dura=2.6, volume=-10, some=0.9), [[T('range_01', vel=0.9), T('zumbido_02', -8, 0, de=1)], [T('range_02', vel=0.95), T('zumbido_02', -8, 0, de=3)]])
v('metal_esmaga', dict(timbre='massa', muito=8, dura=2.4, volume=-5.5, some=1.2, satura=1.9), [[T('esmaga_01'), T('tranca_01', -2), T('desaba_02', -6, 0.03, vel=0.8), NOTA(130, 38, -4, 0.35)]])
v('metal_funde', dict(timbre='massa', muito=8, dura=3.2, volume=-9, some=1.2, entra=0.25), [[T('funde_01', 0, 0, de=1.2), T('range_02', -9)]])
v('metal_agulha', dict(timbre='massa', muito=8, dura=5.2, volume=-4.5, some=2.6, satura=1.7), [[T('agulha_02'), T('agulha_01', -2), T('crava_02', -4, 0, vel=0.7), T('desaba_01', -9, 0.3, vel=0.75), NOTA(110, 32, -3, 0.6)]])
# ---- o que segue enquanto dura
b.R['metal_gira_laco'] = dict(c=[T('gira_02', 0, 0, de=1), T('bloco_02', -4, 0.3, de=0), T('bloco_01', -5, 2.1, de=0, vel=0.9), T('bloco_02', -5, 3.9, de=0, vel=0.85), T('gira_02', -3, 0, de=0, vel=1.3)], timbre='ferro', muito=5, laco=4.4, volume=-13)
b.R['metal_campo_laco'] = dict(c=[T('zumbido_01', -3, 0, de=0), T('zumbido_02', 0, 0, de=0), T('gira_02', -12, 0, de=0)], timbre='campo', muito=8, laco=5.5, volume=-15)

if __name__ == '__main__':
    if sys.argv[1:] == ['--versoes']:
        n = {}
        for k in b.R:
            if not k.endswith('_laco'): n[k.rsplit('_', 1)[0]] = n.get(k.rsplit('_', 1)[0], 0) + 1
        print(n); sys.exit()
    for k, (nome, r) in enumerate(b.R.items()):
        if sys.argv[1:] and not nome.startswith(tuple(sys.argv[1:])): continue
        x = b.monta(r, k); F = (np.abs(np.fft.rfft(x, axis=0)) ** 2).sum(1); f = np.fft.rfftfreq(len(x), 1 / b.SR)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(b.SR), '-i', '-', '-c:a', 'libvorbis', '-q:a', '6', os.path.join(b.SONS, nome + '.ogg')], input=x.astype(np.float32).tobytes(), check=True)
        print(f'{nome:22s} {len(x) / b.SR:5.2f} s {b.volume(x):6.1f} LUFS  pico {20 * np.log10(np.abs(x).max()):5.1f}  ', ' '.join('%4.0f' % (10 * np.log10(F[(f >= p) & (f < q)].sum() / F.sum() + 1e-9)) for p, q in zip(b.CORTES, b.CORTES[1:])), flush=True)

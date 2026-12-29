// As fotos das paredes da Praça Sete. Cada material vira duas imagens: T_Praca_X, a cor com a média levada a 0,25 de luz em cada canal (o tom de cada prédio vem do modelo, a foto traz só a variação), e T_Praca_X_N, com o relevo (vermelho e verde), a aspereza (azul) e as frestas (alfa).
// T_Praca_Mancha_ARM é o mapa alfa da sujeira que escorre. Uso: node praca_fotos.mjs <pasta com uma pasta por material da Poly Haven: Diffuse.jpg, nor_gl.jpg, arm.jpg> <pasta do Leaking008 da ambientCG>
import { spawnSync } from 'node:child_process';
const [, , DE, SUJO] = process.argv, PARA = new URL('../../Fonte/Arena/', import.meta.url).pathname.replace(/^\/([A-Z]:)/, '$1');
const roda = (a, input) => { const r = spawnSync('ffmpeg', ['-v', 'error', '-y', ...a], { input, maxBuffer: 1 << 28 }); if (r.status) throw new Error(String(r.stderr)); return r.stdout; };
const le = (f, w, h = w, antes = '') => roda(['-i', f, '-vf', `${antes}scale=${w}:${h}:flags=area,format=rgb24`, '-f', 'rawvideo', '-']), grava = (b, w, h, fmt, nome) => roda(['-f', 'rawvideo', '-pix_fmt', fmt, '-s', `${w}x${h}`, '-i', '-', PARA + nome + '.png'], b);
const luz = Float32Array.from({ length: 256 }, (_, i) => (i / 255 <= 0.04045 ? i / 255 / 12.92 : ((i / 255 + 0.055) / 1.055) ** 2.4)), tela = (x) => Math.round(255 * Math.min(1, Math.max(0, x <= 0.0031308 ? x * 12.92 : 1.055 * x ** (1 / 2.4) - 0.055)));
/** tons: quanto da variação de cor da foto fica; forte: contraste do claro e escuro */
const material = (de, nome, t, tons = 1, forte = 1) => {
  const c = le(`${DE}/${de}/Diffuse.jpg`, t), n = le(`${DE}/${de}/nor_gl.jpg`, t), a = le(`${DE}/${de}/arm.jpg`, t), m = [0, 0, 0], N = t * t; for (let i = 0; i < N * 3; i++) m[i % 3] += luz[c[i]] / N;
  const o = Buffer.alloc(N * 3), r = Buffer.alloc(N * 4); for (let i = 0; i < N; i++) { const q = [0, 1, 2].map((k) => luz[c[i * 3 + k]] / m[k]), l = q[0] * 0.3 + q[1] * 0.6 + q[2] * 0.1, L = l ** forte; for (let k = 0; k < 3; k++) o[i * 3 + k] = tela(0.25 * L * (1 + (q[k] / Math.max(l, 1e-3) - 1) * tons)); r[i * 4] = n[i * 3]; r[i * 4 + 1] = n[i * 3 + 1]; r[i * 4 + 2] = a[i * 3 + 1]; r[i * 4 + 3] = a[i * 3]; }
  grava(o, t, t, 'rgb24', 'T_Praca_' + nome); grava(r, t, t, 'rgba', `T_Praca_${nome}_N`); console.log(nome, de, t, m.map((x) => x.toFixed(3)).join(' ')); };
material('concrete_layers_02', 'Concreto', 2048, 1, 1.25); material('grey_plaster_02', 'Reboco', 2048, 0.8); material('rectangular_facade_tiles', 'Pastilha', 1024); material('broken_brick_wall', 'Tijolo', 1024, 0.8); material('concrete_debris', 'Quebra', 1024, 0.45, 1.2);
{ const a = le(`${DE}/concrete_debris/arm.jpg`, 1024); for (let i = 2; i < a.length; i += 3) a[i] = 0; grava(a, 1024, 1024, 'rgb24', 'T_Praca_Quebra_ARM'); } // o que os destroços pedem (pedra.hlsl): frestas e aspereza, sem metal
grava(le(`${SUJO}/Leaking008_1K-PNG_Opacity.png`, 1024, 256), 1024, 256, 'rgb24', 'T_Praca_Mancha_ARM');

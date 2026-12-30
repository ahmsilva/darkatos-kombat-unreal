// A lataria queimada dos carros da Praça Sete (carro.hlsl), da foto de uma chapa pintada que descascou e enferrujou.
// T_Queimado_Lata: cor. Onde havia tinta, o filme que o fogo carbonizou, cinza e quase preto; onde ela saltou, a ferrugem da foto. No alfa, a beirada das cascas e o fundo das frestas: linhas finas, é só nelas que a brasa acende.
// T_Queimado_Lata_N: vermelho e verde = relevo (verde para cima), azul = aspereza, alfa = altura (0,5 = na média; menos é fresta, onde a fuligem se junta).
// Uso: node queimado.mjs <pasta com rusty_metal_04 da Poly Haven em 2K: diff.jpg, nor_gl.jpg, arm.jpg e disp.jpg>
import { spawnSync } from 'node:child_process';
const [, , DE] = process.argv, PARA = new URL('../../Fonte/Arena/', import.meta.url).pathname.replace(/^\/([A-Z]:)/, '$1'), t = 2048, N = t * t;
const roda = (a, input) => { const r = spawnSync('ffmpeg', ['-v', 'error', '-y', ...a], { input, maxBuffer: 1 << 29 }); if (r.status) throw new Error(String(r.stderr)); return r.stdout; };
const le = (f) => roda(['-i', `${DE}/${f}.jpg`, '-vf', `scale=${t}:${t}:flags=area,format=rgb24`, '-f', 'rawvideo', '-']);
const grava = (b, nome) => { roda(['-f', 'rawvideo', '-pix_fmt', 'rgba', '-s', `${t}x${t}`, '-i', '-', '-compression_level', '9', PARA + nome + '.png'], b); console.log(nome); };
const luz = Float32Array.from({ length: 256 }, (_, i) => (i / 255 <= 0.04045 ? i / 255 / 12.92 : ((i / 255 + 0.055) / 1.055) ** 2.4)), lim = (x) => Math.min(1, Math.max(0, x)), byte = (x) => Math.round(255 * lim(x)), tela = (x) => byte(x <= 0.0031308 ? x * 12.92 : 1.055 * x ** (1 / 2.4) - 0.055), sv = (a, b, x) => { const k = lim((x - a) / (b - a)); return k * k * (3 - 2 * k); };
/** média de uma janela de 2r+1 pontos, dando a volta na beira: a foto continua emendando com ela mesma */
const borra = (v, r, passadas = 2) => { let a = Float32Array.from(v), b = new Float32Array(N); for (let p = 0; p < passadas; p++) for (const [passo, linha] of [[1, t], [t, 1]]) { for (let l = 0; l < t; l++) { let s = 0; for (let k = -r; k <= r; k++) s += a[l * linha + ((k + t) % t) * passo]; for (let k = 0; k < t; k++) { b[l * linha + k * passo] = s / (2 * r + 1); s += a[l * linha + ((k + r + 1) % t) * passo] - a[l * linha + ((k - r + t) % t) * passo]; } } [a, b] = [b, a]; } return a; };
const d = le('diff'), n = le('nor_gl'), arm = le('arm'), alto = le('disp');
const h = new Float32Array(N), casca = new Float32Array(N), claro = new Float32Array(N); let mc = 0, qc = 0;
for (let i = 0; i < N; i++) { const r = luz[d[i * 3]], g = luz[d[i * 3 + 1]], b = luz[d[i * 3 + 2]]; h[i] = alto[i * 3] / 255; claro[i] = r * 0.3 + g * 0.6 + b * 0.1; casca[i] = sv(0.45, 0.80, b / Math.max(r, 1e-3)) * sv(0.04, 0.10, claro[i]); mc += claro[i] * casca[i]; qc += casca[i]; } // casca: a tinta é cinza ou azulada; a ferrugem quase não tem azul
mc /= qc; const hl = borra(h, 28), miudo = h.map((x, i) => x - hl[i]); let s = 0; for (const x of miudo) s += x * x / N; s = Math.sqrt(s); const fino = borra(casca, 1, 1), largo = borra(casca, 4), hf = borra(h, 2);
const cor = Buffer.alloc(N * 4), rel = Buffer.alloc(N * 4); let brasa = 0; const media = [0, 0, 0];
for (let i = 0; i < N; i++)
{
  const f = casca[i], a = lim(0.5 + 0.2 * miudo[i] / s), ao = 0.35 + 0.65 * luz[arm[i * 3]] ** 0.6, filme = 0.050 * (claro[i] / mc) ** 1.8 * (0.7 + 0.6 * a), c = [0, 1, 2].map((k) => { const fer = luz[d[i * 3 + k]] * [1.25, 1.1, 1][k]; return (fer * Math.min(1, 0.050 / claro[i]) * (1 - f) + filme * [1.03, 1, 0.95][k] * f) * ao; });
  const degrau = Math.abs(hf[i] - hl[i]) / s, beira = lim(sv(0.10, 0.34, Math.abs(fino[i] - largo[i])) * sv(0.5, 1.6, degrau) + sv(0.75, 0.35, luz[arm[i * 3]]) * 0.8); brasa += beira / N; // onde a tinta acaba e a chapa tem um degrau
  for (let k = 0; k < 3; k++) { cor[i * 4 + k] = tela(c[k]); media[k] += c[k] / N; } cor[i * 4 + 3] = byte(beira);
  rel[i * 4] = n[i * 3]; rel[i * 4 + 1] = n[i * 3 + 1]; rel[i * 4 + 2] = byte((arm[i * 3 + 1] / 255) * (1 - f) + (0.66 + 0.22 * a) * f); rel[i * 4 + 3] = byte(a);
}
console.log('cor média', media.map((x) => x.toFixed(3)).join(' '), 'tinta', (qc / N).toFixed(2), 'brasa', brasa.toFixed(3)); grava(cor, 'T_Queimado_Lata'); grava(rel, 'T_Queimado_Lata_N');

// As fotos do asfalto da Praça Sete (chao_praca.hlsl). A cor sai com a média levada a 0,25 de luz em cada canal: o tom do asfalto vem do material, a foto traz só a variação.
// T_Praca_Asfalto (a brita de perto, 2 m) e T_Praca_Asfalto_Piche (o recape liso, 2,2 m): cor. Os _N deles: vermelho e verde = relevo, azul = aspereza, alfa = altura de cada pedrinha (0,5 = na média).
// T_Praca_Asfalto_Rua (foto de drone de 30 m: marcas de pneu e manchas de verdade): cor. T_Praca_Asfalto_Rua_N: relevo, as trincas no azul e, no alfa, os afundados do chão, onde a água para.
// T_Praca_Asfalto_Trinca_N (couro de jacaré): relevo, no azul a altura (0 = dentro da trinca) e no alfa as frestas.
// T_Praca_Asfalto_Guia_ARM (a planta da rua vista de cima, 1024 x 1024 m, com o Pirulito no meio): vermelho = metros até a guia da calçada mais perto, verde = até a do canteiro, os dois sobre 12. Muda com praca_planta.json: só ela, sem baixar nada, com "node Ferramentas/arena/praca_asfalto.mjs guia".
// Uso: node praca_asfalto.mjs <pasta com aerial_asphalt_01 em 4K, asphalt_pit_lane e tarred_gravel em 2K, da Poly Haven: diff.jpg, nor_gl.jpg, arm.jpg e disp.jpg> <pasta do Asphalt026C_2K-JPG, da ambientCG>
import { spawnSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
const [, , DE, JACARE] = process.argv, AQUI = new URL('.', import.meta.url).pathname.replace(/^\/([A-Z]:)/, '$1'), PARA = AQUI + '../../Fonte/Arena/';
const roda = (a, input) => { const r = spawnSync('ffmpeg', ['-v', 'error', '-y', ...a], { input, maxBuffer: 1 << 29 }); if (r.status) throw new Error(String(r.stderr)); return r.stdout; };
const le = (f, t, canais = 'rgb24') => roda(['-i', f, '-vf', `scale=${t}:${t}:flags=area,format=${canais}`, '-f', 'rawvideo', '-']);
const grava = (b, t, fmt, nome) => { roda(['-f', 'rawvideo', '-pix_fmt', fmt, '-s', `${t}x${t}`, '-i', '-', PARA + nome + '.png'], b); console.log(nome, t); };
const luz = Float32Array.from({ length: 256 }, (_, i) => (i / 255 <= 0.04045 ? i / 255 / 12.92 : ((i / 255 + 0.055) / 1.055) ** 2.4)), tela = (x) => Math.round(255 * Math.min(1, Math.max(0, x <= 0.0031308 ? x * 12.92 : 1.055 * x ** (1 / 2.4) - 0.055)));
const byte = (x) => Math.round(255 * Math.min(1, Math.max(0, x)));
/** média de uma janela de 2r+1 pontos, dando a volta na beira: a foto continua emendando com ela mesma. Duas passadas = curva suave */
const borra = (v, t, r, passadas = 2) => { let a = Float32Array.from(v), b = new Float32Array(t * t); for (let p = 0; p < passadas; p++) for (const [passo, linha] of [[1, t], [t, 1]]) { for (let l = 0; l < t; l++) { let s = 0; for (let k = -r; k <= r; k++) s += a[l * linha + ((k + t) % t) * passo]; for (let k = 0; k < t; k++) { b[l * linha + k * passo] = s / (2 * r + 1); s += a[l * linha + ((k + r + 1) % t) * passo] - a[l * linha + ((k - r + t) % t) * passo]; } } [a, b] = [b, a]; } return a; };
/** a cor em volta de 1. tons: quanto da cor da foto fica; forte: contraste; plana: quanto das manchas maiores que r pontos sai, para a repetição não se ver */
const cor = (f, t, tons, forte, plana = 0, r = t / 8) => {
  const c = le(f, t), N = t * t, m = [0, 0, 0]; for (let i = 0; i < N * 3; i++) m[i % 3] += luz[c[i]] / N;
  const L = new Float32Array(N), q = new Float32Array(N * 3); for (let i = 0; i < N; i++) { for (let k = 0; k < 3; k++) q[i * 3 + k] = luz[c[i * 3 + k]] / m[k]; L[i] = q[i * 3] * 0.3 + q[i * 3 + 1] * 0.6 + q[i * 3 + 2] * 0.1; }
  const largo = plana ? borra(L, t, r) : null, fim = new Float32Array(N); let media = 0; for (let i = 0; i < N; i++) { fim[i] = (plana ? L[i] / (1 + (largo[i] - 1) * plana) : L[i]) ** forte; media += fim[i] / N; }
  const o = Buffer.alloc(N * 3); for (let i = 0; i < N; i++) for (let k = 0; k < 3; k++) o[i * 3 + k] = tela(0.25 * fim[i] / media * (1 + (q[i * 3 + k] / Math.max(L[i], 1e-3) - 1) * tons)); return { o, L }; };
const cinza = (f, t, k = 0, canais = 3) => { const b = le(f, t); return Float32Array.from({ length: t * t }, (_, i) => b[i * canais + k] / 255); };
/** só o que é menor que r pontos, espalhado para caber em 0 a 1 com 0,5 no meio */
const miudo = (v, t, r) => { const l = borra(v, t, r); let s = 0; const d = v.map((x, i) => x - l[i]); for (const x of d) s += x * x / d.length; s = Math.sqrt(s) || 1; return d.map((x) => 0.5 + 0.18 * x / s); };
const relevo = (nome, t, f, azul, alfa) => { const n = le(f, t), r = Buffer.alloc(t * t * 4); for (let i = 0; i < t * t; i++) { r[i * 4] = n[i * 3]; r[i * 4 + 1] = n[i * 3 + 1]; r[i * 4 + 2] = byte(azul[i]); r[i * 4 + 3] = byte(alfa[i]); } grava(r, t, 'rgba', nome); };

/** a planta: metros até a beira de cada contorno, só do lado da rua */
const guia = (t = 2048, lado = 1024) => {
  const P = JSON.parse(readFileSync(AQUI + 'praca_planta.json', 'utf8')), o = Buffer.alloc(t * t * 3), MAX = 12;
  [P.quadras, P.canteiros].forEach((lista, k) => { const d = new Float32Array(t * t).fill(MAX); const at = (m) => (m / lado + 0.5) * t - 0.5, no = (i) => ((i + 0.5) / t - 0.5) * lado, corta = (x) => Math.max(0, Math.min(t - 1, x));
    for (const Q of lista) Q.forEach(([ax, az], i) => { const [bx, bz] = Q[(i + 1) % Q.length], ex = bx - ax, ez = bz - az, l = ex * ex + ez * ez || 1e-6; for (let y = corta(Math.floor(at(Math.min(az, bz) - MAX))); y <= corta(Math.ceil(at(Math.max(az, bz) + MAX))); y++) for (let x = corta(Math.floor(at(Math.min(ax, bx) - MAX))); x <= corta(Math.ceil(at(Math.max(ax, bx) + MAX))); x++) { const px = no(x) - ax, pz = no(y) - az, u = Math.min(1, Math.max(0, (px * ex + pz * ez) / l)), h = Math.hypot(px - ex * u, pz - ez * u); if (h < d[y * t + x]) d[y * t + x] = h; } });
    for (let i = 0; i < t * t; i++) o[i * 3 + k] = byte(d[i] / MAX); });
  grava(o, t, 'rgb24', 'T_Praca_Asfalto_Guia_ARM'); };
guia();
if (DE !== 'guia') {
  { const t = 2048, d = `${DE}/asphalt_pit_lane/`; grava(cor(d + 'diff.jpg', t, 0.45, 1.15, 0.8).o, t, 'rgb24', 'T_Praca_Asfalto'); const ao = cinza(d + 'arm.jpg', t), h = miudo(cinza(d + 'disp.jpg', t), t, 24), f = miudo(ao, t, 24), a = cinza(d + 'arm.jpg', t, 1), am = miudo(a, t, 64); relevo('T_Praca_Asfalto_N', t, d + 'nor_gl.jpg', am.map((x) => 0.8 + (x - 0.5) * 0.45), h.map((x, i) => (x + f[i]) / 2)); }
  { const t = 1024, d = `${DE}/tarred_gravel/`; grava(cor(d + 'diff.jpg', t, 0.5, 1, 0.7).o, t, 'rgb24', 'T_Praca_Asfalto_Piche'); relevo('T_Praca_Asfalto_Piche_N', t, d + 'nor_gl.jpg', cinza(d + 'arm.jpg', t, 1), miudo(cinza(d + 'arm.jpg', t), t, 24)); }
  { const t = 4096, d = `${DE}/aerial_asphalt_01/`; grava(cor(d + 'diff.jpg', t / 2, 0.35, 1.1).o, t / 2, 'rgb24', 'T_Praca_Asfalto_Rua');
    const { L } = cor(d + 'diff.jpg', t, 0, 1), fino = borra(L, t, 1, 1), largo = borra(L, t, 24), h = miudo(borra(cinza(d + 'disp.jpg', t), t, 12), t, 680);
    relevo('T_Praca_Asfalto_Rua_N', t, d + 'nor_gl.jpg', fino.map((x, i) => (1 - x / largo[i] - 0.42) / 0.33), h); }
  { const t = 2048, d = `${JACARE}/Asphalt026C_2K-JPG_`, h = borra(cinza(d + 'Displacement.jpg', t), t, 1, 1), l = borra(h, t, 90); relevo('T_Praca_Asfalto_Trinca_N', t, d + 'NormalGL.jpg', h.map((x, i) => 0.62 + (x - l[i]) * 2.2), cinza(d + 'AmbientOcclusion.jpg', t)); }
}

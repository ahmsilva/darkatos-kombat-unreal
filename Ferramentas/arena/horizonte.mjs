// A cidade que se vê além do mapa da Praça Sete e não se alcança; a que se alcança é a de entorno.mjs, e os prédios que estão lá não se repetem aqui: Belo Horizonte de verdade em volta, dos quarteirões vizinhos até a Serra do Curral, no fim da Afonso Pena.
// Os lugares, as alturas, as ruas e o relevo vêm de horizonte_dados.json (horizonte_dados.mjs); o desenho das janelas e das luzes é de Ferramentas/materiais/horizonte.hlsl.
// Uso: node horizonte.mjs <pasta do projeto>: grava Fonte/Praca/SM_Horizonte_0 a 7, uma fatia do círculo cada, para a placa de vídeo só desenhar as que estão na frente; depois, importar.py horizonte.
// Metros, contados do Pirulito, y para cima. U0 = lugar na parede (ao longo e altura) | U1 = sorteio do prédio e tipo | U2 = dois números de cada tipo.
// Tipos: 0 parede (U2 = altura do prédio, distância), 1 telhado, 2 terra (U2 = quanto há de cidade ali, altura), 3 lâmpada de rua (U0 de -1 a 1), 4 luz vermelha de topo (U0 de -1 a 1), 5 rua (U0 = metros ao longo e de -1 a 1 na largura; U2 = largura, distância). Até 2 km há mais detalhe, porque de cima, na beira do mapa, é visto de perto.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { escolhe, PARQUE } from './entorno.mjs';
const D = JSON.parse(readFileSync(new URL('./horizonte_dados.json', import.meta.url)));
const BORDA = 440, FIM = 10800, CHAO = 853, FATIAS = 8; // BORDA: até onde vai o chão de praca.mjs; CHAO: a altitude real da praça (o satélite mede o alto dos prédios do centro)
let semente = 5; const ale = () => { semente = (semente * 16807) % 2147483647; return semente / 2147483647; };
const sv = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };

// ---------- o relevo ----------
const n = D.n; let R = Float64Array.from(D.relevo, (h) => h - CHAO);
for (let v = 0; v < 3; v++) { const S = R.slice(); for (let j = 1; j < n - 1; j++) for (let i = 1; i < n - 1; i++) { const x = -D.meia + i * D.passo, z = -D.meia + j * D.passo, k = 1 - sv(2500, 4500, Math.hypot(x, z)); if (k <= 0) continue; let m = 0; for (let b = -1; b < 2; b++) for (let a = -1; a < 2; a++) m += R[(j + b) * n + i + a] / 9; S[j * n + i] += (m - S[j * n + i]) * k; } R = S; } // no centro o satélite vê os telhados: alisa
/** altura do chão: zero na praça, a de verdade a partir de 1 km. A serra ganha um terço a mais, senão some atrás dos prédios */
const chao = (x, z) => { const d = Math.hypot(x, z), a = Math.min(n - 1.001, Math.max(0, (x + D.meia) / D.passo)), b = Math.min(n - 1.001, Math.max(0, (z + D.meia) / D.passo)), i = Math.floor(a), j = Math.floor(b), u = a - i, v = b - j, h = (R[j * n + i] * (1 - u) + R[j * n + i + 1] * u) * (1 - v) + (R[(j + 1) * n + i] * (1 - u) + R[(j + 1) * n + i + 1] * u) * v; return (h * 1.25 + Math.max(0, h - 130) * 0.45) * sv(520, 1200, d) - (d < 437 ? 0.3 : d < 443 ? 0.05 : 0.02 * (1 - sv(500, 560, d))); }; // até uns 500 m o chão é plano, como o de praca.mjs, para as calçadas de entorno.mjs assentarem nele

// ---------- as peças ----------
const F = Array.from({ length: FATIAS }, () => ({ pos: [], nor: [], u0: [], u1: [], u2: [], idx: [] })), fatia = (x, z) => F[Math.floor(((Math.atan2(z, x) / (2 * Math.PI) + 1 + 0.5 / FATIAS) % 1) * FATIAS) % FATIAS];
const ponto = (M, p, m, a, b, s, t, c, d) => { M.pos.push(...p); M.nor.push(...m); M.u0.push(a, b); M.u1.push(s, t); M.u2.push(c, d); return M.pos.length / 3 - 1; };
/** a frente de cada triângulo é decidida pela normal pedida, na ordem do glTF */
const tri = (M, a, b, c) => { const P = (i) => M.pos.slice(i * 3, i * 3 + 3), A = P(a), u = P(b).map((v, i) => v - A[i]), v = P(c).map((x, i) => x - A[i]), g = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]], N = M.nor.slice(a * 3, a * 3 + 3); if (g[0] * N[0] + g[1] * N[1] + g[2] * N[2] < 0) M.idx.push(a, c, b); else M.idx.push(a, b, c); };
const giro = (P) => { let s = 0; P.forEach((a, i) => { const b = P[(i + 1) % P.length]; s += a[0] * b[1] - b[0] * a[1]; }); return s < 0 ? -1 : 1; };
const pontas = (P) => { const s = giro(P), I = P.map((_, i) => i), T = [], X = (a, b, c) => ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * s; while (I.length > 3) { let ok = false; for (let k = 0; k < I.length; k++) { const a = I[(k + I.length - 1) % I.length], b = I[k], c = I[(k + 1) % I.length]; if (X(P[a], P[b], P[c]) <= 1e-9 || I.some((q) => q !== a && q !== b && q !== c && X(P[a], P[b], P[q]) > 0 && X(P[b], P[c], P[q]) > 0 && X(P[c], P[a], P[q]) > 0)) continue; T.push([a, b, c]); I.splice(k, 1); ok = true; break; } if (!ok) I.splice(0, 1); } T.push(I); return T; };
/** um bloco reto: paredes com o lugar em metros, e o telhado */
const bloco = (M, P, y0, y1, s, alto, d, pe = y0) => {
  const g = giro(P); let ao = 0; P.forEach((a, i) => { const b = P[(i + 1) % P.length], l = Math.hypot(b[0] - a[0], b[1] - a[1]); if (l < 0.3) return; const N = [(b[1] - a[1]) / l * g, 0, -(b[0] - a[0]) / l * g], q = [[a, y0, 0], [b, y0, l], [b, y1, l], [a, y1, 0]].map(([p, y, u]) => ponto(M, [p[0], y, p[1]], N, ao + u, y - pe, s, 0, alto, d)); tri(M, q[0], q[1], q[2]); tri(M, q[0], q[2], q[3]); ao += l + 3; });
  const k = P.map((p) => ponto(M, [p[0], y1, p[1]], [0, 1, 0], p[0], p[1], s, 1, alto, d)); for (const t of pontas(P)) tri(M, k[t[0]], k[t[1]], k[t[2]]);
};
/** um losango virado para a praça: uma luz que de longe tem sempre o tamanho de um ou dois pontos da tela */
const luz = (x, y, z, r, tipo) => { const M = fatia(x, z), d = Math.hypot(x, z), c = [-x / d, 0, -z / d], l = [-c[2], c[0]], s = ale(), q = [[-1, 0], [0, -1], [1, 0], [0, 1]].map(([a, b]) => ponto(M, [x + l[0] * a * r, y + b * r, z + l[1] * a * r], c, a, b, s, tipo, d, 0)); tri(M, q[0], q[1], q[2]); tri(M, q[0], q[2], q[3]); };

// ---------- os prédios de verdade ----------
const { feitos: daqui } = escolhe(), dentro = (P, x, z) => { let d = false; for (let i = 0, j = P.length - 1; i < P.length; j = i++) { const a = P[j], b = P[i]; if ((a[1] > z) !== (b[1] > z) && x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]) + a[0]) d = !d; } return d; };
const meio = (P) => { let x = 0, z = 0; for (const p of P) { x += p[0]; z += p[1]; } return [x / P.length, z / P.length]; };
let feitos = 0, fora = 0; for (const [k, q] of D.predios.entries()) {
  const P = []; for (let i = 1; i < q.length; i += 2) P.push([q[i] / 10, q[i + 1] / 10]); const c = meio(P), d = Math.hypot(...c); if (d > FIM - 200) continue;
  if (daqui.has(k)) { fora++; continue; } // já está em praca.mjs ou em entorno.mjs
  const s = ale(), alto = q[0] / 10 * (1 + 0.25 * sv(400, 900, d)), pe = Math.min(...P.map((p) => chao(...p))), y1 = pe + alto, M = fatia(...c); bloco(M, P, pe - 4, y1, s, alto, d, pe); feitos++;
  const encolhe = (k) => P.map((p) => [c[0] + (p[0] - c[0]) * k, c[1] + (p[1] - c[1]) * k]);
  if (d < 2200 && alto > 22) { bloco(M, encolhe(0.38 + 0.2 * s), y1 - 0.1, y1 + 3 + 3 * ale(), s, 0, d); if (d < 1300 && P.length < 9) bloco(M, encolhe(1.03), y1 - 0.3, y1 + 1.1, s, 0, d); } // casa de máquinas e platibanda; altura 0: sem janelas
  if (d < 1500 && alto > 7) // o que se põe em cima da laje: caixas d'água, ar-condicionado e dutos, que da beira do mapa se veem de cima
  {
    const x0 = Math.min(...P.map((p) => p[0])), x1 = Math.max(...P.map((p) => p[0])), z0 = Math.min(...P.map((p) => p[1])), z1 = Math.max(...P.map((p) => p[1])), g = Math.atan2(P[1][1] - P[0][1], P[1][0] - P[0][0]), n = Math.min(d < 900 ? 7 : 3, Math.round((x1 - x0) * (z1 - z0) / 160));
    for (let k = 0; k < n; k++) for (let v = 0; v < 6; v++) { const x = x0 + (x1 - x0) * ale(), z = z0 + (z1 - z0) * ale(), w = 0.8 + 2.6 * ale() * ale(), l = 0.6 + 1.4 * ale(), B = [[-w, -l], [w, -l], [w, l], [-w, l]].map(([a, b]) => [x + a * Math.cos(g) - b * Math.sin(g), z + a * Math.sin(g) + b * Math.cos(g)]); if (!B.every((p) => dentro(P, ...p))) continue; bloco(M, B, y1 - 0.05, y1 + 0.6 + 1.6 * ale(), ale(), 0, d); break; }
  }
  if (alto > 78 && ale() < 0.55) { const h = 6 + 12 * ale(), r = Math.max(0.15, d * 0.0004); bloco(M, [[c[0] - r, c[1] - r], [c[0] + r, c[1] - r], [c[0] + r, c[1] + r], [c[0] - r, c[1] + r]], y1, y1 + h, s, 0, d); luz(c[0], y1 + h + 0.6, c[1], Math.max(0.5, d * 0.0013), 4); }
}

// ---------- as ruas: um cordão de lâmpadas em todas, e nas avenidas largas o asfalto por onde correm os faróis ----------
const cheio = new Map(), casa = (x, z) => Math.round(x / 250) + ',' + Math.round(z / 250); let lampadas = 0, sobra = 0;
for (const [larg, ...v] of D.ruas) for (let i = 0; i + 3 < v.length; i += 2) {
  const a = [v[i], v[i + 1]], b = [v[i + 2], v[i + 3]], l = Math.hypot(b[0] - a[0], b[1] - a[1]); if (l < 1) continue; const u = [(b[0] - a[0]) / l, (b[1] - a[1]) / l], w = larg * 1.25;
  for (let s = sobra; ; ) { const x = a[0] + u[0] * s, z = a[1] + u[1] * s, d = Math.hypot(x, z), passo = 42 + d * 0.013; if (s > l) { sobra = Math.min(s - l, 60); break; } s += passo; if (d < BORDA + 5 || d > FIM - 300) continue; const lado = (lampadas % 2 ? 1 : -1) * w * 0.32; luz(x - u[1] * lado, chao(x, z) + 9, z + u[0] * lado, Math.max(0.35, d * 0.00085), 3); lampadas++; if (d < 1000) { const px = x - u[1] * lado, pz = z + u[0] * lado; bloco(fatia(px, pz), [[px - 0.1, pz - 0.1], [px + 0.1, pz - 0.1], [px + 0.1, pz + 0.1], [px - 0.1, pz + 0.1]], chao(x, z), chao(x, z) + 8.7, 0.3, 0, d); } const k = casa(x, z); cheio.set(k, (cheio.get(k) ?? 0) + passo); }
  const beira = Math.max(Math.hypot(...a), Math.hypot(...b)); if (beira > (larg < 24 ? 2600 : 6500) || Math.min(Math.hypot(...a), Math.hypot(...b)) + l < BORDA) continue; let e = u; if (e[0] < 0 || (e[0] === 0 && e[1] < 0)) e = e.map((x) => -x); const N = Math.ceil(l / (beira < 900 ? 16 : 60)), meia = larg < 28 ? 7.5 : larg * 0.46, h = beira < 2600 ? meia : w * 0.36, alta = larg < 24 ? 0 : 0.03; // a meia largura é a mesma medida de entorno.mjs. A rua larga passa por cima da estreita.  // e: o rumo não depende do sentido do trecho, para os faróis passarem de um para o outro
  for (let k = 0; k < N; k++) { const p = [k / N, (k + 1) / N].map((t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]), d = Math.hypot((p[0][0] + p[1][0]) / 2, (p[0][1] + p[1][1]) / 2); if (d < BORDA - 1) continue; const sobe = d < 520 ? 0.012 + alta * 0.4 : 0.05 + alta + (d - 520) * 0.0019; const M = fatia(...p[0]), q = [[p[0], -1], [p[1], -1], [p[1], 1], [p[0], 1]].map(([o, t]) => ponto(M, [o[0] - e[1] * t * h, chao(...o) + sobe, o[1] + e[0] * t * h], [0, 1, 0], o[0] * e[0] + o[1] * e[1], t, 0.5, 5, h * 2, d)); tri(M, q[0], q[1], q[2]); tri(M, q[0], q[2], q[3]); }
}
const cidade = (x, z) => { let m = 0; for (const [a, b] of [[0, 0], [125, 0], [-125, 0], [0, 125], [0, -125]]) m += Math.min(1, (cheio.get(casa(x + a, z + b)) ?? 0) / 700) / 5; return m; };

// ---------- as árvores do Parque Municipal, uma copa de poucos lados cada uma ----------
let copas = 0; if (PARQUE) { const obra = D.predios.map((q) => { const P = []; for (let i = 1; i < q.length; i += 2) P.push([q[i] / 10, q[i + 1] / 10]); return P; }).filter((P) => P[0][0] > 300 && Math.hypot(...P[0]) < 1500), X = PARQUE.map((p) => p[0]), Z = PARQUE.map((p) => p[1]), x0 = Math.min(...X), x1 = Math.max(...X), z0 = Math.min(...Z), z1 = Math.max(...Z), postas = [];
  for (let k = 0; k < 9000 && copas < 1500; k++) { const x = x0 + (x1 - x0) * ale(), z = z0 + (z1 - z0) * ale(), d = Math.hypot(x, z), r = 3 + 3.5 * ale(); if (d < 428 || !dentro(PARQUE, x, z) || Math.sin(x * 0.021 + 2) * Math.sin(z * 0.017) > 0.55 || obra.some((P) => dentro(P, x, z) || Math.hypot(P[0][0] - x, P[0][1] - z) < r + 3) || postas.some((p) => Math.hypot(p[0] - x, p[1] - z) < (p[2] + r) * 0.72)) continue; postas.push([x, z, r]); copas++;
    const M = fatia(x, z), y = chao(x, z), h = r * (1.35 + 0.5 * ale()), s = ale(), V = 8, A = [[0, 0.35, 0.55], [0.2, 0.95, 0.1], [0.62, 0.86, -0.45], [0.92, 0.45, -0.85]], id = []; bloco(M, [[x - 0.2, z - 0.2], [x + 0.2, z - 0.2], [x + 0.2, z + 0.2], [x - 0.2, z + 0.2]], y - 0.3, y + h * 0.62, s, 0, d);
    for (const [a, b, c] of A) for (let i = 0; i < V; i++) { const g = i / V * 2 * Math.PI + s * 6 + a, e = r * b * (0.84 + 0.32 * ale()), n = [Math.cos(g) * Math.sqrt(1 - c * c), -c, Math.sin(g) * Math.sqrt(1 - c * c)]; id.push(ponto(M, [x + Math.cos(g) * e, y + h * (0.45 + 0.9 * a) + (ale() - 0.5) * 0.7, z + Math.sin(g) * e], n, x + Math.cos(g) * e * 3, z + Math.sin(g) * e * 3 + a * 9, s, 2, 0, 0)); } const topo = ponto(M, [x, y + h * 1.4, z], [0, 1, 0], x, z, s, 2, 0, 0);
    for (let j = 0; j < A.length; j++) for (let i = 0; i < V; i++) { const a = id[j * V + i], b = id[j * V + (i + 1) % V]; if (j === A.length - 1) { tri(M, a, b, topo); continue; } const c = id[(j + 1) * V + i], e = id[(j + 1) * V + (i + 1) % V]; tri(M, a, b, e); tri(M, a, e, c); } } }

// ---------- a terra, em anéis cada vez mais largos, e as antenas da serra ----------
const VOLTA = 256, PERTO = [434, 438, 442.5, 450, 470, 495, 520], ANEIS = 58, raio = (j) => j < PERTO.length ? PERTO[j] : 520 * (FIM / 520) ** ((j - PERTO.length + 1) / (ANEIS - PERTO.length + 1));
for (let f = 0; f < FATIAS; f++) { const M = F[f], por = VOLTA / FATIAS, id = []; for (let j = 0; j <= ANEIS; j++) for (let i = 0; i <= por; i++) { const a = ((f - 0.5) * por + i) / VOLTA * 2 * Math.PI, r = raio(j), x = Math.cos(a) * r, z = Math.sin(a) * r, e = Math.max(20, r * 0.012), N = [chao(x - e, z) - chao(x + e, z), 2 * e, chao(x, z - e) - chao(x, z + e)], l = Math.hypot(...N); id.push(ponto(M, [x, chao(x, z), z], N.map((v) => v / l), x, z, 0.5, 2, cidade(x, z), chao(x, z))); }
  for (let j = 0; j < ANEIS; j++) for (let i = 0; i < por; i++) { const a = id[j * (por + 1) + i], b = id[j * (por + 1) + i + 1], c = id[(j + 1) * (por + 1) + i], e = id[(j + 1) * (por + 1) + i + 1]; tri(M, a, b, c); tri(M, b, e, c); } }
{ const topo = []; for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const x = -D.meia + i * D.passo, z = -D.meia + j * D.passo; if (x > 1500 && z > 1500 && Math.hypot(x, z) < 8200) topo.push([chao(x, z), x, z]); } topo.sort((a, b) => b[0] - a[0]); const postas = []; // as torres de TV e rádio no alto da Serra do Curral
  for (const [y, x, z] of topo) { if (postas.length > 6) break; if (postas.some((p) => Math.hypot(p[0] - x, p[1] - z) < 420)) continue; postas.push([x, z]); const h = 90 + 70 * ale(); for (const [r, a, b] of [[6, -140, h * 0.55], [3.2, h * 0.55, h]]) bloco(fatia(x, z), [[x - r, z - r], [x + r, z - r], [x + r, z + r], [x - r, z + r]], y + a, y + b, 0.3, 0, 7000); /* o pé entra bem fundo: a malha da serra é mais grossa do que o relevo e passa abaixo dele */ for (const k of [0.5, 1]) luz(x, y + h * k + 4, z, 10, 4); } }

// ---------- grava ----------
const SAI = process.argv[2] + '/Fonte/Praca'; mkdirSync(SAI, { recursive: true }); let soma = 0;
F.forEach((M, f) => {
  const nome = 'SM_Horizonte_' + f, B = [[new Float32Array(M.pos), 'VEC3'], [new Float32Array(M.nor), 'VEC3'], [new Float32Array(M.u0), 'VEC2'], [new Float32Array(M.u1), 'VEC2'], [new Float32Array(M.u2), 'VEC2'], [new Uint32Array(M.idx), 'SCALAR']], G = { asset: { version: '2.0' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [{ name: nome, mesh: 0 }], meshes: [{ name: nome, primitives: [{ attributes: { POSITION: 0, NORMAL: 1, TEXCOORD_0: 2, TEXCOORD_1: 3, TEXCOORD_2: 4 }, indices: 5 }] }], accessors: [], bufferViews: [] }; let fim = 0; const partes = [];
  if (M.pos.some((x) => !isFinite(x))) throw new Error(nome + ' com número inválido');
  B.forEach(([a, type], i) => { const b = Buffer.from(a.buffer); partes.push(b); G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: b.length }); fim += b.length; const A = { bufferView: i, componentType: i === 5 ? 5125 : 5126, count: a.length / { VEC3: 3, VEC2: 2, SCALAR: 1 }[type], type }; if (!i) { A.min = [1e9, 1e9, 1e9]; A.max = [-1e9, -1e9, -1e9]; a.forEach((v, k) => { A.min[k % 3] = Math.min(A.min[k % 3], v); A.max[k % 3] = Math.max(A.max[k % 3], v); }); } G.accessors.push(A); });
  G.buffers = [{ byteLength: fim }]; let t = Buffer.from(JSON.stringify(G)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + fim, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(fim, 0); d.write('BIN\0', 4);
  writeFileSync(SAI + '/' + nome + '.glb', Buffer.concat([c, t, d, ...partes])); soma += M.idx.length / 3; console.log(nome, M.idx.length / 3, 'triângulos', M.pos.length / 3, 'pontos');
});
console.log(feitos, 'prédios,', fora, 'já na praça,', lampadas, 'lâmpadas,', copas, 'árvores,', soma, 'triângulos');

// Os prédios, as casas, as árvores e os postes da cidade que se vê além do mapa da Praça Sete, com volume de verdade: lajes, sacadas, pilares, marquises, coberturas recuadas e telhados de duas águas. O chão e as luzes são de horizonte.mjs.
// Vão em Nanite: a placa de vídeo escolhe sozinha quantos triângulos cada pedaço merece conforme a distância e nem olha os que estão atrás de outro prédio. Por isso o que custa aqui é o tamanho na tela, não a quantidade.
// Uso: node cidade.mjs <pasta do projeto>: grava Fonte/Praca/SM_Cidade_00 a 15 (oito fatias do círculo, de perto e de longe); depois, importar.py horizonte. Rode de novo se mudar entorno.mjs, que diz quais prédios já estão lá.
// Metros, contados do Pirulito, y para cima. U0 = lugar | U1 = sorteio do prédio e tipo | U2 = dois números de cada tipo. Os números que o material usa para decidir são constantes em cada parede: assim o Nanite pode juntar triângulos sem estragar a conta.
// Tipos: 0 parede (U0 = em que janela, contada desde a quina, e altura em metros; U2 = altura do prédio, largura de cada vão), 1 telhado (U0 = metros desde o meio), 2 o que sai da parede (U0 = metros e altura; U2.x = o tom, contado do tom da parede), 3 copa de árvore. Ferramentas/materiais/cidade.hlsl
import { mkdirSync, readdirSync, unlinkSync } from 'node:fs';
import { D, FIM, FATIAS, CASAS, sorteio, chao, meiaRua, vazio, ponto, tri, quadra, grava, contorno, meio, giro, dentro } from './horizonte_base.mjs';
import { altura, antena, torres } from './horizonte.mjs';
import { escolhe, PARQUE } from './entorno.mjs';
const ANDAR = 3.9, LONGE = 1500; // ANDAR: o mesmo número de cidade.hlsl; LONGE: onde acaba o anel de perto
const F = Array.from({ length: FATIAS * 2 }, vazio), pedaco = (x, z) => F[Math.floor(((Math.atan2(z, x) / (2 * Math.PI) + 1 + 0.5 / FATIAS) % 1) * FATIAS) % FATIAS + (Math.hypot(x, z) < LONGE ? 0 : FATIAS)];
let ale = sorteio(5); const frac = (x) => x - Math.floor(x), entre = (a, b) => a + (b - a) * ale();
/** o sorteio de cada prédio vai em 1024 passos, para o material chegar às mesmas contas daqui */
const sorte = () => (Math.floor(ale() * 1022) + 1) / 1024, escritorio = (s) => frac(s * 57.31) > 0.62, vaoDe = (s) => 2.6 + 1.6 * frac(s * 733.3);

const pontas = (P) => { const s = Math.sign(giro(P)) || 1, I = P.map((_, i) => i), T = [], X = (a, b, c) => ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * s; while (I.length > 3) { let ok = false; for (let k = 0; k < I.length; k++) { const a = I[(k + I.length - 1) % I.length], b = I[k], c = I[(k + 1) % I.length]; if (X(P[a], P[b], P[c]) <= 1e-9 || I.some((q) => q !== a && q !== b && q !== c && X(P[a], P[b], P[q]) > 0 && X(P[b], P[c], P[q]) > 0 && X(P[c], P[a], P[q]) > 0)) continue; T.push([a, b, c]); I.splice(k, 1); ok = true; break; } if (!ok) I.splice(0, 1); } T.push(I); return T; };
/** sem pontos repetidos e sempre no mesmo sentido: o material tira da normal para que lado a parede corre */
const arruma = (P) => { const Q = P.filter((p, i) => { const a = P[(i + P.length - 1) % P.length]; return Math.hypot(p[0] - a[0], p[1] - a[1]) > 0.25; }); return giro(Q) < 0 ? Q.reverse() : Q; };
const lados = (P, f) => P.forEach((a, i) => { const b = P[(i + 1) % P.length], l = Math.hypot(b[0] - a[0], b[1] - a[1]); if (l > 0.3) f(a, b, [(b[1] - a[1]) / l, 0, -(b[0] - a[0]) / l], l, i); });
/** o contorno o metros para fora (negativo: para dentro), ou nada se ele se dobrar */
const incha = (P, o) => { const T = P.length, N = P.map((a, i) => { const b = P[(i + 1) % T], l = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1; return [(b[1] - a[1]) / l, -(b[0] - a[0]) / l]; }), R = P.map((p, i) => { const a = N[(i + T - 1) % T], b = N[i], k = Math.max(0.45, 1 + a[0] * b[0] + a[1] * b[1]); return [p[0] + (a[0] + b[0]) * o / k, p[1] + (a[1] + b[1]) * o / k]; }); for (let i = 0; i < T; i++) { const a = P[i], b = P[(i + 1) % T], c = R[i], e = R[(i + 1) % T]; if ((b[0] - a[0]) * (e[0] - c[0]) + (b[1] - a[1]) * (e[1] - c[1]) <= 0) return null; } return R; };

// ---------- as peças: M = onde, pe = a altura do chão do prédio, s = o sorteio dele ----------
const parede = (M, P, y0, y1, pe, s, alto) => { let k0 = 0; const v = vaoDe(s); lados(P, (a, b, n, l) => { const K = Math.max(1, Math.round(l / v)); quadra(M, [[a, y0, 0], [b, y0, K], [b, y1, K], [a, y1, 0]].map(([p, y, u]) => ponto(M, [p[0], y, p[1]], n, k0 + u, y - pe, s, 0, alto, l / K))); k0 += K + 3; }); };
const telhado = (M, P, y, s) => { const c = meio(P), k = P.map((p) => ponto(M, [p[0], y, p[1]], [0, 1, 0], p[0] - c[0], p[1] - c[1], s, 1, 0, 0)); for (const t of pontas(P)) tri(M, k[t[0]], k[t[1]], k[t[2]]); };
/** um plano qualquer do tipo 2 */
const chapa = (M, Q, n, pe, s, tom) => quadra(M, Q.map((p, i) => ponto(M, p, n, i === 1 || i === 2 ? 1 : 0, p[1] - pe, s, 2, tom, 0)));
/** uma faixa em volta do prédio inteiro, de y0 a y1, o metros para fora: laje, cornija ou marquise */
const anel = (M, P, o, y0, y1, pe, s, tom) => { const R = incha(P, o); if (!R) return; lados(P, (a, b, n, l, i) => { const c = R[i], e = R[(i + 1) % P.length]; chapa(M, [[c[0], y0, c[1]], [e[0], y0, e[1]], [e[0], y1, e[1]], [c[0], y1, c[1]]], n, pe, s, tom); chapa(M, [[a[0], y1, a[1]], [b[0], y1, b[1]], [e[0], y1, e[1]], [c[0], y1, c[1]]], [0, 1, 0], pe, s, tom * 0.9); chapa(M, [[a[0], y0, a[1]], [b[0], y0, b[1]], [e[0], y0, e[1]], [c[0], y0, c[1]]], [0, -1, 0], pe, s, tom * 0.45); }); };
/** uma caixa encostada na parede: t = o meio dela ao longo do lado, w = largura, o = quanto sai */
const encosta = (M, a, b, n, l, t, w, o, y0, y1, pe, s, tom, tampa = true) => { const u = [(b[0] - a[0]) / l, (b[1] - a[1]) / l], p = (x, d) => [a[0] + u[0] * x + n[0] * d, a[1] + u[1] * x + n[2] * d], A = p(t - w / 2, 0), B = p(t + w / 2, 0), C = p(t + w / 2, o), E = p(t - w / 2, o), q = (i, j, m, k) => chapa(M, [[i[0], y0, i[1]], [j[0], y0, j[1]], [j[0], y1, j[1]], [i[0], y1, i[1]]], m, pe, s, tom * k); q(E, C, n, 1); q(A, E, [-u[0], 0, -u[1]], 0.85); q(C, B, [u[0], 0, u[1]], 0.85); if (tampa) { chapa(M, [[A[0], y1, A[1]], [B[0], y1, B[1]], [C[0], y1, C[1]], [E[0], y1, E[1]]], [0, 1, 0], pe, s, tom * 0.8); chapa(M, [[A[0], y0, A[1]], [B[0], y0, B[1]], [C[0], y0, C[1]], [E[0], y0, E[1]]], [0, -1, 0], pe, s, tom * 0.4); } };
const caixa = (x, z, w, l, g) => [[-w, -l], [w, -l], [w, l], [-w, l]].map(([a, b]) => [x + a * Math.cos(g) - b * Math.sin(g), z + a * Math.sin(g) + b * Math.cos(g)]);
const bloco = (M, P, y0, y1, pe, s, tom) => { P = arruma(P); lados(P, (a, b, n) => chapa(M, [[a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y1, b[1]], [a[0], y1, a[1]]], n, pe, s, tom)); const k = P.map((p) => ponto(M, [p[0], y1, p[1]], [0, 1, 0], 0, y1 - pe, s, 2, tom * 0.8, 0)); for (const t of pontas(P)) tri(M, k[t[0]], k[t[1]], k[t[2]]); };
const copa = (x, z, r, d) => { const M = pedaco(x, z), y = chao(x, z), h = r * (1.35 + 0.5 * ale()), s = sorte(), V = d < 900 ? 9 : 7, A = [[0, 0.40, 0.75], [0.16, 0.95, 0.15], [0.55, 0.90, -0.40], [0.88, 0.52, -0.85]], id = []; bloco(M, caixa(x, z, 0.2, 0.2, 0), y - 0.3, y + h * 0.62, y, s, 0.25);
  for (const [a, b, c] of A) for (let i = 0; i < V; i++) { const g = i / V * 2 * Math.PI + s * 6 + a, e = r * b * (0.78 + 0.42 * ale()), k = Math.sqrt(1 - c * c), q = [Math.cos(g) * e, h * (0.45 + 0.9 * a) + (ale() - 0.5) * 0.9, Math.sin(g) * e]; id.push(ponto(M, [x + q[0], y + q[1], z + q[2]], [Math.cos(g) * k, -c, Math.sin(g) * k], q[0] + a * 5, q[2] + q[1], s, 3, q[1], 0)); }
  const topo = ponto(M, [x, y + h * 1.4, z], [0, 1, 0], 0, h * 1.4, s, 3, h * 1.4, 0); for (let j = 0; j < A.length; j++) for (let i = 0; i < V; i++) { const a = id[j * V + i], b = id[j * V + (i + 1) % V]; if (j === A.length - 1) { tri(M, a, b, topo); continue; } const c = id[(j + 1) * V + i], e = id[(j + 1) * V + (i + 1) % V]; tri(M, a, b, e); tri(M, a, e, c); } };

/** um prédio: quanto mais perto, mais coisas saem da parede. O desenho das janelas é do material, e as peças caem nas mesmas divisões dele */
function predio(P0, alto, d) {
  const P = arruma(P0); if (P.length < 3) return; const c = meio(P), M = pedaco(...c), s = sorte(), pe = Math.min(...P.map((p) => chao(...p))), y1 = pe + alto, andares = Math.floor((alto - 1.2) / ANDAR), esc = escritorio(s), jeito = frac(s * 37.7), perto = d < 1000, medio = d < 1500, area = Math.abs(giro(P));
  let R = null, corte = y1; if (alto > 34 && d < 3200 && P.length < 9 && jeito > 0.45 && area > 160) { R = incha(P, -(1.6 + 1.4 * frac(s * 91.3))); if (R && Math.abs(giro(R)) < area * 0.35) R = null; if (R) corte = pe + ANDAR * Math.round(andares * (0.72 + 0.2 * frac(s * 17.9))); } // a cobertura recuada
  parede(M, P, pe - 4, corte, pe, s, alto); telhado(M, P, corte, s); if (R) { parede(M, R, corte, y1, pe, s, alto); telhado(M, R, y1, s); }
  const alvo = R ?? P; if (alto > 9 && d < 2400) { anel(M, alvo, 0.28, y1 - 0.35, y1 + 0.75, pe, s, 1.15); if (R) anel(M, P, 0.22, corte - 0.3, corte + 0.95, pe, s, 1.1); } // a platibanda
  if (alto > 11 && medio) {
    if (perto && alto > 14) anel(M, P, 1.3, ANDAR - 0.35 + pe, ANDAR - 0.05 + pe, pe, s, 0.9); // a marquise em cima das lojas
    const ate = Math.round((corte - pe) / ANDAR - 0.3);
    if (esc ? jeito < 0.45 : jeito < 0.3) for (let k = 2; k <= ate; k++) anel(M, P, esc ? 0.55 : 0.22, pe + k * ANDAR - 0.14, pe + k * ANDAR + 0.16, pe, s, 1.1); // uma laje por andar
    else if (esc && jeito < 0.75) lados(P, (a, b, n, l) => { const K = Math.max(1, Math.round(l / vaoDe(s))); if (l > 5) for (let k = 0; k <= K; k++) encosta(M, a, b, n, l, l * k / K, 0.24, 0.5, pe + ANDAR, corte, pe, s, 1.05, false); }); // brises de cima a baixo
    else if (!esc && alto > 16) { const L = []; lados(P, (a, b, n, l) => { if (l > 7) L.push([a, b, n, l]); }); L.sort((a, b) => b[3] - a[3]); for (const [a, b, n, l] of L.slice(0, perto ? 4 : 2)) { const K = Math.max(1, Math.round(l / vaoDe(s))), w = l / K; for (let q = 1; q < K - 0.5; q += jeito > 0.65 ? 3 : 2) for (let k = 1; k <= ate - 1; k++) encosta(M, a, b, n, l, (q + 0.5) * w, w * 0.94, 1.15, pe + k * ANDAR - 0.12, pe + k * ANDAR + 1.0, pe, s, 1.12); } } // sacadas, uma coluna sim e uma não
    else lados(P, (a, b, n, l) => { const K = Math.max(1, Math.round(l / vaoDe(s))); if (l > 6) for (let k = 0; k <= K; k += 2) encosta(M, a, b, n, l, l * Math.min(1, k / K), 0.5, 0.25, pe, corte, pe, s, 1.08, false); }); // pilares
  }
  // em cima da laje: casa de máquinas, caixa d'água e ar-condicionado
  const X = alvo.map((p) => p[0]), Z = alvo.map((p) => p[1]), x0 = Math.min(...X), x1 = Math.max(...X), z0 = Math.min(...Z), z1 = Math.max(...Z), g = Math.atan2(alvo[1][1] - alvo[0][1], alvo[1][0] - alvo[0][0]), poe = (w, l, h, tom) => { for (let v = 0; v < 8; v++) { const B = caixa(entre(x0, x1), entre(z0, z1), w, l, g); if (!B.every((p) => dentro(alvo, ...p))) continue; bloco(M, B, y1 - 0.05, y1 + h, pe, s, tom); return; } };
  if (d < 3200 && alto > 18) poe(Math.min(3.4, Math.sqrt(area) * 0.18), Math.min(2.4, Math.sqrt(area) * 0.14), 3 + 2.6 * ale(), 0.95);
  if (d < 1500 && alto > 7) for (let k = 0, n = Math.min(perto ? 7 : 3, Math.round((x1 - x0) * (z1 - z0) / 160)); k < n; k++) poe(0.8 + 1.8 * ale() * ale(), 0.6 + 0.9 * ale(), 0.7 + 1.4 * ale(), 0.5 + 0.9 * ale());
  if (antena(alto, c)) { const r = Math.max(0.15, d * 0.0004); bloco(M, caixa(c[0], c[1], r, r, 0), y1, y1 + antena(alto, c), pe, s, 0.5); }
}

/** uma casa de duas águas: x, z e g = o meio e o rumo da rua */
function casa(x, z, g, w, l, h) {
  const M = pedaco(x, z), P = arruma(caixa(x, z, w, l, g)), pe = Math.min(...P.map((p) => chao(...p))), s = sorte(), y = pe + h, sobe = Math.min(w, l) * 0.55, B = 0.45, u = [Math.cos(g), Math.sin(g)], v = [-u[1], u[0]], p = (a, b) => [x + u[0] * a + v[0] * b, z + u[1] * a + v[1] * b]; parede(M, P, pe - 3, y, pe, s, h);
  for (const q of [1, -1]) { const A = p(-w - B, q * (l + B)), E = p(w + B, q * (l + B)), c0 = p(-w - B, 0), c1 = p(w + B, 0), m = Math.hypot(l, sobe), n = [v[0] * q * sobe / m, l / m, v[1] * q * sobe / m], baixo = y - B * sobe / l; quadra(M, [[A, baixo, -w, l], [E, baixo, w, l], [c1, y + sobe, w, 0], [c0, y + sobe, -w, 0]].map(([o, alt, a, b]) => ponto(M, [o[0], alt, o[1]], n, a, b, s, 1, 1, 0))); // U2.x = 1: telha
    const e0 = p(q * w, -l), e1 = p(q * w, l), e2 = p(q * w, 0), t = [[e0, y], [e1, y], [e2, y + sobe]].map(([o, alt]) => ponto(M, [o[0], alt, o[1]], [u[0] * q, 0, u[1] * q], 0, alt - pe, s, 2, 1, 0)); tri(M, t[0], t[1], t[2]); }
}

const SAI = process.argv[2] + '/Fonte/Praca'; mkdirSync(SAI, { recursive: true });
// ---------- a planta em quadradinhos: onde já há prédio ou rua ----------
const L = CASAS + 60, RES = 2, N = Math.ceil(L * 2 / RES), G = new Uint8Array(N * N), cel = (v) => Math.floor((v + L) / RES), varre = (P, f) => { let y0 = 1e9, y1 = -1e9; for (const p of P) { y0 = Math.min(y0, p[1]); y1 = Math.max(y1, p[1]); } for (let j = Math.max(0, cel(y0)); j <= Math.min(N - 1, cel(y1)); j++) { const z = (j + 0.5) * RES - L, X = []; for (let i = 0, k = P.length - 1; i < P.length; k = i++) { const a = P[k], b = P[i]; if ((a[1] > z) !== (b[1] > z)) X.push(a[0] + (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1])); } X.sort((a, b) => a - b); for (let k = 0; k + 1 < X.length; k += 2) for (let i = Math.max(0, Math.ceil((X[k] + L) / RES - 0.5)); i <= Math.min(N - 1, Math.floor((X[k + 1] + L) / RES - 0.5)); i++) f(j * N + i); } };
const livre = (P) => { let ok = true; varre(P, (c) => { if (G[c]) ok = false; }); return ok && P.every(([x, z]) => { const i = cel(x), j = cel(z); return i >= 0 && j >= 0 && i < N && j < N && !G[j * N + i]; }); }, enche = (P, v) => varre(P, (c) => { G[c] ||= v; });
for (const q of D.predios) enche(contorno(q), 1);
for (const [w, ...v] of D.ruas) for (let i = 0; i + 3 < v.length; i += 2) { const l = Math.hypot(v[i + 2] - v[i], v[i + 3] - v[i + 1]); if (l < 0.5) continue; const h = meiaRua(w) + 2, u = [(v[i + 2] - v[i]) / l * h, (v[i + 3] - v[i + 1]) / l * h], a = [v[i], v[i + 1]], b = [v[i + 2], v[i + 3]]; enche([[a[0] - u[1], a[1] + u[0]], [b[0] - u[1], b[1] + u[0]], [b[0] + u[1], b[1] - u[0]], [a[0] + u[1], a[1] - u[0]]], 2); }
if (PARQUE) enche(PARQUE, 3);

// ---------- os prédios de verdade ----------
const { feitos: daqui } = escolhe(); let feitos = 0; for (const [k, q] of D.predios.entries()) { const P = contorno(q), d = Math.hypot(...meio(P)); if (d > FIM - 200 || daqui.has(k)) continue; predio(P, altura(q, d), d); feitos++; }

// ---------- na beira de cada rua: os postes, as árvores e as casas baixas que os dados não trazem ----------
let casas = 0, copas = 0, postes = 0; ale = sorteio(911);
for (const [w, ...v] of D.ruas) for (let i = 0; i + 3 < v.length; i += 2) {
  const a = [v[i], v[i + 1]], l = Math.hypot(v[i + 2] - a[0], v[i + 3] - a[1]); if (l < 6) continue; const u = [(v[i + 2] - a[0]) / l, (v[i + 3] - a[1]) / l], h = meiaRua(w), g = Math.atan2(u[1], u[0]), dm = Math.hypot(a[0] + u[0] * l / 2, a[1] + u[1] * l / 2); if (dm > CASAS + 200) continue;
  for (const lado of [1, -1]) {
    const p = (s, o) => [a[0] + u[0] * s - u[1] * o * lado, a[1] + u[1] * s + u[0] * o * lado];
    if (w >= 22 && dm < 1700) for (let s = 8 + 6 * ale(); s < l - 8; s += 12 + 5 * ale()) { const [x, z] = p(s, h + 1.5), d = Math.hypot(x, z), c = G[cel(z) * N + cel(x)]; if (d < 470 || c === 1 || ale() < 0.15) continue; copa(x, z, 2.2 + 1.5 * ale(), d); copas++; }
    for (let s = 5 + 9 * ale(); s < l - 6;) { const W = 4 + 3 * ale(), prof = 4.5 + 3.5 * ale(), [x, z] = p(s + W, h + 4.5 + prof), d = Math.hypot(x, z); s += W * 2 + 1.2 + (ale() < 0.2 ? 9 : 0); if (d < 500 || d > CASAS || ale() < 0.12) continue; const P = caixa(x, z, W, prof, g); if (!livre(P)) continue; enche(P, 1); casa(x, z, g, W, prof, ale() < 0.45 ? 6.3 + ale() : 3.3 + 0.7 * ale()); casas++; }
  }
  for (let s = 14; s < l - 6; s += 34) { const k = postes % 2 ? 1 : -1, x = a[0] + u[0] * s - u[1] * k * (h + 0.7), z = a[1] + u[1] * s + u[0] * k * (h + 0.7), d = Math.hypot(x, z); if (d < 505 || d > 1300) continue; const y = chao(x, z), M = pedaco(x, z), c = [x + u[1] * k * 1.1, z - u[0] * k * 1.1]; postes++; bloco(M, caixa(x, z, 0.1, 0.1, g), y - 0.3, y + 8.8, y, 0.3, 0.3); bloco(M, caixa(...c, 0.16, 1.2, g), y + 8.75, y + 8.95, y, 0.3, 0.3); }
}
// ---------- o Parque Municipal e as torres da serra ----------
if (PARQUE) { const X = PARQUE.map((p) => p[0]), Z = PARQUE.map((p) => p[1]), x0 = Math.min(...X), x1 = Math.max(...X), z0 = Math.min(...Z), z1 = Math.max(...Z), postas = []; for (let k = 0, n = 0; k < 12000 && n < 1900; k++) { const x = entre(x0, x1), z = entre(z0, z1), d = Math.hypot(x, z), r = 3 + 3.5 * ale(); if (d < 428 || !dentro(PARQUE, x, z) || Math.sin(x * 0.021 + 2) * Math.sin(z * 0.017) > 0.55 || G[cel(z) * N + cel(x)] !== 3 || postas.some((p) => Math.hypot(p[0] - x, p[1] - z) < (p[2] + r) * 0.72)) continue; postas.push([x, z, r]); copa(x, z, r, d); copas++; n++; } }
for (const [x, y, z, h] of torres()) for (const [r, a, b] of [[6, -140, h * 0.55], [3.2, h * 0.55, h]]) bloco(pedaco(x, z), caixa(x, z, r, r, 0), y + a, y + b, y, 0.3, 0.5); // o pé entra bem fundo: a malha da serra é mais grossa do que o relevo e passa abaixo dele

for (const f of readdirSync(SAI)) if (/^SM_Cidade_\d+\.glb$/.test(f)) unlinkSync(SAI + '/' + f);
let soma = 0; F.forEach((M, f) => { const nome = 'SM_Cidade_' + String(f).padStart(2, '0'), t = grava(SAI, nome, M); soma += t; console.log(nome, t, 'triângulos'); });
console.log(feitos, 'prédios,', casas, 'casas,', copas, 'árvores,', postes, 'postes,', soma, 'triângulos');

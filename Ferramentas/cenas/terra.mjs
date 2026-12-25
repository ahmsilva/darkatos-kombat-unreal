// Faz a Terra que explode (SM_Terra) e as pedras soltas dela (SM_Cascalho). Quem move os pedaços é materiais/espaco.hlsl (E.anda).
// Uso: node terra.mjs <pasta Fonte/Arena>
// Quatro camadas (crosta, manto, manto fundo e núcleo), cada uma partida em placas, e cada placa em pedaços que se encaixam sem fresta. Raio 1.
// Cada ponto sabe: U0 e U1.x = meio da placa, U1.y = sorte dela | U2 e U3.x = meio do pedaço, U3.y = sorte dele | U4.x = 0 superfície ou 1 dentro + 0,1 + 4 x distância à beira do pedaço, U4.y = distância à beira da placa
import { gravador } from '../arena/glb.mjs';
const grava = gravador(process.argv[2]); let semente = 4177; const ale = () => { semente = (semente * 16807) % 2147483647; return semente / 2147483647; };
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], vez = (a, k) => [a[0] * k, a[1] * k, a[2] * k], soma = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]], uni = (a) => vez(a, 1 / Math.hypot(...a)), cruz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], sv = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const naBola = () => { const z = ale() * 2 - 1, g = ale() * 6.2831853, r = Math.sqrt(1 - z * z); return [r * Math.cos(g), z, r * Math.sin(g)]; };
const h3 = (x, y, z) => { const s = Math.sin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453; return s - Math.floor(s); };
const n3 = (p) => { const i = p.map(Math.floor), f = p.map((x, k) => { const u = x - i[k]; return u * u * (3 - 2 * u); }), m = (a, b, t) => a + (b - a) * t, c = (x, y, z) => h3(i[0] + x, i[1] + y, i[2] + z); return m(m(m(c(0, 0, 0), c(1, 0, 0), f[0]), m(c(0, 1, 0), c(1, 1, 0), f[0]), f[1]), m(m(c(0, 0, 1), c(1, 0, 1), f[0]), m(c(0, 1, 1), c(1, 1, 1), f[0]), f[1]), f[2]); };
/** entorta tudo junto: as beiras deixam de ser retas e os vizinhos continuam encaixados. Na superfície (raio 1) só para os lados */
const torto = (p) => {
  const r = Math.hypot(...p), u = vez(p, 1 / r), d = [0, 0, 0]; for (const [f, a] of [[3.1, 0.11], [8.3, 0.05], [21, 0.024]]) for (let k = 0; k < 3; k++) d[k] += (n3([p[0] * f + k * 17.3 + 40, p[1] * f + 40 - k * 9.1, p[2] * f + 40 + k * 5.7]) - 0.5) * a;
  return vez(uni(soma(u, d)), r + (n3([u[0] * 7 + 60, u[1] * 7 + 60, u[2] * 7 + 60]) - 0.5) * 0.09 * Math.min(1, (1 - r) * 12) * Math.min(1, r * 3));
};
function icosfera(n) {
  const f = (1 + Math.sqrt(5)) / 2; let v = [[-1, f, 0], [1, f, 0], [-1, -f, 0], [1, -f, 0], [0, -1, f], [0, 1, f], [0, -1, -f], [0, 1, -f], [f, 0, -1], [f, 0, 1], [-f, 0, -1], [-f, 0, 1]].map(uni), t = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]];
  while (n--) { const m = new Map(), meio = (a, b) => { const k = a < b ? a * 1e6 + b : b * 1e6 + a; if (!m.has(k)) { m.set(k, v.length); v.push(uni(soma(v[a], v[b]))); } return m.get(k); }; t = t.flatMap(([a, b, c]) => { const x = meio(a, b), y = meio(b, c), z = meio(c, a); return [[a, x, z], [b, y, x], [c, z, y], [x, y, z]]; }); }
  return { v, t };
}
const P = [], N = [], U = [[], [], [], [], []], I = []; let pedacos = 0, volume = 0;
function camada({ r0, r1, nivel, placas, partes, paredes, fundo = true }) {
  const espalha = (n, perto) => { const L = []; let d = perto; while (L.length < n) { const p = naBola(); if (L.every((q) => dot(p, q) < Math.cos(d))) L.push(p); else d *= 0.9995; } return L; };
  const S = espalha(partes, 1.9 / Math.sqrt(partes)), Pl = espalha(placas, 1.7 / Math.sqrt(placas)), dono = S.map((s) => Pl.reduce((m, p, i) => (dot(s, p) > dot(s, Pl[m]) ? i : m), 0)), rm = (r0 + r1) / 2, sorteP = Pl.map(ale), sorteS = S.map(ale), ico = icosfera(nivel), base = pedacos; pedacos += partes;
  const meioS = S.map((s) => torto(vez(s, rm))), meioP = Pl.map((_, k) => { const L = meioS.filter((_, i) => dono[i] === k); return L.length ? vez(L.reduce(soma, [0, 0, 0]), 1 / L.length) : [0, 0, 0]; }).map((p, k) => (Math.hypot(...p) > 1e-3 ? vez(uni(p), Math.max(Math.hypot(...p), rm * 0.9)) : vez(Pl[k], rm)));
  const vizinhos = S.map((s, i) => S.map((q, j) => [dot(s, q), j]).filter((x) => x[1] !== i).sort((a, b) => b[0] - a[0]).slice(0, 60).map((x) => x[1])), planos = S.map((s, i) => vizinhos[i].map((j) => [uni(sub(s, S[j])), dono[j] !== dono[i]])), pontos = new Map();
  const ponto = (i, grupo, u, r, dentro) => { // u = direção antes de entortar
    const p = vez(u, r), chave = `${base + i}|${grupo}|${p.map((x) => Math.round(x * 2e5)).join()}`; let k = pontos.get(chave); if (k !== undefined) return k;
    let dS = 0.15, dP = 0.15; for (const [n, outra] of planos[i]) { const d = Math.max(0, dot(u, n)); if (d < dS) dS = d; if (outra && d < dP) dP = d; }
    k = P.length / 3; pontos.set(chave, k); P.push(...torto(p)); N.push(0, 0, 0); const A = meioP[dono[i]], B = meioS[i]; U[0].push(A[0], A[1]); U[1].push(A[2], sorteP[dono[i]]); U[2].push(B[0], B[1]); U[3].push(B[2], sorteS[i]); U[4].push(dentro + 0.1 + 4 * dS, dP); return k;
  };
  const tri = (a, b, c) => { if (a === b || b === c || a === c) return; I.push(a, b, c); const q = (i) => P.slice(i * 3, i * 3 + 3), A = q(a), n = cruz(sub(q(b), A), sub(q(c), A)); volume += dot(A, n) / 6; for (const i of [a, b, c]) for (let k = 0; k < 3; k++) N[i * 3 + k] += n[k]; };
  for (const t of ico.t) {
    const T = t.map((i) => ico.v[i]), c = uni(T.reduce(soma)), raio = Math.max(...T.map((p) => Math.hypot(...sub(p, c)))), D = S.map((s) => Math.hypot(...sub(s, c))), lim = Math.min(...D) + 2 * raio + 1e-6, L = D.flatMap((d, i) => (d <= lim ? [i] : []));
    for (const i of L) {
      let poli = T.map((p) => ({ p, tag: -1 })); // tag = de que vizinho é o lado que sai deste ponto
      for (const j of L) { if (j === i || !poli.length) continue; const n = sub(S[i], S[j]), novo = []; for (let k = 0; k < poli.length; k++) { const a = poli[k], b = poli[(k + 1) % poli.length], x = dot(a.p, n), y = dot(b.p, n), corte = () => uni(soma(a.p, vez(sub(b.p, a.p), x / (x - y)))); if (x >= 0) { novo.push(a); if (y < 0) novo.push({ p: corte(), tag: j }); } else if (y >= 0) novo.push({ p: corte(), tag: a.tag }); } poli = novo; }
      if (poli.length < 3) continue;
      const cima = poli.map((x) => ponto(i, 'c', x.p, r1, r1 === 1 ? 0 : 1)), baixo = fundo ? poli.map((x) => ponto(i, 'b', x.p, r0, 1)) : null; for (let k = 1; k + 1 < poli.length; k++) { tri(cima[0], cima[k], cima[k + 1]); if (baixo) tri(baixo[0], baixo[k + 1], baixo[k]); }
      poli.forEach((a, k) => { if (a.tag < 0) return; const b = poli[(k + 1) % poli.length]; for (let w = 0; w < paredes; w++) { const x = r1 + (r0 - r1) * w / paredes, y = r1 + (r0 - r1) * (w + 1) / paredes, g = 'p' + a.tag, A = ponto(i, g, a.p, x, 1), B = ponto(i, g, a.p, y, 1), C = ponto(i, g, b.p, y, 1), E = ponto(i, g, b.p, x, 1); tri(A, B, C); tri(A, C, E); } });
    }
  }
}
camada({ r0: 0.87, r1: 1, nivel: 5, placas: 54, partes: 1000, paredes: 2 });
camada({ r0: 0.58, r1: 0.87, nivel: 4, placas: 34, partes: 300, paredes: 3 });
camada({ r0: 0.3, r1: 0.58, nivel: 3, placas: 18, partes: 110, paredes: 3 });
camada({ r0: 0.02, r1: 0.3, nivel: 3, placas: 9, partes: 40, paredes: 3, fundo: false });
const geometria = (p, n, i) => { for (let k = 0; k < n.length; k += 3) { const u = Math.hypot(n[k], n[k + 1], n[k + 2]) || 1; n[k] /= u; n[k + 1] /= u; n[k + 2] /= u; } return { attributes: { position: { array: p }, normal: { array: n } }, index: { array: i } }; };
console.log('Terra:', pedacos, 'pedaços,', grava('SM_Terra', geometria(P, N, I), U), 'triângulos,', P.length / 3, 'pontos; volume', volume.toFixed(4), 'de', (4 / 3 * Math.PI).toFixed(4));

/* ---- pedras soltas: U0 e U1.x = meio de cada uma, U1.y = sorte ---- */
{
  const p = [], n = [], u = [[], []], x = [], ico = icosfera(0), QUANTAS = 3000;
  for (let i = 0; i < QUANTAS; i++) {
    const c = vez(naBola(), 0.55 + 0.45 * Math.sqrt(ale())), tam = 0.005 + 0.034 * ale() ** 5, estica = [0.6 + ale() * 0.8, 0.6 + ale() * 0.8, 0.6 + ale() * 0.8], sorte = ale(), base = p.length / 3, V = ico.v.map((q) => vez(q.map((a, k) => a * estica[k]), tam * (0.65 + 0.6 * ale())));
    for (const q of V) { p.push(...soma(c, q)); n.push(0, 0, 0); u[0].push(c[0], c[1]); u[1].push(c[2], sorte); }
    for (const t of ico.t) { x.push(...t.map((k) => base + k)); const m = cruz(sub(V[t[1]], V[t[0]]), sub(V[t[2]], V[t[0]])); for (const k of t) for (let e = 0; e < 3; e++) n[(base + k) * 3 + e] += m[e]; }
  }
  console.log('cascalho:', QUANTAS, 'pedras,', grava('SM_Cascalho', geometria(p, n, x), u), 'triângulos');
}

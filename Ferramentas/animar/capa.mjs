// Mede o corpo do Dedos em Fonte/Modelos/SK_Dedos.glb e grava Content/Dados/capa.json: a gola, presa na pele dos ombros, e o corpo
// que o pano não atravessa. Rode de novo se o modelo mudar: node Ferramentas/animar/capa.mjs
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const raiz = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const f = fs.readFileSync(path.join(raiz, 'Fonte/Modelos/SK_Dedos.glb')), n = f.readUInt32LE(12), G = JSON.parse(f.subarray(20, 20 + n)), B = f.subarray(28 + n);
const TIPO = { 5121: [1, 'readUInt8'], 5123: [2, 'readUInt16LE'], 5125: [4, 'readUInt32LE'], 5126: [4, 'readFloatLE'] }, QTD = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 };
const ler = (i) => { const a = G.accessors[i], v = G.bufferViews[a.bufferView], [t, le] = TIPO[a.componentType], q = QTD[a.type], o = (v.byteOffset ?? 0) + (a.byteOffset ?? 0), pulo = v.byteStride ?? t * q; return Array.from({ length: a.count }, (_, k) => Array.from({ length: q }, (_, c) => B[le](o + k * pulo + c * t))); };
const prim = G.meshes[0].primitives[0], nomes = G.skins[0].joints.map((i) => G.nodes[i].name);
// no Unreal, em centímetros: X é a esquerda do lutador, Y a frente, Z para cima
const P = ler(prim.attributes.POSITION).map(([x, y, z]) => [x * 100, z * 100, y * 100]), Nv = ler(prim.attributes.NORMAL).map(([x, y, z]) => [x, z, y]);
const J = ler(prim.attributes.JOINTS_0), W = ler(prim.attributes.WEIGHTS_0), I = ler(prim.indices).map((v) => v[0]);
const mais = (a, b, k = 1) => a.map((v, i) => v + b[i] * k), menos = (a, b) => a.map((v, i) => v - b[i]), dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], tam = (a) => Math.hypot(...a), uni = (a) => { const t = tam(a) || 1; return a.map((v) => v / t); }, mix = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t);
const lim = (x, a, b) => Math.min(b, Math.max(a, x)), red = (v, c = 3) => +v.toFixed(c);
const dono = P.map((_, i) => nomes[J[i][W[i].indexOf(Math.max(...W[i]))]]);

/* ---------- o corpo: bolas presas em ossos, ligadas duas a duas por um cone ---------- */
// [nome, osso, x, y, z, raio]: chute inicial do lado esquerdo; o ajuste encosta na pele. O direito é o espelho
const bolas = [
  ['ombro', 'LeftShoulder', 12, -4, 141, 10], ['omoplata', 'Spine2', 8, -7, 134, 11], ['peito', 'Spine2', 9, 3, 133, 11], ['costela', 'Spine1', 7, -5, 122, 11], ['barriga', 'Spine1', 7, 3, 122, 11],
  ['cintura', 'Spine', 7, -1, 110, 10], ['bacia', 'Hips', 8, -3, 97, 11], ['coxa', 'LeftUpLeg', 9, -3, 88, 11], ['meiacoxa', 'LeftUpLeg', 12, -2, 70, 9.5], ['joelho', 'LeftLeg', 15, -2, 50, 7.5], ['panturrilha', 'LeftLeg', 18, -5, 36, 8], ['tornozelo', 'LeftFoot', 20.5, -4, 11, 5], ['bico', 'LeftToeBase', 24, 9, 4, 4],
  ['deltoide', 'LeftArm', 21, -3, 139, 8], ['braco', 'LeftArm', 29, -5, 126, 6.5], ['cotovelo', 'LeftForeArm', 35, -5, 117, 5.5], ['punho', 'LeftHand', 45, -1, 96, 4], ['dedos', 'LeftHand', 49, 4, 87, 4.5],
].map(([nome, osso, ...v]) => ({ nome, osso, v }));
const meio = [['nuca', 'Neck', 0, -4, 149, 7], ['cabeca', 'Head', 0, 0, 167, 10.5]].map(([nome, osso, ...v]) => ({ nome, osso, v, meio: true }));
const todas = [...bolas, ...meio], idx = Object.fromEntries(todas.map((b, i) => [b.nome, i]));
const grupos = [ // o que cada pedaço do ajuste enxerga da pele
  { elos: ['ombro-omoplata', 'omoplata-costela', 'peito-barriga', 'costela-cintura', 'barriga-cintura', 'cintura-bacia', 'bacia-coxa'], ossos: /Shoulder|Spine|Hips/, solta: ['ombro', 'omoplata', 'peito', 'costela', 'barriga', 'cintura', 'bacia'] },
  { elos: ['bacia-coxa', 'coxa-meiacoxa', 'meiacoxa-joelho', 'joelho-panturrilha', 'panturrilha-tornozelo', 'tornozelo-bico'], ossos: /LeftUpLeg|LeftLeg|LeftFoot|LeftToe/, solta: ['coxa', 'meiacoxa', 'joelho', 'panturrilha', 'tornozelo', 'bico'] },
  { elos: ['ombro-deltoide', 'deltoide-braco', 'braco-cotovelo', 'cotovelo-punho', 'punho-dedos'], ossos: /LeftArm|LeftForeArm|LeftHand/, solta: ['deltoide', 'braco', 'cotovelo', 'punho', 'dedos'] },
  { elos: ['nuca-cabeca', 'cabeca-cabeca'], ossos: /Neck|Head/, solta: ['nuca', 'cabeca'] },
];
/** distância até a superfície do cone; negativa por dentro */
const cone = (p, a, b) => { const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], q = [p[0] - a[0], p[1] - a[1], p[2] - a[2]], t = lim(dot(q, d) / (dot(d, d) || 1), 0, 1); return Math.hypot(q[0] - d[0] * t, q[1] - d[1] * t, q[2] - d[2] * t) - (a[3] + (b[3] - a[3]) * t); };
const espelho = (v) => [-v[0], v[1], v[2], v[3]];
const pares = (g) => g.elos.flatMap((e) => { const [a, b] = e.split('-').map((k) => todas[idx[k]]); return [[a, b, false], ...(a.meio && b.meio ? [] : [[a, b, true]])]; });
const fora = (p, L) => { let m = 1e9; for (const [a, b, esp] of L) m = Math.min(m, cone(p, esp ? espelho(a.v) : a.v, esp ? espelho(b.v) : b.v)); return m; };
for (const g of grupos) {
  const L = pares(g), pele = P.filter((p, i) => g.ossos.test(dono[i]) && p[0] >= -0.5).filter((_, i, a) => i % Math.max(1, Math.floor(a.length / 700)) === 0);
  const erro = () => { let s = 0; for (const p of pele) { const d = fora(p, L), alvo = -0.2, e = d - alvo; s += e * e * (e > 0 ? 3 : 1) * (p[1] < -4 ? 3 : 1); } return s / pele.length; }; // pele de fora do cone pesa mais; as costas também
  let atual = erro();
  for (let passo = 2; passo > 0.04; passo *= 0.6) for (let volta = 0; volta < 5; volta++) for (const k of g.solta) { const b = todas[idx[k]]; for (let c = b.meio ? 1 : 0; c < 4; c++) for (const s of [passo, -passo]) { const era = b.v[c]; b.v[c] = era + s; const e = b.v[3] > 2 && b.v[0] >= 0 ? erro() : 1e9; if (e < atual) atual = e; else b.v[c] = era; } }
  const d = pele.map((p) => fora(p, L)), costas = pele.map((p, i) => [p, d[i]]).filter(([p]) => p[1] < -4).map(([, v]) => v).sort((a, b) => a - b), q = (k) => costas[Math.floor((costas.length - 1) * k)].toFixed(1);
  console.log(g.solta.join(' '), '| erro', Math.sqrt(atual).toFixed(2), 'cm | costas: pele passa', q(0.95), 'cm (95%), pior', q(1), ', sobra', q(0.05));
}

/* ---------- a gola: linhas do pano que andam com a pele ---------- */
const COL = 17, PRESAS = 9, FOLGA = 1.3, MINIMO = 0.9; // centímetros acima da pele, nos pontos e em qualquer lugar entre eles
const triPerto = (p) => // ponto mais perto na malha, com os pesos dos três cantos
{
  let m = 1e18, r = null;
  for (let t = 0; t < I.length; t += 3) {
    const [ia, ib, ic] = [I[t], I[t + 1], I[t + 2]], a = P[ia]; if (Math.abs(a[0] - p[0]) > 14 || Math.abs(a[1] - p[1]) > 14 || Math.abs(a[2] - p[2]) > 14) continue; if (/Head|ForeArm|Hand/.test(dono[ia])) continue;
    const b = P[ib], c = P[ic], ab = menos(b, a), ac = menos(c, a), ap = menos(p, a), d1 = dot(ab, ap), d2 = dot(ac, ap), bp = menos(p, b), d3 = dot(ab, bp), d4 = dot(ac, bp), cp = menos(p, c), d5 = dot(ab, cp), d6 = dot(ac, cp);
    let u, v; const vc = d1 * d4 - d3 * d2, vb = d5 * d2 - d1 * d6, va = d3 * d6 - d5 * d4;
    if (d1 <= 0 && d2 <= 0) [u, v] = [0, 0]; else if (d3 >= 0 && d4 <= d3) [u, v] = [1, 0]; else if (vc <= 0 && d1 >= 0 && d3 <= 0) [u, v] = [d1 / (d1 - d3), 0]; else if (d6 >= 0 && d5 <= d6) [u, v] = [0, 1]; else if (vb <= 0 && d2 >= 0 && d6 <= 0) [u, v] = [0, d2 / (d2 - d6)];
    else if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { const w = (d4 - d3) / (d4 - d3 + d5 - d6); [u, v] = [1 - w, w]; } else { const s = 1 / (va + vb + vc); [u, v] = [vb * s, vc * s]; }
    const q = [0, 1, 2].map((k) => a[k] + ab[k] * u + ac[k] * v), e = menos(p, q), d = dot(e, e); if (d < m) { m = d; r = { q, ids: [ia, ib, ic], w: [1 - u - v, u, v] }; }
  }
  return r;
};
const curva = (chaves, u) => { const x = lim(u, 0, 1) * (chaves.length - 1), i = Math.min(chaves.length - 2, Math.floor(x)), t = x - i, a = chaves[Math.max(0, i - 1)], b = chaves[i], c = chaves[i + 1], d = chaves[Math.min(chaves.length - 1, i + 2)]; return b.map((_, k) => 0.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t * t * t)); };
// meia linha, do meio das costas até a beira esquerda. A primeira contorna o pescoço e termina na clavícula; as outras passam por cima do ombro e descem as costas
const linhas = [
  [[0, -13, 150], [5, -11.5, 150.5], [10, -5, 150.5], [11.2, 1, 148.5], [11.2, 5.5, 146]],
  [[0, -15.5, 147], [6.5, -14.5, 147.5], [11, -8.5, 148], [13.2, -2, 147.5], [14, 4, 146]],
  [[0, -17, 143], [7, -16.8, 143.5], [13, -13, 144], [16.3, -6, 145.5], [17, 0.5, 145]],
  [[0, -18, 138.5], [7, -18, 138.7], [13.5, -16.5, 139], [18, -11.5, 141], [19.6, -5, 143]],
  [[0, -18, 133.7], [7, -18.2, 133.8], [13.5, -17.2, 134], [18.4, -14.4, 135.5], [20.8, -10, 138]],
];
const pontos = [];
for (let l = 0; l < PRESAS; l++) for (let k = 0; k < COL; k++) {
  const u = k / (COL - 1) * 2 - 1, s = u < 0 ? -1 : 1, c = curva(linhas.map((L) => curva(L, Math.abs(u))), l / (PRESAS - 1));
  pontos.push([c[0] * s, c[1], c[2]]);
}
const somaPesos = (ids, w) => { const m = {}; ids.forEach((v, i) => J[v].forEach((o, c) => { if (nomes[o] === 'Head') return; /* virar o rosto não puxa a gola */ const q = W[v][c] * w[i]; if (q > 0) m[nomes[o]] = (m[nomes[o]] ?? 0) + q; })); return m; };
const fecha = (m) => { const L = Object.entries(m).sort((a, b) => b[1] - a[1]).slice(0, 5), s = L.reduce((a, [, q]) => a + q, 0); return L.map(([o, q]) => [o, red(q / s)]); };
let lugar = pontos.map((p) => p.slice()), pegos;
for (let volta = 0; volta < 3; volta++) { // encosta na pele e alisa, para a gola não copiar cada músculo
  pegos = lugar.map(triPerto);
  const normal = pegos.map((r) => uni([0, 1, 2].map((c) => r.ids.reduce((s, v, i) => s + Nv[v][c] * r.w[i], 0))));
  lugar = pegos.map((r, i) => mais(r.q, normal[i], FOLGA));
  if (volta < 2) lugar = lugar.map((p, i) => { const k = i % COL, l = Math.floor(i / COL), V = []; if (k && k < COL - 1) V.push(lugar[i - 1], lugar[i + 1]); if (l && l < PRESAS - 1) V.push(lugar[i - COL], lugar[i + COL]); return V.length < 4 ? p : mix(p, V.reduce((a, b) => mais(a, b), [0, 0, 0]).map((v) => v / V.length), 0.5); });
}
// entre um ponto e outro o pano é reto e o músculo não: onde a pele furaria, os cantos sobem
const pele = (r) => uni([0, 1, 2].map((c) => r.ids.reduce((s, v, i) => s + Nv[v][c] * r.w[i], 0)));
for (let volta = 0; volta < 6; volta++) {
  let pior = 9; const sobe = lugar.map(() => null);
  for (let l = 0; l < PRESAS - 1; l++) for (let k = 0; k < COL - 1; k++) for (const [a, b] of [[0, 0.5], [0.5, 0], [0.5, 0.5], [0.25, 0.25], [0.75, 0.75], [0, 0]]) {
    const i = l * COL + k, C = [i, i + 1, i + COL, i + COL + 1], p = mix(mix(lugar[C[0]], lugar[C[1]], a), mix(lugar[C[2]], lugar[C[3]], a), b), r = triPerto(p), n = pele(r), d = dot(menos(p, r.q), n); pior = Math.min(pior, d);
    if (d < MINIMO) for (const c of C) if (!sobe[c] || sobe[c][1] < MINIMO - d) sobe[c] = [n, MINIMO - d];
  }
  console.log('gola: menor folga sobre a pele', pior.toFixed(2)); if (pior >= MINIMO - 0.02) break;
  lugar = lugar.map((p, i) => sobe[i] ? mais(p, sobe[i][0], sobe[i][1]) : p);
}
const at = (l, k) => lugar[l * COL + k], normais = lugar.map((_, i) => { const k = i % COL, l = Math.floor(i / COL), a = menos(at(l, Math.min(COL - 1, k + 1)), at(l, Math.max(0, k - 1))), b = menos(at(Math.min(PRESAS - 1, l + 1), k), at(Math.max(0, l - 1), k)), c = uni([a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]), r = pegos[i]; return dot(c, pele(r)) < 0 ? c.map((v) => -v) : c; });

// os ossos passam de um para o outro aos poucos ao longo do pano: assim ele cobre o vão entre as escápulas em vez de dobrar com elas
let mapas = pegos.map((r) => somaPesos(r.ids, r.w));
for (let volta = 0; volta < 10; volta++) mapas = mapas.map((m, i) => { const k = i % COL, l = Math.floor(i / COL), V = [[m, 2]]; if (k) V.push([mapas[i - 1], 1]); if (k < COL - 1) V.push([mapas[i + 1], 1]); if (l) V.push([mapas[i - COL], 1]); if (l < PRESAS - 1) V.push([mapas[i + COL], 1]); const S = {}, T = V.reduce((a, [, q]) => a + q, 0); for (const [x, q] of V) { const t = Object.values(x).reduce((a, b) => a + b, 0); for (const o in x) S[o] = (S[o] ?? 0) + x[o] / t * q / T; } return S; });

const comp = (l) => { let s = 0; for (let k = 1; k < COL; k++) s += tam(menos(at(l, k), at(l, k - 1))); return s; };
console.log('largura das linhas da gola:', Array.from({ length: PRESAS }, (_, l) => comp(l).toFixed(0)).join(' '), '| altura entre elas:', Array.from({ length: PRESAS - 1 }, (_, l) => tam(menos(at(l, 8), at(l + 1, 8))).toFixed(1) + '/' + tam(menos(at(l, 0), at(l + 1, 0))).toFixed(1)).join(' '));
const elos = [...new Set(grupos.flatMap((g) => g.elos))], direito = (o) => o.replace('Left', 'Right');
const saida = [], quem = {}; for (const b of todas) { quem[b.nome] = saida.length; saida.push([b.osso, ...b.v.map((v) => red(v, 2))]); if (!b.meio) { quem[b.nome + '_d'] = saida.length; saida.push([direito(b.osso), ...espelho(b.v).map((v) => red(v, 2))]); } }
const ligas = elos.flatMap((e) => { const [a, b] = e.split('-'); return [[quem[a], quem[b]], ...(todas[idx[a]].meio ? [] : [[quem[a + '_d'], quem[b + '_d']]])]; });
pegos = lugar.map(triPerto); const embaixo = () => pegos.map(pontoDaPele); // a pele logo abaixo de cada ponto, com o movimento verdadeiro dela
// as escápulas mexem mais do que os cones mostram: ali quem segura o pano são pontos da própria pele
const pontoDaPele = (r) => [r.q.map((v) => red(v, 2)), pele(r).map((v) => red(v)), ...fecha(somaPesos(r.ids, r.w))], costas = [];
for (let z = 142; z > 108; z -= 2.8) for (let x = -17.4; x <= 17.5; x += 2.9) { const r = triPerto([x, -21, z]); if (r.q[1] < -8 && Math.abs(r.q[0] - x) < 3) costas.push(pontoDaPele(r)); }
const linha = (L) => L.map((v) => JSON.stringify(v)).join(',\n');
fs.writeFileSync(path.join(raiz, 'Content/Dados/capa.json'), `{
"_leia": "Feito por Ferramentas/animar/capa.mjs a partir de SK_Dedos.glb. Em centímetros, na pose de repouso: X é a esquerda do lutador, Y a frente, Z para cima. bolas: [osso, x, y, z, raio]; elos: bolas ligadas por um cone que o pano não atravessa; gola: linha por linha, [lugar, para fora da pele, [osso, peso]...]; pele: igual à gola, para o ponto do corpo que está embaixo de cada um; costas: pontos da pele das costas, de onde o pano não passa; presas: quantas linhas a gola tem.",
"colunas": ${COL}, "presas": ${PRESAS},
"bolas": [
${linha(saida)}
],
"elos": ${JSON.stringify(ligas)},
"gola": [
${linha(lugar.map((p, i) => [p.map((v) => red(v, 2)), normais[i].map((v) => red(v)), ...fecha(mapas[i])]))}
],
"pele": [
${linha(embaixo())}
],
"costas": [
${linha(costas)}
]
}
`);

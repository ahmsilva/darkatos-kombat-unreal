// Mede o corpo do Dedos em Fonte/Modelos/SK_Dedos.glb e grava Content/Dados/capa.json: a gola, presa na pele dos ombros, e o corpo
// que o pano não atravessa. Rode de novo se o modelo mudar: node Ferramentas/animar/capa.mjs
// Para a transformação: node Ferramentas/animar/capa.mjs Soberano pasta/capa/gola.json. A gola vem da capa modelada, medida por corpo/dedos/9_capa.py, e sai em capa_soberano.json
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const raiz = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const [QUEM = 'Dedos', pronta] = process.argv.slice(2), modelada = pronta ? JSON.parse(fs.readFileSync(pronta)) : null;
const f = fs.readFileSync(path.join(raiz, `Fonte/Modelos/SK_${QUEM}.glb`)), n = f.readUInt32LE(12), G = JSON.parse(f.subarray(20, 20 + n)), B = f.subarray(28 + n);
const TIPO = { 5121: [1, 'readUInt8'], 5123: [2, 'readUInt16LE'], 5125: [4, 'readUInt32LE'], 5126: [4, 'readFloatLE'] }, QTD = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 };
const ler = (i) => { const a = G.accessors[i], v = G.bufferViews[a.bufferView], [t, le] = TIPO[a.componentType], q = QTD[a.type], o = (v.byteOffset ?? 0) + (a.byteOffset ?? 0), pulo = v.byteStride ?? t * q; return Array.from({ length: a.count }, (_, k) => Array.from({ length: q }, (_, c) => B[le](o + k * pulo + c * t))); };
const prims = G.meshes[0].primitives.filter((p) => p.material === G.meshes[0].primitives[0].material), junta = (k) => prims.flatMap((p) => ler(p.attributes[k])), nomes = G.skins[0].joints.map((i) => G.nodes[i].name);
// no Unreal, em centímetros: X é a esquerda do lutador, Y a frente, Z para cima
const P = junta('POSITION').map(([x, y, z]) => [x * 100, z * 100, y * 100]), Nv = junta('NORMAL').map(([x, y, z]) => [x, z, y]);
const J = junta('JOINTS_0'), W = junta('WEIGHTS_0'); let antes = 0; const I = prims.flatMap((p) => { const o = antes; antes += G.accessors[p.attributes.POSITION].count; return ler(p.indices).map((v) => v[0] + o); }); // 16_luz.py parte o corpo em dois: o que se mexe no rosto e o resto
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
// no Dedos o manto inteiro é costurado no traje: nasce na beira do decote, entra por baixo da faixa do peito e cobre os ombros; só atrás deles o pano fica solto
const COL = modelada?.colunas ?? 25, PRESAS = modelada?.presas ?? 9, LINHAS = modelada?.linhas ?? 42, FOLGA = 0.3, FUNDO = -0.7; // centímetros acima do traje; FUNDO: o que passa por baixo da faixa do peito
const tris = []; for (let t = 0; t < I.length; t += 3) if (!/Head|ForeArm|Hand/.test(dono[I[t]]) && P[I[t]][2] > 100) tris.push([I[t], I[t + 1], I[t + 2]]);
const vet = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
/** a pele de fora: vem de longe, no rumo -d, e para no primeiro triângulo. Procurar só o mais perto pegava as abas viradas para dentro que sobram na malha, e a gola saía embolada */
const deFora = (p, d, longe = 22) => {
  const o = mais(p, d, longe); let m = 1e9, r = null;
  for (const ids of tris) {
    const a = P[ids[0]], e1 = menos(P[ids[1]], a), e2 = menos(P[ids[2]], a), h = vet([-d[0], -d[1], -d[2]], e2), det = dot(e1, h); if (Math.abs(det) < 1e-9) continue;
    const s = menos(o, a), u = dot(s, h) / det; if (u < 0 || u > 1) continue; const q = vet(s, e1), v = -dot(d, q) / det; if (v < 0 || u + v > 1) continue;
    const t = dot(e2, q) / det; if (t > 0 && t < m && t < longe + 14) { m = t; r = { q: mais(o, d, -t), ids, w: [1 - u - v, u, v], d }; }
  }
  return r;
};
const rumoDe = ([x, y, z]) => uni([x - lim(x * 0.62, -15, 15), y + 2.5, Math.max(0, z - 136)]); // para fora do ombro e das costas, sempre liso
const curva = (chaves, u) => { const x = lim(u, 0, 1) * (chaves.length - 1), i = Math.min(chaves.length - 2, Math.floor(x)), t = x - i, a = chaves[Math.max(0, i - 1)], b = chaves[i], c = chaves[i + 1], d = chaves[Math.min(chaves.length - 1, i + 2)]; return b.map((_, k) => 0.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t * t * t)); };
// os quatro lados da metade esquerda do manto: o decote (da nuca até a faixa do peito), a beira da frente (por baixo da faixa até a ponta dela e dali por cima do ombro), onde o pano se solta, atrás, e o meio das costas
const DECOTE = [[0, -10.3, 151.4], [4.5, -10.7, 151.7], [8.5, -9, 152.3], [9.5, -5, 151.5], [8.4, -1.2, 149.1], [6.9, 1.5, 147.3], [4.5, 4, 146]];
const BEIRA = [[4.5, 4, 146], [8.8, 4.7, 145.7], [12.2, 3.9, 145.4], [14.9, -0.2, 145.7], [18.4, -4.8, 146], [20.6, -8.3, 146], [21, -11.8, 145.6]];
const SOLTA = [[0, -16.6, 146], [5, -16.8, 146], [9.5, -16.9, 146], [14.3, -16.5, 146], [18.6, -14.6, 146], [21, -11.8, 145.6]];
const MEIO = [[0, -10.3, 151.4], [0, -13.2, 150], [0, -15.3, 148.2], [0, -16.6, 146]];
// daqui em diante o pano é solto, mas descansa atrás dos ombros: uma puxada leve o chama de volta para estes lugares, senão ele escorrega para um lado só
const linhas = [
  [[0, -17.4, 141.7], [5.5, -17.8, 141.7], [10.5, -18, 141.8], [15.5, -17.6, 141.8], [20, -15.5, 141.6], [22.6, -12.4, 141.4]],
  [[0, -17.7, 137.4], [6, -18.3, 137.4], [11.5, -18.7, 137.4], [17, -18.3, 137.4], [21.5, -16, 137.3], [24, -12.8, 137.2]],
  [[0, -17.8, 133.1], [6.5, -18.6, 133.1], [12.5, -19.2, 133.1], [18.3, -18.8, 133.1], [23, -16.4, 133], [25.2, -13.2, 133]],
];
/** a mesma curva, com o passo sempre igual */
const passoIgual = (chaves) => { const N = 200, X = Array.from({ length: N + 1 }, (_, i) => curva(chaves, i / N)), S = [0]; for (let i = 1; i <= N; i++) S.push(S[i - 1] + tam(menos(X[i], X[i - 1]))); return (u) => { const q = lim(u, 0, 1) * S[N]; let i = 1; while (i < N && S[i] < q) i++; return mix(X[i - 1], X[i], (q - S[i - 1]) / (S[i] - S[i - 1] || 1)); }; };
const [oDecote, aBeira, aSolta, oMeio] = [DECOTE, BEIRA, SOLTA, MEIO].map(passoIgual);
/** s: 0 no meio das costas, 1 na beira da frente; t: 0 no decote, 1 onde o pano se solta */
const manto = (s, t) => [0, 1, 2].map((i) => (1 - t) * oDecote(s)[i] + t * aSolta(s)[i] + (1 - s) * oMeio(t)[i] + s * aBeira(t)[i] - (1 - s) * (1 - t) * DECOTE[0][i] - s * (1 - t) * BEIRA[0][i] - (1 - s) * t * SOLTA[0][i] - s * t * SOLTA.at(-1)[i]);
/** quanto o pano fica acima do traje: na beira da frente, até a ponta da faixa do peito, ele entra por baixo dela */
const liso = (a, b, x) => { const q = lim((x - a) / (b - a), 0, 1); return q * q * (3 - 2 * q); };
const folga = (s, t) => FOLGA + (FUNDO - FOLGA) * liso(0.93, 0.98, s) * (1 - liso(0.24, 0.36, t)) + 0.35 * liso(0.8, 1, t); // no fim sobra um pouco, para o pano já sair por cima da quina em que o manto esculpido acaba
const MACIAS = modelada ? 5 : linhas.length, TODAS = PRESAS + MACIAS, pontos = [];
for (let l = 0; l < TODAS; l++) for (let k = 0; k < COL; k++) {
  const u = k / (COL - 1) * 2 - 1, c = l < PRESAS ? manto(Math.abs(u), l / (PRESAS - 1)) : passoIgual(linhas[l - PRESAS] ?? linhas.at(-1))(Math.abs(u)); pontos.push([c[0] * (u < 0 ? -1 : 1), c[1], c[2]]);
}
const somaPesos = (ids, w) => { const m = {}; ids.forEach((v, i) => J[v].forEach((o, c) => { if (nomes[o] === 'Head') return; /* virar o rosto não puxa a gola */ const q = W[v][c] * w[i]; if (q > 0) m[nomes[o]] = (m[nomes[o]] ?? 0) + q; })); return m; };
const fecha = (m) => { const L = Object.entries(m).sort((a, b) => b[1] - a[1]).slice(0, 5), s = L.reduce((a, [, q]) => a + q, 0); return L.map(([o, q]) => [o, red(q / s)]); };
const chute = modelada?.grade.slice(0, TODAS * COL) ?? pontos, rumos = chute.map(rumoDe), pegos = chute.map((p, i) => deFora(p, rumos[i])); pegos.forEach((x, i) => { if (!x) pegos[i] = pegos[i + 1] ?? pegos[i - 1]; }); /* entre a gola do traje e o pescoço há um vão: ali vale a pele do vizinho */ if (pegos.some((r) => !r)) throw new Error('a gola ficou fora do corpo');
const acima = (i) => i < PRESAS * COL ? folga(Math.abs(i % COL / (COL - 1) * 2 - 1), Math.floor(i / COL) / (PRESAS - 1)) : 1.3;
let lugar = modelada ? chute : pegos.map((r, i) => mais(r.q, r.d, acima(i)));
if (!modelada) { // as linhas soltas: alisa ao longo de cada uma e só sobe, nunca entra na pele. As do manto ficam coladas
  let alto = pegos.map((r, i) => dot(menos(lugar[i], chute[i]), rumos[i])); const chao = alto.slice();
  for (let volta = 0; volta < 12; volta++) alto = alto.map((a, i) => { if (i < PRESAS * COL) return a; const k = i % COL, V = [a]; if (k) V.push(alto[i - 1]); if (k < COL - 1) V.push(alto[i + 1]); return Math.max(chao[i], V.reduce((x, y) => x + y, 0) / V.length); });
  lugar = chute.map((p, i) => mais(p, rumos[i], alto[i]));
}
const at = (l, k) => lugar[l * COL + k], normais = rumos;

// os ossos passam de um para o outro aos poucos ao longo do pano: assim ele cobre o vão entre as escápulas em vez de dobrar com elas
let mapas = pegos.map((r) => somaPesos(r.ids, r.w));
for (let volta = 0; volta < 5; volta++) mapas = mapas.map((m, i) => { const k = i % COL, l = Math.floor(i / COL), V = [[m, 2]]; if (k) V.push([mapas[i - 1], 1]); if (k < COL - 1) V.push([mapas[i + 1], 1]); if (l) V.push([mapas[i - COL], 1]); if (l < TODAS - 1) V.push([mapas[i + COL], 1]); const S = {}, T = V.reduce((a, [, q]) => a + q, 0); for (const [x, q] of V) { const t = Object.values(x).reduce((a, b) => a + b, 0); for (const o in x) S[o] = (S[o] ?? 0) + x[o] / t * q / T; } return S; });

if (!modelada) for (let i = 0; i < PRESAS * COL; i++) mapas[i] = somaPesos(pegos[i].ids, pegos[i].w); // costurado: cada ponto anda exatamente como o traje embaixo dele

const comp = (l) => { let s = 0; for (let k = 1; k < COL; k++) s += tam(menos(at(l, k), at(l, k - 1))); return s; };
console.log('largura das linhas da gola:', Array.from({ length: PRESAS }, (_, l) => comp(l).toFixed(0)).join(' '), '| altura entre elas:', Array.from({ length: PRESAS - 1 }, (_, l) => tam(menos(at(l, COL >> 1), at(l + 1, COL >> 1))).toFixed(1) + '/' + tam(menos(at(l, 0), at(l + 1, 0))).toFixed(1)).join(' '));
const elos = [...new Set(grupos.flatMap((g) => g.elos))], direito = (o) => o.replace('Left', 'Right');
const saida = [], quem = {}; for (const b of todas) { quem[b.nome] = saida.length; saida.push([b.osso, ...b.v.map((v) => red(v, 2))]); if (!b.meio) { quem[b.nome + '_d'] = saida.length; saida.push([direito(b.osso), ...espelho(b.v).map((v) => red(v, 2))]); } }
const ligas = elos.flatMap((e) => { const [a, b] = e.split('-'); return [[quem[a], quem[b]], ...(todas[idx[a]].meio ? [] : [[quem[a + '_d'], quem[b + '_d']]])]; });
const embaixo = () => pegos.slice(0, COL * PRESAS).map((r, i) => pontoDaPele(modelada ? r : { ...r, q: mais(lugar[i], r.d, -FOLGA) })); // a pele logo abaixo de cada ponto, com o movimento verdadeiro dela
// as escápulas mexem mais do que os cones mostram: ali quem segura o pano são pontos da própria pele
const pontoDaPele = (r) => [r.q.map((v) => red(v, 2)), r.d.map((v) => red(v)), ...fecha(somaPesos(r.ids, r.w))], costas = [];
for (let z = 138; z > 108; z -= 2.8) for (let x = -17.4; x <= 17.5; x += 2.9) { const r = deFora([x, -21, z], uni([x * 0.02, -1, 0]), 12); if (r && r.q[1] < -6) costas.push(pontoDaPele(r)); }
for (let x = -24; x <= 24; x += 3) for (let g = 30; g <= 150; g += 13) { const c = [x * 0.93, -3, Math.abs(x) > 15 ? 137 : 138], s = g * Math.PI / 180, d = uni([x * 0.028, Math.cos(s), Math.sin(s)]), r = deFora(c, d, 30); if (r && r.q[2] > 136 && !(Math.abs(r.q[0]) < 10 && r.q[2] > 149) && !(r.q[1] > 7 && Math.abs(r.q[0]) < 9)) costas.push(pontoDaPele(r)); } // por cima dos ombros
/* ---------- o manto desenhado: o pano segue as dobras esculpidas no traje ---------- */
// a mesma conta de UDKCapa::Desenhar, na pose de repouso: a grade fina e, em cada ponto dela, quanto o pano sai (relevo) para passar rente por cima do traje
const SUBC = 3, SUBL = 4, C2 = (COL - 1) * SUBC + 1; let fino = null;
if (!modelada) {
  const nos = PRESAS + MACIAS, Hm = Array.from({ length: COL }, (_, k) => { let s = 0; for (let l = 1; l < PRESAS; l++) s += tam(menos(at(l, k), at(l - 1, k))); return s; }).reduce((a, b) => a + b) / COL, vao = (l) => l < PRESAS - 1 ? Hm / (PRESAS - 1) : 144 / (LINHAS - PRESAS);
  const entre = (A, B, C, D, t, h0, h, h1) => B.map((_, i) => { const m = (C[i] - B[i]) / h, a = A ? ((B[i] - A[i]) / h0 * h + m * h0) / (h0 + h) : m, d = D ? ((D[i] - C[i]) / h1 * h + m * h1) / (h1 + h) : m, t2 = t * t, t3 = t2 * t; return B[i] * (2 * t3 - 3 * t2 + 1) + C[i] * (3 * t2 - 2 * t3) + h * (a * (t3 - 2 * t2 + t) + d * (t3 - t2)); });
  const L2 = (PRESAS - 1) * SUBL + 1, X = [];
  for (let y = 0; y <= L2; y++) { // uma linha a mais, já no pano solto, para a última ter para onde olhar
    const solta = y === L2, l = solta ? PRESAS - 1 : Math.min(PRESAS - 2, Math.floor(y / SUBL)), t = solta ? 0.5 : y / SUBL - l, R = Array.from({ length: COL }, (_, k) => entre(l ? at(l - 1, k) : null, at(l, k), at(l + 1, k), l + 2 < nos ? at(l + 2, k) : null, t, vao(l - 1), vao(l), vao(l + 1)));
    for (let x = 0; x < C2; x++) { const k = Math.min(COL - 2, Math.floor(x / SUBC)); X.push(entre(R[k - 1], R[k], R[k + 1], R[k + 2], x / SUBC - k, 1, 1, 1)); }
  }
  const sai = (i) => { const y = Math.floor(i / C2), x = i % C2, U = menos(X[x < C2 - 1 ? i + 1 : i], X[x ? i - 1 : i]), V = menos(X[i + C2], X[y ? i - C2 : i]); return uni(vet(V, U)); };
  let alto = [], conta = 0; const N = C2 * L2, lados = [];
  for (let i = 0; i < N; i++) { const n = lados[i] = sai(i), s = Math.abs(i % C2 / (C2 - 1) * 2 - 1), t = Math.floor(i / C2) / (L2 - 1), r = deFora(X[i], n, 2.5), d = r ? dot(menos(r.q, X[i]), n) : null; if (d === null || d < -2.5) { conta++; alto.push(0); } else alto.push(d + folga(s, t)); }
  const cru = alto.slice(); // a dobra esculpida tem quinas: o pano passa por cima delas um pouco mais macio
  for (let v = 0; v < 2; v++) { const era = alto.slice(); alto = era.map((a, i) => { const x = i % C2; let s = 2 * a, n = 2; for (const j of [x ? i - 1 : -1, x < C2 - 1 ? i + 1 : -1, i - C2, i + C2]) if (j >= 0 && j < N) { s += era[j]; n++; } return Math.max(cru[i], s / n); }); }
  fino = { relevo: alto.map((v) => red(v, 2)), manto: Hm };
  console.log('manto:', Hm.toFixed(1), 'cm em média do decote até soltar; relevo de', Math.min(...alto).toFixed(2), 'a', Math.max(...alto).toFixed(2), 'cm;', conta, 'pontos sem traje embaixo');
  if (process.env.DK_VER) fs.writeFileSync(process.env.DK_VER, JSON.stringify({ C2, pontos: X.slice(0, N).map((p, i) => mais(p, lados[i], alto[i])), lados })); // para olhar fora do jogo
}
const presos = lugar.map((p, i) => [p.map((v) => red(v, 2)), normais[i].map((v) => red(v)), ...fecha(mapas[i])]);
const linha = (L) => L.map((v) => JSON.stringify(v)).join(',\n');
fs.writeFileSync(path.join(raiz, `Content/Dados/capa${modelada ? '_' + QUEM.toLowerCase() : ''}.json`), `{
"_leia": "Feito por Ferramentas/animar/capa.mjs a partir de SK_${QUEM}.glb. Em centímetros, na pose de repouso: X é a esquerda do lutador, Y a frente, Z para cima. bolas: [osso, x, y, z, raio]; elos: bolas ligadas por um cone que o pano não atravessa; gola: linha por linha, [lugar, para fora da pele, [osso, peso]...]; ombros: as linhas seguintes, soltas, no lugar em que descansam; pele: igual à gola, para o ponto do corpo que está embaixo de cada um; costas: pontos da pele das costas, de onde o pano não passa; presas: quantas linhas a gola tem; linhas: todas as do pano; comprimento, barra e bacia: da última linha presa até a barra, largura embaixo e até o quadril${modelada ? '; malha: a capa modelada, em cima da grade' : '; manto: do decote até onde o pano se solta; relevo: por ponto do desenho do manto (subColunas e subLinhas por vão da grade), quanto o pano sai dela para seguir as dobras do traje'}.",
"colunas": ${COL}, "presas": ${PRESAS},${modelada ? ` "linhas": ${modelada.linhas}, "comprimento": ${red(modelada.comprimento, 1)}, "barra": ${red(modelada.barra, 1)}, "bacia": ${red(modelada.bacia, 1)}, "folgaGola": 0.2, "malha": "capa_${QUEM.toLowerCase()}.malha",` : ` "linhas": ${LINHAS}, "comprimento": 144, "barra": 102, "bacia": 49, "folgaGola": ${FOLGA}, "manto": ${red(fino.manto, 1)}, "subColunas": ${SUBC}, "subLinhas": ${SUBL},
"relevo": ${JSON.stringify(fino.relevo)},`}
"bolas": [
${linha(saida)}
],
"elos": ${JSON.stringify(ligas)},
"gola": [
${linha(presos.slice(0, COL * PRESAS))}
],
"ombros": [
${linha(presos.slice(COL * PRESAS))}
],
"pele": [
${linha(embaixo())}
],
"costas": [
${linha(costas)}
]
}
`);

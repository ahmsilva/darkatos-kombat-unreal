// O trânsito de Belo Horizonte em volta da Praça Sete: as faixas de verdade de cada rua, os cruzamentos com as conversões e os semáforos, os carros estacionados e os modelos leves dos seis veículos. Quem dirige é DKTransito.cpp; dentro da praça, até 270 m, mandam as regras (Regras/Carros.cpp).
// Uso: node transito.mjs <pasta do projeto>, depois de carros_reais.py: grava Content/Dados/transito.bin e, em Fonte/Praca, SM_Transito_0 a 5 e SM_Transito_Luz_0 a 5; depois, importar.py transito. As ruas são as de horizonte_dados.json e a altura do asfalto é a de horizonte.mjs: se uma mudar, rode os três.
// Metros, contados do Pirulito, y para cima. Um trecho é uma faixa de uma rua ou uma conversão dentro de um cruzamento: uma linha por onde o carro anda, e para quais ele pode seguir.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { D, TRANSITO, sorteio, chao, meiaRua, sobeRua, pedacos, vazio, ponto, tri, quadra, grava } from './horizonte_base.mjs';
const RAIZ = process.argv[2], PORTA = 270, DENTRO = 292, ale = sorteio(1907), frac = (x) => x - Math.floor(x); // PORTA: LONGE em Regras/Carros.cpp; DENTRO: daqui para o meio só as quatro avenidas têm carro
const alturaRua = (w, x, z) => { const d = Math.hypot(x, z); return d < 441 ? 0.012 : chao(x, z) + sobeRua(w, d); }, dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);

// ---------- a malha: cada rua partida nos cruzamentos ----------
const viz = new Map(), chave = (p) => p[0] + ',' + p[1], liga = (a, b, w) => { const k = chave(a); if (!viz.has(k)) viz.set(k, { p: a, l: [] }); viz.get(k).l.push({ b: chave(b), w }); };
for (const [w, ...v] of D.ruas) { if (w < 10) continue; for (let i = 0; i + 3 < v.length; i += 2) { const a = [v[i], v[i + 1]], b = [v[i + 2], v[i + 3]]; if (dist(a, b) < 0.5 || Math.min(Math.hypot(...a), Math.hypot(...b)) > TRANSITO + 400) continue; const k = viz.get(chave(a))?.l.find((q) => q.b === chave(b)); if (k) continue; liga(a, b, w); liga(b, a, w); } }
const esquina = (k) => viz.get(k).l.length !== 2, grosso = []; for (const [k, no] of viz) if (esquina(k)) for (const s of no.l) { const P = [no.p]; let de = k, vai = s.b, w = s.w, l = dist(no.p, viz.get(vai).p), soma = w * l; while (!esquina(vai) && P.length < 400) { P.push(viz.get(vai).p); const n = viz.get(vai).l.find((q) => q.b !== de) ?? viz.get(vai).l[0]; de = vai; vai = n.b; const e = dist(viz.get(de).p, viz.get(vai).p); l += e; soma += n.w * e; } P.push(viz.get(vai).p); if (k < vai || (k === vai && P.length > 2)) grosso.push({ P, w: Math.round(soma / l) }); }
/** os pontos do asfalto, os mesmos de horizonte.mjs, para o carro não afundar nem voar */
const miudo = (P, w) => { const R = []; for (let i = 0; i + 1 < P.length; i++) { const a = P[i], b = P[i + 1], N = pedacos(dist(a, b), Math.max(Math.hypot(...a), Math.hypot(...b))); for (let k = 0; k < N; k++) { const x = a[0] + (b[0] - a[0]) * k / N, z = a[1] + (b[1] - a[1]) * k / N; R.push([x, z, alturaRua(w, x, z)]); } } const u = P.at(-1); R.push([u[0], u[1], alturaRua(w, ...u)]); return R; };
const corta = (P, raio, dentroDele) => { const R = []; for (let i = 0; i < P.length; i++) { const ok = (Math.hypot(P[i][0], P[i][1]) < raio) === dentroDele; if (i && R.length && !ok) { const a = P[i - 1], b = P[i]; let u = 0, v = 1; for (let k = 0; k < 24; k++) { const m = (u + v) / 2; (Math.hypot(a[0] + (b[0] - a[0]) * m, a[1] + (b[1] - a[1]) * m) < raio) === dentroDele ? u = m : v = m; } R.push(a.map((c, e) => c + (b[e] - c) * u)); return R; } if (ok) R.push(P[i]); } return R; }; // anda a partir da primeira ponta, que tem de estar do lado certo
const nos = new Map(), noDe = (p) => { const k = Math.round(p[0]) + ',' + Math.round(p[1]); if (!nos.has(k)) nos.set(k, { p: [p[0], p[1]], fim: 0, pai: null }); return nos.get(k); }, acha = (n) => { while (n.pai) n = n.pai; return n; };
let ruas = []; for (const { P, w } of grosso) {
  const dd = P.map((p) => Math.hypot(...p)), diag = P.every((p) => Math.abs(Math.abs(p[0]) - Math.abs(p[1])) < 6), braco = diag && Math.min(...dd) < 262 && Math.max(...dd) > PORTA + 20; if (Math.min(...dd) < DENTRO && !braco) continue; let Q = miudo(P, w);
  if (braco) { if (Math.hypot(...Q[0]) < Math.hypot(...Q.at(-1))) Q.reverse(); Q = corta(Q, PORTA, false); const r = { Q, w, a: noDe(Q[0]), b: noDe(Q.at(-1)), avenida: true }; r.b.fim = 2; ruas.push(r); continue; } // as quatro avenidas da praça: b é a porta
  if (dd[0] > TRANSITO && dd.at(-1) > TRANSITO) continue; if (dd[0] > TRANSITO) Q.reverse(); const fora = Math.max(dd[0], dd.at(-1)) > TRANSITO; if (fora) Q = corta(Q, TRANSITO, true); if (Q.length < 2) continue;
  const r = { Q, w, a: noDe(Q[0]), b: noDe(Q.at(-1)), avenida: diag && Math.max(...dd) < 505 }; if (fora) r.b.fim = 1; ruas.push(r);
}
const comp = (Q) => Q.reduce((s, p, i) => i ? s + dist(p, Q[i - 1]) : 0, 0), meia = (r) => meiaRua(r.w), larga = (r) => r.w >= 28;
/** o que sobra da rua entre os dois cruzamentos */
const aparar = (Q, no, raio) => { let i = 0; while (i < Q.length && dist(Q[i], no.p) < raio) i++; if (i === 0) return Q; if (i === Q.length) return []; const a = Q[i - 1], b = Q[i]; let u = 0, v = 1; for (let k = 0; k < 20; k++) { const m = (u + v) / 2; dist([a[0] + (b[0] - a[0]) * m, a[1] + (b[1] - a[1]) * m], no.p) < raio ? u = m : v = m; } return [a.map((c, e) => c + (b[e] - c) * v), ...Q.slice(i)]; };
const rumo = (Q) => { const a = Q[0]; let b = Q[1]; for (const p of Q) if (dist(a, p) > 9) { b = p; break; } const l = dist(a, b) || 1; return [(b[0] - a[0]) / l, (b[1] - a[1]) / l]; };
for (let volta = 0; volta < 60; volta++) {
  for (const r of ruas) { r.a = acha(r.a); r.b = acha(r.b); } ruas = ruas.filter((r) => r.a !== r.b);
  for (let mudou = true; mudou;) { mudou = false; const g = new Map(); for (const r of ruas) for (const n of [r.a, r.b]) g.set(n, (g.get(n) ?? 0) + 1); ruas = ruas.filter((r) => { const ok = [r.a, r.b].every((n) => n.fim || g.get(n) > 1); if (!ok) mudou = true; return ok; }); } // beco sem saída não entra: o carro não teria para onde ir
  const em = new Map(); for (const r of ruas) for (const [n, Q] of [[r.a, r.Q], [r.b, [...r.Q].reverse()]]) { if (!em.has(n)) em.set(n, []); em.get(n).push({ r, d: rumo(Q) }); }
  const raio = (n, r) => { if (n.fim) return 0; const E = em.get(n), eu = E.find((e) => e.r === r); let m = 5; if (E.length > 2) for (const e of E) { if (e === eu) continue; const s = Math.abs(eu.d[0] * e.d[1] - eu.d[1] * e.d[0]); if (s > 0.35) m = Math.max(m, (meia(e.r) + 4 + meia(r) * Math.sqrt(1 - s * s)) / Math.max(0.6, s)); } return Math.min(40, m); };
  let junta = null; for (const r of ruas) { r.T = aparar(r.Q, r.a, raio(r.a, r)); r.T = r.T.length ? aparar([...r.T].reverse(), r.b, raio(r.b, r)).reverse() : []; const l = r.T.length < 2 ? 0 : comp(r.T); if (l < 24 && !(r.a.fim && r.b.fim) && (!junta || l < junta.l)) junta = { r, l }; }
  if (!junta) break; const { r } = junta; if (r.a.fim || r.b.fim) { if (r.a.fim === 2 || r.b.fim === 2) throw new Error('a avenida da praça ficou curta demais'); ruas = ruas.filter((q) => q !== r); continue; } const n = { p: [(r.a.p[0] + r.b.p[0]) / 2, (r.a.p[1] + r.b.p[1]) / 2], fim: 0, pai: null }; r.a.pai = n; r.b.pai = n; // dois cruzamentos colados viram um só
  if (volta === 59) ruas = ruas.filter((q) => comp(q.T) > 10);
}
ruas = ruas.filter((r) => r.T.length > 1 && comp(r.T) > 8);

// ---------- as faixas ----------
const T = [], numero = new Map(), cruz = []; const indice = (n) => { if (!numero.has(n)) { numero.set(n, cruz.length); cruz.push({ n, chega: [], sai: [] }); } return numero.get(n); };
const EIXO = [[1, -1], [-1, -1], [-1, 1], [1, 1]].map((e) => e.map((v) => v * Math.SQRT1_2)); // eixoDa, em Regras/Carros.cpp
/** quanto a pista l, contada do meio da rua, fica para a direita */
const desloca = (r, l, d, via) => { const h = meia(r); if (!larga(r)) return 3.75; if (!r.avenida) return h * (2 * l + 1) / 6; const praca = via % 2 ? [9, 14][l] : [6.2, 10.6][l], k = Math.min(1, Math.max(0, (d - 435) / 50)); return praca + (h * (2 * l + 3) / 6 - praca) * k * k * (3 - 2 * k); };
for (const r of ruas) for (const ida of [true, false]) {
  const Q = ida ? r.T : [...r.T].reverse(), de = ida ? r.a : r.b, para = ida ? r.b : r.a, u = rumo(Q), via = r.avenida ? EIXO.findIndex((e) => e[0] * u[0] + e[1] * u[1] > 0.97) : -1, n = !larga(r) ? 1 : r.avenida ? 2 : 3, ini = T.length;
  for (let l = 0; l < n; l++) {
    const P = Q.map((p, i) => { const a = Q[Math.max(0, i - 1)], b = Q[Math.min(Q.length - 1, i + 1)], c = dist(a, b) || 1, o = desloca(r, l, Math.hypot(p[0], p[1]), via); return [p[0] - (b[1] - a[1]) / c * o, p[2], p[1] + (b[0] - a[0]) / c * o]; });
    T.push({ tipo: 0, no: para.fim ? -1 : indice(para), fase: 0, porta: para.fim === 2 ? via * 2 + l : de.fim === 2 ? 16 + via * 2 + l : -1, borda: de.fim === 1 ? 1 : para.fim === 1 ? 2 : 0, v: larga(r) ? 14.5 - l : 9.5, esq: l ? ini + l - 1 : -1, dir: l < n - 1 ? ini + l + 1 : -1, P, seg: [], cede: [], r, l, n }); // porta: de 0 a 7, entra na praça por aquela via e pista; de 16 a 23, vem de lá
  }
  const ids = Array.from({ length: n }, (_, l) => ini + l); if (!para.fim) cruz[indice(para)].chega.push({ r, ids, u: rumo([...Q].reverse()).map((x) => -x) }); if (!de.fim) cruz[indice(de)].sai.push({ r, ids, u });
}

// ---------- os cruzamentos: para onde cada faixa pode ir, quem tem o verde junto e quem espera quem ----------
const corta2 = (A, B) => { for (let i = 0; i + 1 < A.length; i++) for (let j = 0; j + 1 < B.length; j++) { const a = A[i], b = A[i + 1], c = B[j], d = B[j + 1], f = (p, q, r) => (q[0] - p[0]) * (r[2] - p[2]) - (q[2] - p[2]) * (r[0] - p[0]); if (f(a, b, c) * f(a, b, d) < 0 && f(c, d, a) * f(c, d, b) < 0) return true; } return false; };
let semaforos = 0; for (const [i, c] of cruz.entries()) {
  const braços = new Set([...c.chega, ...c.sai].map((e) => e.r)).size; c.sinal = braços > 2; if (c.sinal) semaforos++; const manda = c.chega.reduce((a, b) => b.r.w > a.r.w ? b : a, c.chega[0]), feitas = []; if (!manda) continue;
  for (const e of c.chega) {
    const s = Math.abs(e.u[0] * manda.u[1] - e.u[1] * manda.u[0]), fase = c.sinal ? (s < 0.707 ? 0 : 1) : -1; for (const id of e.ids) T[id].fase = fase;
    const O = c.sai.filter((f) => f.r !== e.r).map((f) => { const g = Math.atan2(e.u[0] * f.u[1] - e.u[1] * f.u[0], e.u[0] * f.u[0] + e.u[1] * f.u[1]) * 180 / Math.PI; return { f, g, jeito: Math.abs(g) < 38 ? 0 : g > 0 ? 1 : 2 }; }), bom = O.filter((o) => Math.abs(o.g) < 150), vale = bom.length ? bom : O;
    for (const [l, id] of e.ids.entries()) {
      let M = vale.filter((o) => o.jeito === 0 || (o.jeito === 1 ? l === e.ids.length - 1 : l === 0)); if (!M.length) M = vale; // a da direita vira à direita; a do meio da rua, à esquerda; todas seguem em frente
      for (const o of M) {
        const nf = o.f.ids.length, lf = o.jeito === 1 ? nf - 1 : o.jeito === 2 ? 0 : Math.min(nf - 1, Math.round(l * (nf - 1) / Math.max(1, e.ids.length - 1)) || (e.ids.length === 1 ? nf - 1 : 0)), para = T[o.f.ids[lf]], A = T[id].P.at(-1), B = para.P[0], a = e.u, b = o.f.u, k = Math.hypot(A[0] - B[0], A[2] - B[2]), h = k * (o.jeito ? 0.5 : 0.36), N = Math.max(3, Math.min(10, Math.ceil(k / 3.5)));
        const P = Array.from({ length: N + 1 }, (_, q) => { const t = q / N, m = 1 - t, w = [m * m * m, 3 * m * m * t, 3 * m * t * t, t * t * t]; return [w[0] * A[0] + w[1] * (A[0] + a[0] * h) + w[2] * (B[0] - b[0] * h) + w[3] * B[0], A[1] + (B[1] - A[1]) * t, w[0] * A[2] + w[1] * (A[2] + a[1] * h) + w[2] * (B[2] - b[1] * h) + w[3] * B[2]]; });
        const q = T.length; T.push({ tipo: 1 + o.jeito, no: i, fase, porta: -1, borda: 0, v: o.jeito === 0 ? 13 : o.jeito === 1 ? 5.5 : 7, esq: -1, dir: -1, P, seg: [[o.f.ids[lf], 1]], cede: [] }); T[id].seg.push([q, [6, 1.5, 1][o.jeito] * (larga(o.f.r) ? 1.6 : 0.8)]); feitas.push({ q, e, jeito: o.jeito, fase });
      }
    }
  }
  for (const x of feitas) for (const y of feitas) if (x.jeito === 2 && y.jeito !== 2 && x.e !== y.e && x.fase === y.fase && corta2(T[x.q].P, T[y.q].P)) T[x.q].cede.push(y.q);
}
const mudas = T.filter((t) => !t.seg.length && t.borda !== 2 && !(t.porta >= 0 && t.porta < 8)); if (mudas.length) throw new Error(mudas.length + ' faixas sem saída');
const portas = T.filter((t) => t.porta >= 0).map((t) => t.porta).sort((a, b) => a - b); if (portas.join() !== '0,1,2,3,4,5,6,7,16,17,18,19,20,21,22,23') throw new Error('as avenidas da praça não fecham: ' + portas.join());

// ---------- os estacionados, nas ruas estreitas, dos mais perto para os mais longe ----------
const parados = [], tipoDe = (k) => k < 0.27 ? 4 : k < 0.51 ? 0 : k < 0.75 ? 1 : k < 0.91 ? 2 : 5;
for (const { P, w } of grosso) { if (w >= 28 || w < 13) continue; const Q = miudo(P, w), l = comp(Q); for (const lado of [1, -1]) for (let s = 21; s < l - 21; s += 6.3) { if (ale() > 0.62) continue; let r = s, i = 1; while (i < Q.length - 1 && r > dist(Q[i - 1], Q[i])) r -= dist(Q[i - 1], Q[i++]); const a = Q[i - 1], b = Q[i], c = dist(a, b) || 1, t = r / c, u = [(b[0] - a[0]) / c, (b[1] - a[1]) / c], o = (6.25 + 0.15 * ale()) * lado, x = a[0] + (b[0] - a[0]) * t - u[1] * o, z = a[1] + (b[1] - a[1]) * t + u[0] * o, d = Math.hypot(x, z); if (d < DENTRO || d > 950) continue; const torto = (ale() - 0.5) * 0.05, e = [u[0] * lado - u[1] * torto, (b[2] - a[2]) / c * lado, u[1] * lado + u[0] * torto]; parados.push({ d, v: [x, a[2] + (b[2] - a[2]) * t, z, ...e], tipo: tipoDe(ale()), cor: Math.floor(ale() * 1000) }); } }
parados.sort((a, b) => a.d - b.d);

const bytes = [Buffer.from('DKT1')], f32 = (...v) => bytes.push(Buffer.from(new Float32Array(v).buffer)), i32 = (...v) => bytes.push(Buffer.from(new Int32Array(v).buffer));
i32(cruz.length); for (const c of cruz) f32(frac(Math.hypot(...c.n.p) / 620)); // a onda verde: o sinal seguinte abre quando o pelotão chega
i32(T.length); for (const t of T) { i32(t.tipo, t.no, t.fase, t.porta, t.borda, t.esq, t.dir); f32(t.v); i32(t.P.length); f32(...t.P.flat()); i32(t.seg.length); for (const [q, p] of t.seg) { i32(q); f32(p); } i32(t.cede.length, ...t.cede); }
i32(parados.length); for (const p of parados) { f32(...p.v); i32(p.tipo, p.cor); }
const tudo = Buffer.concat(bytes); if (T.some((t) => t.P.flat().some((x) => !isFinite(x)))) throw new Error('número inválido'); writeFileSync(RAIZ + '/Content/Dados/transito.bin', tudo);
console.log(ruas.length, 'ruas,', T.filter((t) => !t.tipo).length, 'faixas,', T.filter((t) => t.tipo).length, 'conversões,', cruz.length, 'cruzamentos,', semaforos, 'com semáforo,', (T.filter((t) => !t.tipo).reduce((s, t) => s + comp(t.P.map((p) => [p[0], p[2]])), 0) / 1000).toFixed(1), 'km de faixa,', parados.length, 'estacionados,', (tudo.length / 1e6).toFixed(2), 'MB');

// ---------- os modelos leves: sem o lado de dentro, com a sombra do chão já no modelo; e as luzes de cada um ----------
// SM_Transito: os mesmos pares de números de carros_reais.py, e parte 8 = a sombra. SM_Transito_Luz: U0 = de -1 a 1 em cada mancha; U1 = (o que é: 0 clarão no asfalto, 1 vermelho no asfalto, 2 farol, 3 lanterna, 4 seta; tamanho em metros); U2 = (para que lado a seta pisca, 0). Ferramentas/materiais/transito.hlsl e transito_luz.hlsl
const SAI = RAIZ + '/Fonte/Praca'; mkdirSync(SAI, { recursive: true });
for (let n = 0; n < 6; n++) {
  const b = readFileSync(RAIZ + `/Fonte/Carros/SM_Carro_${n}.glb`), j = b.readUInt32LE(12), G = JSON.parse(b.subarray(20, 20 + j)), pr = G.meshes[0].primitives[0], le = (i) => { const A = G.accessors[i], v = G.bufferViews[A.bufferView], t = { SCALAR: 1, VEC2: 2, VEC3: 3 }[A.type], c = { 5126: Float32Array, 5125: Uint32Array, 5123: Uint16Array }[A.componentType], o = b.byteOffset + 28 + j + (v.byteOffset ?? 0) + (A.byteOffset ?? 0); return new c(b.buffer.slice(o, o + A.count * t * c.BYTES_PER_ELEMENT)); };
  const P = le(pr.attributes.POSITION), N = le(pr.attributes.NORMAL), U = [0, 1, 2, 3].map((i) => le(pr.attributes['TEXCOORD_' + i])), I = le(pr.indices), M = { ...vazio(), u3: [] }, novo = new Map(); let x0 = 1e9, x1 = -1e9, y0 = 1e9, z1 = 0; const luz = { 5: [], 6: [] };
  for (let i = 0; i < P.length; i += 3) { x0 = Math.min(x0, P[i]); x1 = Math.max(x1, P[i]); y0 = Math.min(y0, P[i + 1]); z1 = Math.max(z1, Math.abs(P[i + 2])); }
  for (let i = 0; i < I.length; i += 3) { const p = Math.round(U[1][I[i] * 2 + 1]); if (p === 3) continue; for (let k = 0; k < 3; k++) { const v = I[i + k]; if (!novo.has(v)) { novo.set(v, M.pos.length / 3); M.pos.push(...P.subarray(v * 3, v * 3 + 3)); M.nor.push(...N.subarray(v * 3, v * 3 + 3)); [M.u0, M.u1, M.u2, M.u3].forEach((u, e) => u.push(U[e][v * 2], U[e][v * 2 + 1])); if (luz[p]) luz[p].push([P[v * 3], P[v * 3 + 1], P[v * 3 + 2]]); } M.idx.push(novo.get(v)); } }
  { const a = x0 * 0.97, e = x1 * 0.97, z = z1 * 0.94, q = [[a, -z], [e, -z], [e, z], [a, z]].map(([x, w]) => { M.u3.push(0, 0); return ponto(M, [x, y0 + 0.025, w], [0, 1, 0], x, 0, w, 8, 0, -1); }); quadra(M, q); }
  const L = vazio(), chapa = (x0, x1, z, tipo) => quadra(L, [[x0, -z, 0, -1], [x1, -z, 1, -1], [x1, z, 1, 1], [x0, z, 0, 1]].map(([x, w, u, v]) => ponto(L, [x, y0 + 0.07, w], [0, 1, 0], u, v, tipo, 0, 0, 0))), halo = (x, y, z, f, tipo, r, seta = 0) => quadra(L, [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([u, v]) => ponto(L, [x + f * 0.05, y + v * 0.02, z + u * 0.02], [f, 0, 0], u, v, tipo, r, seta, 0)));
  const onde = (V, f) => { const W = V.filter((p) => p[0] * f > 0 && Math.abs(p[2]) > z1 * 0.35); const S = W.length ? W : [[f > 0 ? x1 : x0, y0 + (n === 3 ? 0.8 : 0.65), z1 * 0.72]]; const m = [0, 1, 2].map((e) => S.reduce((s, p) => s + (e === 2 ? Math.abs(p[2]) : p[e]), 0) / S.length); return [f > 0 ? Math.max(...S.map((p) => p[0])) : Math.min(...S.map((p) => p[0])), m[1], m[2]]; }, fr = onde(luz[5], 1), tr = onde(luz[6], -1);
  chapa(fr[0] - 0.1, fr[0] + 15, 3.6, 0); chapa(tr[0] + 0.1, tr[0] - 3.4, 1.9, 1); for (const s of [1, -1]) { halo(fr[0], fr[1], fr[2] * s, 1, 2, 0.34); halo(tr[0], tr[1], tr[2] * s, -1, 3, 0.26); halo(fr[0] - 0.05, fr[1], (fr[2] + 0.1) * s, 1, 4, 0.17, s); halo(tr[0] + 0.05, tr[1], (tr[2] + 0.06) * s, -1, 4, 0.17, s); }
  const t = grava(SAI, 'SM_Transito_' + n, M); grava(SAI, 'SM_Transito_Luz_' + n, L); console.log('SM_Transito_' + n, t, 'triângulos; farol', fr.map((x) => x.toFixed(2)).join(), 'lanterna', tr.map((x) => x.toFixed(2)).join(), 'chão', y0.toFixed(2));
}

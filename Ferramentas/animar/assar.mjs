// Roda as poses e golpes do jogo original quadro a quadro e grava tudo como animação comum dentro do .glb do lutador.
// Uso: JOGO=<pasta do jogo> node assar.mjs <dedos|marcao|boris> <modelo com as texturas certas .glb> <saida.glb>
// Quem tem espada ganha dois ossos a mais: EspadaMao (lugar dela na mão) e Bainha (na cintura).
import { JOGO } from './gancho.mjs';
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import { pathToFileURL } from 'node:url';
const do_jogo = (f) => import(pathToFileURL(JOGO + '/' + f).href);
const T = await import('three'), { Corpo, duracao } = await do_jogo('src/modelo.js'), { Lutador, INVESTIDA } = await do_jogo('src/lutador.js'), { TODOS } = await do_jogo('src/golpes.js'), { PERSONAGENS } = await do_jogo('src/personagens.js');
const [, , QUEM, ENTRA, SAI] = process.argv, FPS = 60, H = 1 / FPS;

/* ---- glb ---- */
const lerGlb = (f) => { const b = fs.readFileSync(f), n = b.readUInt32LE(12); return { j: JSON.parse(b.subarray(20, 20 + n)), bin: b.subarray(28 + n, 28 + n + b.readUInt32LE(20 + n)) }; };
const gravarGlb = (f, j, bin) => { let t = Buffer.from(JSON.stringify(j)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); bin = Buffer.concat([bin, Buffer.alloc((4 - bin.length % 4) % 4)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + bin.length, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(bin.length, 0); d.writeUInt32LE(0x004e4942, 4); fs.writeFileSync(f, Buffer.concat([c, t, d, bin])); };
let { j: G, bin } = lerGlb(ENTRA);
if (G.animations?.length) { // tira as animações de uma gravação anterior, que ficam sempre no fim
  const a0 = Math.min(...G.animations.flatMap((a) => a.samplers.flatMap((x) => [x.input, x.output]))), v0 = Math.min(...G.accessors.slice(a0).map((a) => a.bufferView));
  bin = bin.subarray(0, G.bufferViews[v0].byteOffset); G.accessors.length = a0; G.bufferViews.length = v0; G.animations = []; G.buffers = [{ byteLength: bin.length }];
}
// cópia sem texturas, só para o esqueleto abrir no Node
const leve = structuredClone(G); leve.materials = [{ name: 'x' }]; delete leve.textures; delete leve.images; for (const m of leve.meshes) for (const p of m.primitives) p.material = 0;
const tmp = path.join(os.tmpdir(), QUEM + '-esqueleto.glb'); gravarGlb(tmp, leve, bin);

/* ---- lutador sem tela ---- */
const cfg = { ...PERSONAGENS.find((p) => p.id === QUEM), modelo: pathToFileURL(tmp).href, capa: null };
const pod = cfg.poderes, EXTRAS = cfg.espada ? [['EspadaMao', 'RightHand'], ['Bainha', 'Hips']] : [], nada = new Proxy(() => {}, { get: () => nada, apply: () => nada });
/** lugar da espada na mão e da bainha em relação aos ossos do modelo */
function extras(c) {
  if (!EXTRAS.length) return []; c.raiz.updateMatrixWorld(true); const mao = new T.Object3D(); mao.position.set(0, -0.055, 0.012); mao.rotation.x = c.espada.fioAtual * Math.PI / 180; mao.updateMatrix();
  return [c.ancora('handR').matrixWorld.clone().multiply(mao.matrix), c.espada.b.matrixWorld].map((m, i) => { const p = new T.Vector3(), q = new T.Quaternion(); c.glb.ossos[i ? 'hips' : 'handR'].matrixWorld.clone().invert().multiply(m).decompose(p, q, new T.Vector3()); return { p, q }; });
}
async function novo() {
  const c = await new Corpo(cfg).montar(); if (!c.glb?.rig) throw new Error('o esqueleto não abriu: ' + c.aviso);
  const V = (x = 0, y = 0, z = 0) => new T.Vector3(x, y, z), l = Object.create(Lutador.prototype);
  Object.assign(l, { cfg, corpo: c, pod, corR: cfg.corRaio || cfg.cor, rastro: { passo() {} }, jogo: { gelo: 0, l: [], fx: nada }, pos: V(), vel: V(), dir: V(0, 0, 1), d3: V(0, 0, 1), mexe: V(), dist: 3, vida: 1000, t: 0, tRajada: 9, estado: 'livre', golpe: null, aprox: 0, tPouso: 9, alvo: { t: 0 } }); return l;
}
if (EXTRAS.length && !G.nodes.some((n) => n.name === 'Bainha')) {
  const l = await novo(); l.desenhar(0, 0); l.desenhar(H, 0); const E = extras(l.corpo), pele = G.skins[0], pai = new Map(G.nodes.flatMap((n, i) => (n.children || []).map((f) => [f, i])));
  const mundo = (i) => { const n = G.nodes[i], m = new T.Matrix4().compose(new T.Vector3(...(n.translation || [0, 0, 0])), new T.Quaternion(...(n.rotation || [0, 0, 0, 1])), new T.Vector3(...(n.scale || [1, 1, 1]))); return pai.has(i) ? mundo(pai.get(i)).multiply(m) : m; };
  const ac = G.accessors[pele.inverseBindMatrices], vi = G.bufferViews[ac.bufferView], o = (vi.byteOffset || 0) + (ac.byteOffset || 0), partes = [bin.subarray(0, G.buffers[0].byteLength), Buffer.alloc((4 - G.buffers[0].byteLength % 4) % 4), bin.subarray(o, o + ac.count * 64)], ini = partes[0].length + partes[1].length;
  EXTRAS.forEach(([nome, dono], k) => { const d = G.nodes.findIndex((n) => n.name === dono), i = G.nodes.push({ name: nome, translation: E[k].p.toArray(), rotation: E[k].q.toArray() }) - 1; (G.nodes[d].children ||= []).push(i); pai.set(i, d); pele.joints.push(i); partes.push(Buffer.from(Float32Array.from(mundo(i).invert().elements).buffer)); });
  pele.inverseBindMatrices = G.accessors.push({ bufferView: G.bufferViews.push({ buffer: 0, byteOffset: ini, byteLength: pele.joints.length * 64 }) - 1, componentType: 5126, count: pele.joints.length, type: 'MAT4' }) - 1; bin = Buffer.concat(partes); G.buffers = [{ byteLength: bin.length }];
}
const OSSOS = new Map(G.nodes.map((n, i) => [n.name, i])), clipes = [];
/** aquece `antes` segundos e grava `dur`; passo(l, t, h) muda o estado a cada quadro; vinha(l) = estado antes de começar */
async function gravar(nome, dur, { ini, antes = 1, passo, laco = false, extra = {}, vinha }) {
  const l = await novo(), n = Math.round(dur * FPS), h = dur / n, ossos = l.corpo.glb.rig.lista.filter((x) => OSSOS.has(x.o.name) && x.o.isBone), hips = l.corpo.glb.rig.hips; let tempo = 0;
  l.pos.y = extra.ar ? 6 : 0; const nA = Math.round(antes / h); if (laco) ini?.(l); else vinha?.(l);
  for (let i = -nA; i < 0; i++) { tempo = i * h; if (laco || extra.corrido) passo?.(l, tempo, h); l.t += h; l.desenhar(h, tempo); }
  if (!laco) { l.t = 0; ini?.(l); }
  const q = ossos.map(() => []), p = [], ex = EXTRAS.map(() => ({ q: [], p: [] })); const igual = (a, v) => { const u = v.length - 4; if (u >= 0 && a[0] * v[u] + a[1] * v[u + 1] + a[2] * v[u + 2] + a[3] * v[u + 3] < 0) for (let z = 0; z < 4; z++) a[z] = -a[z]; v.push(...a); };
  for (let i = 0; i <= n; i++) { // o quadro 0 já é a pose de saída
    if (i || !laco) { if (i) { tempo += h; l.t += h; } passo?.(l, tempo, h); l.desenhar(i ? h : 0, tempo); }
    ossos.forEach((x, k) => igual(x.o.quaternion.toArray(), q[k])); p.push(...hips.position.toArray()); extras(l.corpo).forEach((e, k) => { igual(e.q.toArray(), ex[k].q); ex[k].p.push(...e.p.toArray()); });
  }
  let salto = 0; if (laco) ossos.forEach((x, k) => { const v = q[k], e = v.length - 4, d = Math.abs(v[0] * v[e] + v[1] * v[e + 1] + v[2] * v[e + 2] + v[3] * v[e + 3]); salto = Math.max(salto, 2 * Math.acos(Math.min(1, d)) * 57.3); for (let z = 0; z < 4; z++) v[e + z] = v[z]; });
  if ([...p, ...q.flat(), ...ex.flatMap((e) => [...e.p, ...e.q])].some((x) => !Number.isFinite(x))) throw new Error('número inválido em ' + nome);
  clipes.push({ nome, dur, n: n + 1, ossos: ossos.map((x) => OSSOS.get(x.o.name)), q, p, hips: OSSOS.get(hips.name), ex, laco, salto });
}
const anda = (v) => (l, t, h) => { l.mexe.set(v[0], v[1], v[2]); l.vel.set(-v[0], v[1], v[2]); l.pos.x -= v[0] * h; l.pos.z += v[2] * h; };
const livre = (l) => { l.estado = 'livre'; }, est = (e, mais) => (l) => { l.estado = e; l.t = 0; Object.assign(l, mais); };
const PI2 = Math.PI * 2;

/* ---- movimento ---- */
await gravar('Guarda', PI2 / 1.7, { laco: true, antes: 2, ini: livre });
if (pod.heroi) await gravar('Pose_Heroi', PI2 / 1.7, { laco: true, antes: 2, ini: (l) => { l.dist = 12; } });
if (cfg.repouso || cfg.postura) { const d = cfg.postura ? duracao(cfg.postura) : PI2 / 1.7; await gravar('Repouso', d, { laco: true, antes: Math.ceil(3 / d) * d, ini: (l) => { l.dist = 12; } }); }
if (cfg.repouso) await gravar('Vitoria', 2, { ini: (l) => { l.estado = 'vitoria'; } });
// andar em cada direção: D e E são direita e esquerda, o número é o ângulo do quadril
for (const [nome, v, clipe, frente] of [['Trote', 7.3, 'Jog_Fwd_Loop', 1], ['Trote_Tras', 7.3, 'Jog_Fwd_Loop', -1], ['Corrida', 13, 'Sprint_Loop', 1]]) for (const g of [0, 40, 80, -40, -80]) {
  if (frente < 0 && Math.abs(g) === 80) continue;
  const d = duracao(clipe) * 9.5 / v, r = g * Math.PI / 180; await gravar(nome + (g ? (g > 0 ? '_D' : '_E') + Math.abs(g) : ''), d, { laco: true, antes: d * 3, ini: livre, passo: anda([Math.sin(r) * v, 0, Math.cos(r) * v * frente]) });
}
await gravar('Pousa', 0.5, { antes: 0.5, ini: (l) => { l.tPouso = 0; }, passo: () => {} });
const ar = { ar: true };
await gravar('Voo_Parado', PI2 / 2.4, { laco: true, antes: 2.7, ini: livre, extra: ar });
for (const [n, v] of [['Frente', [0, 0, 13]], ['Tras', [0, 0, -13]], ['Direita', [13, 0, 0]], ['Esquerda', [-13, 0, 0]], ['Sobe', [0, 13, 0]], ['Desce', [0, -13, 0]]]) await gravar('Voo_' + n, PI2 / 2.4, { laco: true, antes: 2.7, ini: livre, extra: ar, passo: (l) => { l.mexe.set(...v); } });
for (const [n, v] of [['Rapido', [0, 0, 40]], ['Rapido_Tras', [0, 0, -40]], ['Rapido_Direita', [40, 0, 0]], ['Rapido_Esquerda', [-40, 0, 0]]]) await gravar('Voo_' + n, PI2 / 0.9, { laco: true, antes: 7, ini: livre, extra: ar, passo: (l) => { l.dashing = true; l.mexe.set(...v); } });
// quem não voa em pose de herói corre pelo chão deitado, e aí o corpo encosta no chão
if (!pod.heroi) for (const [n, v] of [['', [0, 0, 40]], ['_Tras', [0, 0, -40]], ['_Direita', [40, 0, 0]], ['_Esquerda', [-40, 0, 0]]]) await gravar('Chao_Rapido' + n, PI2 / 0.9, { laco: true, antes: 7, ini: livre, passo: (l) => { l.dashing = true; l.mexe.set(...v); } });
if (!pod.olhos) for (const no of [false, true]) for (const [n, m, g] of [['Rajada_D', true, false], ['Rajada_E', false, false], ...(pod.fogo ? [['Lanca_Fogo', true, true]] : [])]) await gravar((no ? 'Ar_' : '') + n, 0.3, { laco: true, ini: livre, extra: { ar: no }, passo: (l) => { Object.assign(l, { tRajada: 0, maoAlt: m, grande: g }); } });
if (pod.fogo) await gravar('Junta_Fogo', 0.5, { laco: true, ini: est('bola') });
if (pod.trovao) {
  const g = (fase) => (l) => { l.estado = 'trovao'; l.golpeT = { fase, t: 0, dir: new T.Vector3(0, 0, 1) }; };
  await gravar('Trovao_Prepara', 0.4, { ini: g(0) }); await gravar('Trovao_Corre', 0.3, { laco: true, ini: g(1) }); await gravar('Trovao_Corta', 0.6, { vinha: g(1), antes: 0.4, ini: g(2), passo: (l) => { l.golpeT.t = l.t; } });
}
if (pod.agarrao) { await gravar('Agarra', 0.6, { ini: est('agarrar') }); await gravar('Agarrando', 1.35, { antes: 0.4, vinha: est('agarrar'), ini: est('agarrando') }); }
for (const [n, a] of [['Alta', 1], ['Baixa', -1]]) await gravar('Defesa_' + n, 1, { laco: true, ini: est('defesa', { altGuarda: a }) });
await gravar('Percepcao', PI2, { laco: true, ini: est('percepcao') });
await gravar('Segura', PI2 / 70 * 4, { laco: true, ini: est('segurando') });
const parado = (e, t) => ({ laco: true, ini: est(e), passo: (l) => { l.t = t; } });
if (pod.sopro) { await gravar('Inspira', 0.32, { ini: est('sopro') }); await gravar('Sopra', 0.5, parado('sopro', 0.6)); }
await gravar('Especial_Carga', PI2 / 60 * 4, parado('especial', 0.4));
await gravar('Preso', PI2 / 11, { ...parado('preso', 0.5), extra: ar });
await gravar('Defesa', 1, { laco: true, ini: est('defesa', { altGuarda: 0 }) });
await gravar('Carrega_Ki', PI2 / 5.5, { laco: true, ini: est('ki') });
await gravar('Raio_Carga', PI2 / 6, { laco: true, antes: 1.05, ini: est('raio', { raio: { fase: 'carga', dir: new T.Vector3(0, 0, 1) } }) });
await gravar('Raio_Fogo', PI2 / 6, { laco: true, antes: 1.05, ini: est('raio', { raio: { fase: 'fogo', dir: new T.Vector3(0, 0, 1) } }) });

/* ---- golpes: no chão e no ar, com o nome que têm em golpes.json ---- */
const { estilos: { [cfg.golpes]: E } } = JSON.parse(fs.readFileSync(new URL('../../Content/Dados/golpes.json', import.meta.url))), VOLTA = 0.28, usados = new Set();
const catar = (x) => { if (typeof x === 'string') { if (TODOS[x]) usados.add(x); } else if (x) for (const k in x) if (!['nome', 'cmd', 'nomes'].includes(k)) catar(x[k]); }; catar(E);
for (const [id, g] of [...[...usados].map((k) => [k, TODOS[k]]), ...(pod.investida ? [['investida', INVESTIDA]] : [])])
  for (const no of [false, true]) await gravar((no ? 'Ar_' : 'Golpe_') + id, g.dur + VOLTA, { antes: 1.5, extra: { ar: no }, ini: (l) => { l.estado = 'ataque'; l.golpe = g; l.golpeNovo = true; }, passo: (l) => { if (l.estado === 'ataque' && l.t >= g.dur) livre(l); } });

/* ---- quem apanha ---- */
const apanha = (zona, torce, varre, forca = 1) => (l) => { Object.assign(l, { estado: 'atingido', t: 0, zona, torce, varre, atordoado: 0.5 }); l.corpo.baque.bate(zona, torce, forca); };
for (const [n, z, t, v] of [['Cabeca_E', 'cabeca', 1, false], ['Cabeca_D', 'cabeca', -1, false], ['Rosto_E', 'cabeca', 1, true], ['Rosto_D', 'cabeca', -1, true], ['Corpo_E', 'corpo', 1, false], ['Corpo_D', 'corpo', -1, false], ['Perna_E', 'perna', 1, false], ['Perna_D', 'perna', -1, false]]) await gravar('Apanha_' + n, 0.6, { ini: apanha(z, t, v), passo: (l) => { if (l.t > 0.5) livre(l); } });
await gravar('Bloqueia', 0.4, { antes: 0.6, ini: (l) => { Object.assign(l, { estado: 'defesa', altGuarda: 0 }); l.corpo.baque.bate('guarda', 1, 1); } });
await gravar('Arremessado', 0.7, { ini: (l) => { Object.assign(l, { estado: 'arremessado', zona: 'cabeca', torce: 1 }); l.corpo.baque.bate('cabeca', 1, 1.7); l.pos.y = 3; }, passo: () => {} });
await gravar('Arremessado_Laco', PI2 / 9, { laco: true, antes: PI2 / 9 * 3, extra: ar, ini: est('arremessado', { vel: new T.Vector3(0, 0, -30) }) });
await gravar('Caido', 1, { laco: true, antes: 1.2, ini: est('caido', { vida: 0 }) });
await gravar('Levanta', 0.95, { ini: est('caido'), antes: 0.1, passo: () => {} });

/* ---- cenas: a cena roda de verdade, sem tela, e o corpo copia a pose de cada passo. O relógio do clipe é o Cena::relogio das regras ---- */
process.env.CONTAS_NORMAIS = '1'; const { novaLuta } = await import('../comparar/original.mjs'), { pedras: PEDRAS } = JSON.parse(fs.readFileSync(new URL('../../Content/Dados/regras.json', import.meta.url)));
const MAIS = 7, ehFinal = (c) => c.roteiro.at(-1).dur === Infinity; // segundos gravados do último trecho das cenas finais; depois disso todos estão parados
function encena(p1, p2, mata) {
  const L = novaLuta({ p1, p2, nivel: mata ? 'normal' : 'treino', rounds: 1, tempo: 60, demo: 0, semente: 1, pedras: PEDRAS }); for (let i = 0; i < 130; i++) L.quadro(H); L.tecla('@cena' + (mata ? 300 : 1000) + ',0,0', 1); const c = L.jogo.cine;
  L.anda = () => { const t = c.t, i = c.i, r = c.roteiro; for (let n = 0; L.jogo.cine === c && c.t === t && c.i === i && c.roteiro === r; n++) { if (n > 60) throw new Error('a cena parou'); L.quadro(H); } return L.jogo.cine === c; }; L.c = c; return L;
}
for (const p of PERSONAGENS) for (const mata of [false, true]) {
  const M = encena(p.id, QUEM, mata); let especial = 0, primeiro = 0, final = 0; // passos do especial antes da troca, do primeiro trecho do final e até a hora de parar
  if (mata) { while (!ehFinal(M.c)) { M.anda(); especial++; } while (M.c.i < M.c.roteiro.length - 1) { M.anda(); final++; if (!M.c.i) primeiro = final; } final += MAIS * FPS; } else while (M.anda()) final++;
  for (const lado of p.id === QUEM ? [0, 1] : [1]) {
    const dura = lado && mata && p.especial.cena !== 'tempestade' ? primeiro : final, L = encena(p.id, QUEM, mata), F = lado ? L.b : L.a; let vez = 0;
    await gravar((lado ? 'Cena_Vitima_' + p.especial.cena : 'Cena_' + p.especial.cena) + (mata ? '_Final' : ''), dura * H, { antes: especial * H, extra: { corrido: mata }, vinha: est(lado ? 'livre' : 'especial', { t: 0.9 }),
      passo: (l) => { if (vez++ !== especial) L.anda(); l.estado = F.estado; l.cine = F.cine; l.t = F.t; l.pos.copy(F.pos); l.dir.copy(F.dir); } });
    const c = clipes.at(-1), u = Math.max(...c.q.map((v) => { const n = v.length - 4, m = n - 60; return 2 * Math.acos(Math.min(1, Math.abs(v[n] * v[m] + v[n + 1] * v[m + 1] + v[n + 2] * v[m + 2] + v[n + 3] * v[m + 3]))) * 57.3; })); console.log(c.nome, c.dur.toFixed(2) + ' s', mata ? 'no fim ainda anda ' + u.toFixed(2) + ' graus' : '');
  }
}

/* ---- grava ---- */
const partes = [bin, Buffer.alloc((4 - bin.length % 4) % 4)]; let fim = bin.length + partes[1].length; G.animations = []; const conta = (vals, tipo, lim) => { const b = Buffer.from(Float32Array.from(vals).buffer), v = G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: b.length }) - 1; partes.push(b); fim += b.length; return G.accessors.push({ bufferView: v, componentType: 5126, count: vals.length / { SCALAR: 1, VEC3: 3, VEC4: 4 }[tipo], type: tipo, ...(lim ? { min: [vals[0]], max: [vals.at(-1)] } : {}) }) - 1; };
for (const c of clipes) { const a = { name: c.nome, samplers: [], channels: [] }, input = conta(Array.from({ length: c.n }, (_, i) => i * c.dur / (c.n - 1)), 'SCALAR', true), poe = (node, path, out) => { a.samplers.push({ input, output: out, interpolation: 'LINEAR' }); a.channels.push({ sampler: a.samplers.length - 1, target: { node, path } }); }; c.ossos.forEach((o, k) => poe(o, 'rotation', conta(c.q[k], 'VEC4'))); poe(c.hips, 'translation', conta(c.p, 'VEC3')); EXTRAS.forEach(([nome], k) => { poe(OSSOS.get(nome), 'rotation', conta(c.ex[k].q, 'VEC4')); poe(OSSOS.get(nome), 'translation', conta(c.ex[k].p, 'VEC3')); }); G.animations.push(a); }
G.buffers = [{ byteLength: fim }]; gravarGlb(SAI, G, Buffer.concat(partes));
console.log(clipes.length, 'animações;', (fs.statSync(SAI).size / 1e6).toFixed(1), 'MB'); console.log('emenda dos laços (graus):', clipes.filter((c) => c.laco).map((c) => c.nome + ' ' + c.salto.toFixed(1)).join(', ')); process.exit(0);

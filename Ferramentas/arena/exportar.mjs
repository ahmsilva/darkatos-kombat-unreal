// Tira do jogo do navegador a arena inteira: chão, montanhas, pedras, lascas, capim, gelo e texturas. O sorteio é o mesmo, então tudo nasce no mesmo lugar.
// Uso: JOGO=<pasta do jogo> node exportar.mjs <pasta do projeto do Unreal>
import { JOGO } from '../animar/gancho.mjs';
import fs from 'node:fs'; import path from 'node:path'; import { execFileSync } from 'node:child_process'; import { pathToFileURL } from 'node:url';
const do_jogo = (f) => import(pathToFileURL(JOGO + f).href), T = await import('three');
const C = await do_jogo('/src/cenario.js'), { Arena } = await do_jogo('/src/arena.js'), { ruido } = await do_jogo('/src/energia.js'), { mergeGeometries, mergeVertices } = await do_jogo('/vendor/BufferGeometryUtils.js');
const RAIZ = process.argv[2], SAI = path.join(RAIZ, 'Fonte/Arena'); fs.mkdirSync(SAI, { recursive: true });

/** um modelo por arquivo; uvs = listas de pares, na ordem */
function grava(nome, g, uvs = []) {
  const partes = [], G = { asset: { version: '2.0' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [{ name: nome, mesh: 0 }], meshes: [{ name: nome, primitives: [{ attributes: {} }] }], accessors: [], bufferViews: [] }; let fim = 0;
  const poe = (arr, type, n) => { const b = Buffer.from(arr.buffer, arr.byteOffset, arr.byteLength); partes.push(b); G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: b.length }); fim += b.length; const a = { bufferView: G.bufferViews.length - 1, componentType: arr instanceof Uint32Array ? 5125 : 5126, count: arr.length / n, type };
    if (type === 'VEC3') { a.min = [1e9, 1e9, 1e9]; a.max = [-1e9, -1e9, -1e9]; for (let i = 0; i < arr.length; i++) { a.min[i % 3] = Math.min(a.min[i % 3], arr[i]); a.max[i % 3] = Math.max(a.max[i % 3], arr[i]); } } return G.accessors.push(a) - 1; };
  const P = G.meshes[0].primitives[0], p = Float32Array.from(g.attributes.position.array); P.attributes.POSITION = poe(p, 'VEC3', 3); P.attributes.NORMAL = poe(Float32Array.from(g.attributes.normal.array), 'VEC3', 3);
  (uvs.length ? uvs : [new Float32Array(p.length / 3 * 2)]).forEach((u, i) => { P.attributes['TEXCOORD_' + i] = poe(Float32Array.from(u), 'VEC2', 2); });
  P.indices = poe(g.index ? Uint32Array.from(g.index.array) : Uint32Array.from({ length: p.length / 3 }, (_, i) => i), 'SCALAR', 1);
  G.buffers = [{ byteLength: fim }]; let t = Buffer.from(JSON.stringify(G)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + fim, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(fim, 0); d.writeUInt32LE(0x004e4942, 4);
  fs.writeFileSync(path.join(SAI, nome + '.glb'), Buffer.concat([c, t, d, ...partes])); return G.accessors[P.indices].count / 3;
}
const pares = (g, f) => { const n = g.attributes.position.count, u = new Float32Array(n * 2); for (let i = 0; i < n; i++) { const [a, b] = f(i); u[i * 2] = a; u[i * 2 + 1] = b; } return u; };

// a arena como o jogo monta, para conferir com a refeita aqui embaixo em malha mais fina
const cena = new T.Scene(), arena = new Arena(cena), malhas = cena.children.filter((o) => o.isMesh), chao = malhas.find((m) => m.geometry.type === 'PlaneGeometry'), tufo = malhas.find((m) => m.isInstancedMesh);
let s = 77; const r = () => { s = (s * 16807) % 2147483647; return s / 2147483647; };
const lisa = (g) => { g.deleteAttribute('uv'); g.deleteAttribute('normal'); const m = mergeVertices(g, 0.01); m.computeVertexNormals(); return m; };
const mt = []; // montanhas: mesma conta de src/arena.js, com o dobro dos pontos
for (let i = 0; i < 26; i++) {
  const a = i / 26 * 6.283 + r() * 0.2, d = 230 + r() * 190, h = 30 + r() * 80, b = h * (0.45 + r() * 0.4), g = C.paredao(h, b, 0.4 + r() * 0.25, i * 7.3, 40, 22), p = g.attributes.position;
  for (let k = 0; k < p.count; k++) { const x = p.getX(k), y = p.getY(k), z = p.getZ(k), f = 0.8 + C.ruido3(x * 0.05 + i, y * 0.07, z * 0.05) * 0.45; p.setXYZ(k, x * f, y + (C.ruido3(x * 0.09, i, z * 0.09) - 0.5) * h * 0.12, z * f); }
  mt.push(lisa(g.translate(Math.cos(a) * d, h / 2 - 8, Math.sin(a) * d)));
}
console.log('montanhas', grava('SM_Montanhas', mergeGeometries(mt)), 'triângulos');
console.log('chão', grava('SM_Chao', chao.geometry));

// capim: um tufo (u = altura na folha) e a lista de onde cada um fica
const gt = tufo.geometry; console.log('tufo', grava('SM_Tufo', gt, [pares(gt, (i) => [0, (gt.attributes.color.getX(i) - 0.42) / 0.58])]));
const m = new T.Matrix4(), p = new T.Vector3(), q = new T.Quaternion(), e = new T.Vector3(), cor = new T.Color(), capim = []; const red = (x, k = 1000) => Math.round(x * k) / k;
for (let i = 0; i < tufo.count; i++) { tufo.getMatrixAt(i, m); m.decompose(p, q, e); tufo.getColorAt(i, cor); capim.push(red(p.x), red(p.z), red(2 * Math.atan2(q.y, q.w)), red(e.x), red(cor.r, 1e4), red(cor.g, 1e4), red(cor.b, 1e4)); }
fs.writeFileSync(path.join(RAIZ, 'Content/Dados/capim.json'), JSON.stringify({ _leia: 'Cada tufo: x, z, giro, tamanho e cor (3 números).', capim }) + '\n'); console.log('capim', capim.length / 7, 'tufos');
for (let n = 0; n < 5200;) { const a = r() * 6.283, d = Math.sqrt(r()) * 94, x = Math.cos(a) * d, z = Math.sin(a) * d; if (C.onda(x, z) > 0.5 || C.ruido3(x * 0.16, 4, z * 0.16) < 0.42) continue; r(); r(); if (r() > 2) break; r(); n++; } // gasta o mesmo sorteio

for (let i = 0; i < 24; i++) { // pedras que quebram, em malha mais fina
  const a = i / 24 * 6.283 + r() * 0.25, d = i % 3 ? 42 + r() * 38 : 20 + r() * 16, alt = 4 + r() * 13, raio = 1.6 + r() * 2.4 + alt * 0.1, g = lisa(C.paredao(alt, raio, 0.6 + r() * 0.3, i * 3.7 + 50)), P = arena.pedras[i];
  if (Math.hypot(Math.cos(a) * d - P.x, Math.sin(a) * d - P.z, alt - 0.6 - P.h) > 1e-6) throw new Error('a pedra ' + i + ' saiu do lugar');
  grava('SM_Pedra' + String(i).padStart(2, '0'), g);
}
console.log('24 pedras nos mesmos lugares');
// lascas e gelo: a posição e a face vão junto, para a textura não depender do giro
for (const k of [1, 2, 3]) { const g = C.lasca(k * 5.3), a = g.attributes.position, n = g.attributes.normal; console.log('lasca', grava('SM_Lasca' + k, g, [pares(g, (i) => [a.getX(i), a.getY(i)]), pares(g, (i) => [a.getZ(i), n.getX(i)]), pares(g, (i) => [n.getY(i), n.getZ(i)])])); }
{ const g = new T.DodecahedronGeometry(1, 0); g.computeVertexNormals(); console.log('gelo', grava('SM_Gelo', g)); }

// texturas: fotos e filmes viram png; os dois ruídos são os que o jogo calcula ao abrir
const ff = (...a) => execFileSync('ffmpeg', ['-v', 'error', '-y', ...a]), N = (x) => 'T_' + x.split('_').map((y) => y[0].toUpperCase() + y.slice(1)).join('_') + '.png';
for (const n of ['ceu', 'grama', 'grama_n', 'terra', 'terra_n', 'paredao', 'paredao_n', 'rocha', 'rocha_n', 'queimado', 'fx_explosao', 'fx_estouro', 'fx_fogo', 'fx_chama', 'fx_fumaca']) ff('-i', `${JOGO}/texturas/${n}.webp`, '-pix_fmt', n.startsWith('fx_') ? 'bgra' : 'rgb24', path.join(SAI, n.startsWith('fx_') ? N(n).replace('.png', '.tga') : N(n))); // tga nos filmes: o Unreal mexe na cor escondida dos png transparentes
const cru = (nome, t) => execFileSync('ffmpeg', ['-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgba', '-s', '256x256', '-i', '-', path.join(SAI, nome)], { input: Buffer.from(t.image.data) });
cru('T_Ruido.png', ruido()); cru('T_Ruido_Chao.png', C.capim().userData.tR ?? (() => { let u; const M = C.chao(); M.onBeforeCompile({ uniforms: (u = {}), vertexShader: '', fragmentShader: '' }); return u.tR.value; })());
console.log(fs.readdirSync(SAI).filter((f) => /png|tga/.test(f)).length, 'texturas'); process.exit(0);

// Grava uma geometria do three.js como .glb simples, sem material
import fs from 'node:fs'; import path from 'node:path';

/** um modelo por arquivo; uvs = listas de pares, na ordem */
export const gravador = (pasta) => function grava(nome, g, uvs = []) {
  const partes = [], G = { asset: { version: '2.0' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [{ name: nome, mesh: 0 }], meshes: [{ name: nome, primitives: [{ attributes: {} }] }], accessors: [], bufferViews: [] }; let fim = 0;
  const poe = (arr, type, n) => { const b = Buffer.from(arr.buffer, arr.byteOffset, arr.byteLength); partes.push(b); G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: b.length }); fim += b.length; const a = { bufferView: G.bufferViews.length - 1, componentType: arr instanceof Uint32Array ? 5125 : 5126, count: arr.length / n, type };
    if (type === 'VEC3') { a.min = [1e9, 1e9, 1e9]; a.max = [-1e9, -1e9, -1e9]; for (let i = 0; i < arr.length; i++) { a.min[i % 3] = Math.min(a.min[i % 3], arr[i]); a.max[i % 3] = Math.max(a.max[i % 3], arr[i]); } } return G.accessors.push(a) - 1; };
  const P = G.meshes[0].primitives[0], p = Float32Array.from(g.attributes.position.array); P.attributes.POSITION = poe(p, 'VEC3', 3); P.attributes.NORMAL = poe(Float32Array.from(g.attributes.normal.array), 'VEC3', 3);
  (uvs.length ? uvs : [new Float32Array(p.length / 3 * 2)]).forEach((u, i) => { P.attributes['TEXCOORD_' + i] = poe(Float32Array.from(u), 'VEC2', 2); });
  P.indices = poe(g.index ? Uint32Array.from(g.index.array) : Uint32Array.from({ length: p.length / 3 }, (_, i) => i), 'SCALAR', 1);
  G.buffers = [{ byteLength: fim }]; let t = Buffer.from(JSON.stringify(G)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + fim, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(fim, 0); d.writeUInt32LE(0x004e4942, 4);
  fs.writeFileSync(path.join(pasta, nome + '.glb'), Buffer.concat([c, t, d, ...partes])); return G.accessors[P.indices].count / 3;
};

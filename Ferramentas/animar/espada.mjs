// Tira do jogo do navegador a espada e a bainha do Boris e grava como modelos comuns. Uso: JOGO=<pasta do jogo> node espada.mjs <pasta Fonte/Modelos>
import { JOGO } from './gancho.mjs';
import fs from 'node:fs'; import { pathToFileURL } from 'node:url';
const T = await import('three'), { Espada } = await import(pathToFileURL(JOGO + '/src/espada.js').href), { PERSONAGENS } = await import(pathToFileURL(JOGO + '/src/personagens.js').href);
const e = new Espada({ ancora: () => new T.Group() }, PERSONAGENS.find((p) => p.espada).espada); e.b.remove(e.g); const NOMES = ['M_Espada_Preto', 'M_Espada_Branco', 'M_Espada_Aco'];
for (const [nome, grupo] of [['SM_Espada', e.g], ['SM_Bainha', e.b]]) {
  const partes = [], G = { asset: { version: '2.0' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [{ name: nome, mesh: 0 }], meshes: [{ name: nome, primitives: [] }], materials: [], accessors: [], bufferViews: [] }; let fim = 0; const mats = [];
  const poe = (vals, type, n) => { const b = Buffer.from(Float32Array.from(vals).buffer); partes.push(b); G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: b.length }); fim += b.length; const a = { bufferView: G.bufferViews.length - 1, componentType: 5126, count: vals.length / n, type }; if (n === 3) for (const [k, f] of [['min', Math.min], ['max', Math.max]]) a[k] = [0, 1, 2].map((i) => vals.reduce((m, v, j) => j % 3 === i ? f(m, Math.fround(v)) : m, k === 'min' ? 1e9 : -1e9)); return G.accessors.push(a) - 1; };
  for (const m of grupo.children) {
    m.updateMatrix(); const g = (m.geometry.index ? m.geometry.toNonIndexed() : m.geometry.clone()).applyMatrix4(m.matrix); let i = mats.indexOf(m.material);
    if (i < 0) { i = mats.push(m.material) - 1; const c = m.material.color; G.materials.push({ name: m.material.metalness > 0.5 ? NOMES[2] : c.r > 0.5 ? NOMES[1] : NOMES[0], pbrMetallicRoughness: { baseColorFactor: [c.r, c.g, c.b, 1], metallicFactor: m.material.metalness, roughnessFactor: m.material.roughness } }); }
    G.meshes[0].primitives.push({ material: i, attributes: { POSITION: poe([...g.attributes.position.array], 'VEC3', 3), NORMAL: poe([...g.attributes.normal.array], 'VEC3', 3), TEXCOORD_0: poe([...g.attributes.uv.array], 'VEC2', 2) } });
  }
  G.buffers = [{ byteLength: fim }]; let t = Buffer.from(JSON.stringify(G)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + fim, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(fim, 0); d.writeUInt32LE(0x004e4942, 4);
  fs.writeFileSync(process.argv[2] + '/' + nome + '.glb', Buffer.concat([c, t, d, ...partes])); console.log(nome, G.meshes[0].primitives.length, 'partes,', G.materials.map((m) => m.name).join(' '), JSON.stringify(G.accessors.filter((a) => a.min).map((a) => [a.min, a.max].map((v) => v.map((x) => +x.toFixed(3))))));
}
process.exit(0);

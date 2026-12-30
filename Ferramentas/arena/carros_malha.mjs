// Pica a lataria dos carros da Praça Sete em pedaços pequenos, para ela ter onde dobrar (Ferramentas/materiais/carro.hlsl): uma porta lisa vem com meia dúzia de triângulos.
// Uso, depois de carros_reais.py: node Ferramentas/arena/carros_malha.mjs . ; e então importar.py carros. Lê Fonte/Carros, que não muda, e grava em Fonte/Carros_Malha.
import { readFileSync, writeFileSync, readdirSync, mkdirSync } from 'node:fs';
const PASTA = process.argv[2] + '/Fonte/Carros/', SAI = process.argv[2] + '/Fonte/Carros_Malha/'; mkdirSync(SAI, { recursive: true });
for (const nome of readdirSync(PASTA).filter((f) => /^SM_Carro_\d\.glb$/.test(f))) {
  const b = readFileSync(PASTA + nome), n = b.readUInt32LE(12), G = JSON.parse(b.subarray(20, 20 + n)), ini = 28 + n, pr = G.meshes[0].primitives; if (G.meshes.length !== 1 || pr.length !== 1) throw new Error(nome + ': esperava uma malha só');
  const TAM = { SCALAR: 1, VEC2: 2, VEC3: 3 }, le = (i) => { const A = G.accessors[i], v = G.bufferViews[A.bufferView], t = TAM[A.type]; if (v.byteStride) throw new Error(nome + ': dados intercalados'); const o = ini + (v.byteOffset ?? 0) + (A.byteOffset ?? 0), c = { 5126: Float32Array, 5125: Uint32Array, 5123: Uint16Array }[A.componentType]; return { t, d: Array.from(new c(b.buffer.slice(b.byteOffset + o, b.byteOffset + o + A.count * t * c.BYTES_PER_ELEMENT))) }; };
  const nomes = Object.keys(pr[0].attributes), at = nomes.map((k) => le(pr[0].attributes[k])), P = at[nomes.indexOf('POSITION')].d, N = at[nomes.indexOf('NORMAL')].d, PECA = at[nomes.indexOf('TEXCOORD_2')].d; let I = le(pr[0].indices).d; const era = I.length / 3;
  const LADO = nome.includes('_3') ? 0.30 : 0.15; // o ônibus é grande: aguenta pedaços maiores
  for (let volta = 0; volta < 7; volta++) {
    const meios = new Map(), sai = []; let cortou = 0;
    const longo = (a, c) => Math.hypot(P[a * 3] - P[c * 3], P[a * 3 + 1] - P[c * 3 + 1], P[a * 3 + 2] - P[c * 3 + 2]) > LADO; // só o comprimento decide: os dois triângulos da mesma beira cortam igual, e não abre fresta
    const meio = (a, c) => { const k = a < c ? a * 1e7 + c : c * 1e7 + a; let m = meios.get(k); if (m !== undefined) return m; m = P.length / 3; for (const { t, d } of at) for (let e = 0; e < t; e++) d.push((d[a * t + e] + d[c * t + e]) / 2); const l = Math.hypot(N[m * 3], N[m * 3 + 1], N[m * 3 + 2]) || 1; for (let e = 0; e < 3; e++) N[m * 3 + e] /= l; meios.set(k, m); return m; };
    for (let i = 0; i < I.length; i += 3) {
      let v = [I[i], I[i + 1], I[i + 2]]; if (PECA[v[0] * 2 + 1] > 7.5) { sai.push(...v); continue; } // as rodas são duras
      let L = [longo(v[0], v[1]), longo(v[1], v[2]), longo(v[2], v[0])]; const q = L.filter(Boolean).length; if (!q) { sai.push(...v); continue; } cortou++;
      if (q === 3) { const [a, c, d] = v, x = meio(a, c), y = meio(c, d), z = meio(d, a); sai.push(a, x, z, x, c, y, z, y, d, x, y, z); continue; }
      while (!(L[0] && !L[2])) { v = [v[1], v[2], v[0]]; L = [L[1], L[2], L[0]]; } // gira até o corte ficar nas primeiras beiras
      const [a, c, d] = v, x = meio(a, c); if (q === 1) sai.push(a, x, d, x, c, d); else { const y = meio(c, d); sai.push(x, c, y, a, x, y, a, y, d); }
    }
    I = sai; if (!cortou) break;
  }
  const B = [...at.map((a) => new Float32Array(a.d)), new Uint32Array(I)], partes = []; let fim = 0; G.bufferViews = []; const acc = [];
  B.forEach((a, i) => { const z = Buffer.from(a.buffer), t = i < at.length ? at[i].t : 1; partes.push(z); G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: z.length }); fim += z.length; const A = { bufferView: i, componentType: i < at.length ? 5126 : 5125, count: a.length / t, type: ['', 'SCALAR', 'VEC2', 'VEC3'][t] }; if (nomes[i] === 'POSITION') { A.min = [1e9, 1e9, 1e9]; A.max = [-1e9, -1e9, -1e9]; a.forEach((v, k) => { A.min[k % 3] = Math.min(A.min[k % 3], v); A.max[k % 3] = Math.max(A.max[k % 3], v); }); } acc.push(A); });
  G.accessors = acc; pr[0].attributes = Object.fromEntries(nomes.map((k, i) => [k, i])); pr[0].indices = at.length; G.buffers = [{ byteLength: fim }];
  let t = Buffer.from(JSON.stringify(G)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + fim, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(fim, 0); d.write('BIN\0', 4);
  writeFileSync(SAI + nome, Buffer.concat([c, t, d, ...partes])); console.log(nome, era, '->', I.length / 3, 'triângulos', acc[0].min.map((x) => x.toFixed(2)).join(), acc[0].max.map((x) => x.toFixed(2)).join());
}

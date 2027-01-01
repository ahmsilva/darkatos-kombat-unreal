// O que horizonte.mjs (o chão e as luzes), cidade.mjs (os prédios) e transito.mjs (os carros) dividem: os dados de Belo Horizonte, o relevo, a altura e a largura das ruas e o jeito de gravar um modelo. Sozinho, não faz nada.
// Metros, contados do Pirulito, y para cima.
import { readFileSync, writeFileSync } from 'node:fs';
export const D = JSON.parse(readFileSync(new URL('./horizonte_dados.json', import.meta.url)));
export const BORDA = 440, FIM = 10800, CHAO = 853, FATIAS = 8; // BORDA: até onde vai o chão de praca.mjs; CHAO: a altitude real da praça (o satélite mede o alto dos prédios do centro)
export const CASAS = 2700; // até aqui as casas baixas têm volume (cidade.mjs); daí em diante são pintadas no chão (horizonte.hlsl usa o mesmo número)
export const TRANSITO = 1500; // até aqui os carros são de verdade (transito.mjs); daí em diante, só os faróis no asfalto (horizonte.hlsl usa o mesmo número)

/** um sorteio que sai sempre igual */
export const sorteio = (semente) => () => { semente = (semente * 16807) % 2147483647; return semente / 2147483647; };
export const sv = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
export const giro = (P) => { let s = 0; P.forEach((a, i) => { const b = P[(i + 1) % P.length]; s += a[0] * b[1] - b[0] * a[1]; }); return s / 2; };
export const meio = (P) => { let x = 0, z = 0; for (const p of P) { x += p[0]; z += p[1]; } return [x / P.length, z / P.length]; };
export const dentro = (P, x, z) => { let d = false; for (let i = 0, j = P.length - 1; i < P.length; j = i++) { const a = P[j], b = P[i]; if ((a[1] > z) !== (b[1] > z) && x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]) + a[0]) d = !d; } return d; };
export const contorno = (q) => { const P = []; for (let i = 1; i < q.length; i += 2) P.push([q[i] / 10, q[i + 1] / 10]); return P; };

// ---------- o relevo ----------
const n = D.n; let R = Float64Array.from(D.relevo, (h) => h - CHAO);
for (let v = 0; v < 3; v++) { const S = R.slice(); for (let j = 1; j < n - 1; j++) for (let i = 1; i < n - 1; i++) { const x = -D.meia + i * D.passo, z = -D.meia + j * D.passo, k = 1 - sv(2500, 4500, Math.hypot(x, z)); if (k <= 0) continue; let m = 0; for (let b = -1; b < 2; b++) for (let a = -1; a < 2; a++) m += R[(j + b) * n + i + a] / 9; S[j * n + i] += (m - S[j * n + i]) * k; } R = S; } // no centro o satélite vê os telhados: alisa
/** altura do chão: zero na praça, a de verdade a partir de 1 km. A serra ganha um terço a mais, senão some atrás dos prédios */
export const chao = (x, z) => { const d = Math.hypot(x, z), a = Math.min(n - 1.001, Math.max(0, (x + D.meia) / D.passo)), b = Math.min(n - 1.001, Math.max(0, (z + D.meia) / D.passo)), i = Math.floor(a), j = Math.floor(b), u = a - i, v = b - j, h = (R[j * n + i] * (1 - u) + R[j * n + i + 1] * u) * (1 - v) + (R[(j + 1) * n + i] * (1 - u) + R[(j + 1) * n + i + 1] * u) * v; return (h * 1.25 + Math.max(0, h - 130) * 0.45) * sv(520, 1200, d) - (d < 437 ? 0.3 : d < 443 ? 0.05 : 0.02 * (1 - sv(500, 560, d))); }; // até uns 500 m o chão é plano, como o de praca.mjs, para as calçadas de entorno.mjs assentarem nele

// ---------- as ruas ----------
/** da linha do meio da rua até a guia: a mesma medida de entorno.mjs */
export const meiaRua = (larg) => larg < 28 ? 7.5 : larg * 0.46;
/** quanto o asfalto fica acima do chão: a rua larga passa por cima da estreita */
export const sobeRua = (larg, d) => { const alta = larg < 24 ? 0 : 0.03; return d < 520 ? 0.012 + alta * 0.4 : 0.05 + alta + (d - 520) * 0.0019; };
/** em quantos pedaços se parte um trecho de rua de l metros cuja ponta mais longe está a beira metros: o asfalto e os carros usam os mesmos pedaços, senão o carro afundaria ou voaria nas ladeiras */
export const pedacos = (l, beira) => Math.max(1, Math.ceil(l / (beira < 1900 ? 16 : 60)));

// ---------- gravar ----------
export const vazio = () => ({ pos: [], nor: [], u0: [], u1: [], u2: [], idx: [] });
export const ponto = (M, p, m, a, b, s, t, c, d) => { M.pos.push(p[0], p[1], p[2]); M.nor.push(m[0], m[1], m[2]); M.u0.push(a, b); M.u1.push(s, t); M.u2.push(c, d); return M.pos.length / 3 - 1; };
/** a frente de cada triângulo é decidida pela normal pedida, na ordem do glTF */
export const tri = (M, a, b, c) => { const p = M.pos, A = a * 3, B = b * 3, E = c * 3, u0 = p[B] - p[A], u1 = p[B + 1] - p[A + 1], u2 = p[B + 2] - p[A + 2], v0 = p[E] - p[A], v1 = p[E + 1] - p[A + 1], v2 = p[E + 2] - p[A + 2]; if ((u1 * v2 - u2 * v1) * M.nor[A] + (u2 * v0 - u0 * v2) * M.nor[A + 1] + (u0 * v1 - u1 * v0) * M.nor[A + 2] < 0) M.idx.push(a, c, b); else M.idx.push(a, b, c); };
export const quadra = (M, q) => { tri(M, q[0], q[1], q[2]); tri(M, q[0], q[2], q[3]); };
/** um .glb com posição, normal, três ou quatro pares de números por ponto e os triângulos; devolve quantos são */
export function grava(pasta, nome, M) {
  if (M.pos.some((x) => !isFinite(x))) throw new Error(nome + ' com número inválido'); const pares = [M.u0, M.u1, M.u2, M.u3].filter(Boolean);
  const B = [[new Float32Array(M.pos), 'VEC3'], [new Float32Array(M.nor), 'VEC3'], ...pares.map((u) => [new Float32Array(u), 'VEC2']), [new Uint32Array(M.idx), 'SCALAR']], fimB = B.length - 1;
  const G = { asset: { version: '2.0' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [{ name: nome, mesh: 0 }], meshes: [{ name: nome, primitives: [{ attributes: { POSITION: 0, NORMAL: 1, ...Object.fromEntries(pares.map((_, i) => ['TEXCOORD_' + i, 2 + i])) }, indices: fimB }] }], accessors: [], bufferViews: [] }; let fim = 0; const partes = [];
  B.forEach(([a, type], i) => { const b = Buffer.from(a.buffer); partes.push(b); G.bufferViews.push({ buffer: 0, byteOffset: fim, byteLength: b.length }); fim += b.length; const A = { bufferView: i, componentType: i === fimB ? 5125 : 5126, count: a.length / { VEC3: 3, VEC2: 2, SCALAR: 1 }[type], type }; if (!i) { A.min = [1e9, 1e9, 1e9]; A.max = [-1e9, -1e9, -1e9]; a.forEach((v, k) => { A.min[k % 3] = Math.min(A.min[k % 3], v); A.max[k % 3] = Math.max(A.max[k % 3], v); }); } G.accessors.push(A); });
  G.buffers = [{ byteLength: fim }]; let t = Buffer.from(JSON.stringify(G)); t = Buffer.concat([t, Buffer.alloc((4 - t.length % 4) % 4, 32)]); const c = Buffer.alloc(20), d = Buffer.alloc(8); c.write('glTF'); c.writeUInt32LE(2, 4); c.writeUInt32LE(28 + t.length + fim, 8); c.writeUInt32LE(t.length, 12); c.write('JSON', 16); d.writeUInt32LE(fim, 0); d.write('BIN\0', 4);
  writeFileSync(pasta + '/' + nome + '.glb', Buffer.concat([c, t, d, ...partes])); return M.idx.length / 3;
}

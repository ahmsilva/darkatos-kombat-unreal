// Tira do jogo do navegador o que só aparece nas cenas: o dragão, a Terra em pedaços, o cascalho e as fotos da Terra e da lua.
// Uso: JOGO=<pasta do jogo> node exportar.mjs <pasta do projeto do Unreal>
import { JOGO } from '../animar/gancho.mjs';
import fs from 'node:fs'; import path from 'node:path'; import { execFileSync } from 'node:child_process'; import { pathToFileURL } from 'node:url'; import { gravador } from '../arena/glb.mjs';
const do_jogo = (f) => import(pathToFileURL(JOGO + f).href), T = await import('three'), RAIZ = process.argv[2], SAI = path.join(RAIZ, 'Fonte/Arena'), grava = gravador(SAI);
let s = 77; Math.random = () => { s = (s * 16807) % 2147483647; return s / 2147483647; }; // sempre os mesmos pedaços
const { Fera } = await do_jogo('/src/fera.js'), { Terra } = await do_jogo('/src/terra.js');

/* ---- dragão: um arquivo só, com cada ponto preso à sua peça; quem move as peças é o Regras/Fera.cpp. O tubo do corpo é feito no jogo ---- */
{
  const F = new Fera(new T.Scene(), '#ffffff'), grupos = [...F.presos.map((p) => p.o), F.cranio, F.boca, ...F.fios.flatMap((f) => f.L), ...F.pernas.map((p) => p.c), ...F.pernas.map((p) => p.j)], P = [], N = [], G = [], I = [], p = new T.Vector3(), n3 = new T.Matrix3();
  F.g.traverse((m) => {
    if (!m.isMesh || m.geometry === F.tubo) return; const g = grupos.indexOf(m.parent); if (g < 0) throw new Error('peça sem dono'); m.updateMatrix(); n3.getNormalMatrix(m.matrix);
    const a = m.geometry.attributes, base = P.length / 3, tipo = m.material.isMeshBasicMaterial ? 2 : /e\+\.7,/.test(m.material.fragmentShader) ? 1 : 0; // 0 corpo, 1 chifre e garra, 2 olho
    for (let i = 0; i < a.position.count; i++) { P.push(...p.fromBufferAttribute(a.position, i).applyMatrix4(m.matrix).toArray()); N.push(...p.fromBufferAttribute(a.normal, i).applyMatrix3(n3).normalize().toArray()); G.push(g + tipo * 256); }
    for (const i of m.geometry.index.array) I.push(base + i);
  });
  fs.writeFileSync(path.join(RAIZ, 'Content/Dados/fera.bin'), Buffer.concat([Uint32Array.of(G.length, I.length, grupos.length), Float32Array.from(P), Float32Array.from(N), Uint32Array.from(G), Uint32Array.from(I)].map((x) => Buffer.from(x.buffer))));
  console.log('dragão', grupos.length, 'peças,', G.length, 'pontos,', I.length / 3, 'triângulos');
}

/* ---- Terra: cada ponto sabe o meio do seu pedaço (x, y, z), a sorte dele, se é parede de dentro e se está na borda ---- */
{
  const t = new Terra(new T.Scene()), g = t.bola.geometry, a = g.attributes, n = a.position.count, par = (f) => Float32Array.from({ length: n * 2 }, (_, i) => f(i >> 1)[i & 1]); a.normal = new T.Float32BufferAttribute(Float32Array.from({ length: n * 3 }, (_, i) => (i % 3 === 2 ? 1 : 0)), 3);
  console.log('Terra', grava('SM_Terra', g, [par((i) => [a.sem.getX(i), a.sem.getY(i)]), par((i) => [a.sem.getZ(i), a.sem.getW(i)]), par((i) => [a.dentro.getX(i), a.borda.getX(i)])]), 'triângulos');
  // cascalho: um quadradinho por ponto, que o material vira para a câmera
  const pt = t.po.geometry.attributes, k = pt.position.count, P = [], N = [], U = [], Q = [], I = []; for (let i = 0; i < k; i++) { for (const [x, y] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) { P.push(pt.position.getX(i) + x * 0.02, pt.position.getY(i) + y * 0.02, pt.position.getZ(i)); N.push(0, 0, 1); U.push(x, y); Q.push(pt.q.getX(i), 0); } I.push(i * 4, i * 4 + 1, i * 4 + 2, i * 4, i * 4 + 2, i * 4 + 3); }
  const c = new T.BufferGeometry(); c.setAttribute('position', new T.Float32BufferAttribute(P, 3)); c.setAttribute('normal', new T.Float32BufferAttribute(N, 3)); c.setIndex(I); console.log('cascalho', grava('SM_Cascalho', c, [U, Q]) / 2, 'pedaços');
  console.log('bola', grava('SM_Bola', new T.SphereGeometry(1, 96, 64))); const pl = new T.PlaneGeometry(2, 2); console.log('placa', grava('SM_Placa', pl, [Float32Array.from(pl.attributes.uv.array, (x) => x * 2 - 1)]));
}
for (const [de, para] of [['planeta', 'T_Planeta'], ['lua', 'T_Lua']]) execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${JOGO}/texturas/${de}.webp`, '-pix_fmt', 'rgb24', path.join(SAI, para + '.png')]);
process.exit(0);

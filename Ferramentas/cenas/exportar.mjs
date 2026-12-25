// Tira do jogo do navegador o dragão das cenas, e faz a bola e a placa dos astros.
// Uso: JOGO=<pasta do jogo> node exportar.mjs <pasta do projeto do Unreal>
import { JOGO } from '../animar/gancho.mjs';
import fs from 'node:fs'; import path from 'node:path'; import { pathToFileURL } from 'node:url'; import { gravador } from '../arena/glb.mjs';
const do_jogo = (f) => import(pathToFileURL(JOGO + f).href), T = await import('three'), RAIZ = process.argv[2], SAI = path.join(RAIZ, 'Fonte/Arena'), grava = gravador(SAI);
let s = 77; Math.random = () => { s = (s * 16807) % 2147483647; return s / 2147483647; }; // sempre os mesmos pedaços
const { Fera } = await do_jogo('/src/fera.js');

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

/* ---- bola e placa, usadas pelos astros. A Terra em pedaços e o cascalho saem de terra.mjs; as fotos da Terra e da lua, de astros.py ---- */
{
  console.log('bola', grava('SM_Bola', new T.SphereGeometry(1, 96, 64))); const pl = new T.PlaneGeometry(2, 2); console.log('placa', grava('SM_Placa', pl, [Float32Array.from(pl.attributes.uv.array, (x) => x * 2 - 1)]));
}
process.exit(0);

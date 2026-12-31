// Faz a bola e a placa dos astros. O dragão das cenas não vem mais daqui: é esculpido por dragao.py.
// Uso: JOGO=<pasta do jogo> node exportar.mjs <pasta do projeto do Unreal>
import '../animar/gancho.mjs';
import fs from 'node:fs'; import path from 'node:path'; import { gravador } from '../arena/glb.mjs';
const T = await import('three'), RAIZ = process.argv[2], SAI = path.join(RAIZ, 'Fonte/Arena'), grava = gravador(SAI);
let s = 77; Math.random = () => { s = (s * 16807) % 2147483647; return s / 2147483647; }; // sempre os mesmos pedaços

/* ---- bola e placa, usadas pelos astros. A Terra em pedaços e o cascalho saem de terra.mjs; as fotos da Terra e da lua, de astros.py ---- */
{
  console.log('bola', grava('SM_Bola', new T.SphereGeometry(1, 96, 64))); const pl = new T.PlaneGeometry(2, 2); console.log('placa', grava('SM_Placa', pl, [Float32Array.from(pl.attributes.uv.array, (x) => x * 2 - 1)]));
}
process.exit(0);

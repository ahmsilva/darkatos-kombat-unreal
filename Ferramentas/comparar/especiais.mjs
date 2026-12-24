// Mede o dano somado de cada especial rodando as cenas verdadeiras do jogo original
import { novaLuta, PERSONAGENS } from './original.mjs'; import fs from 'node:fs';
const { pedras } = JSON.parse(fs.readFileSync(new URL('../../Content/Dados/regras.json', import.meta.url))); const r = {};
for (const p of PERSONAGENS) for (const lugar of [0, 1]) { const op = { p1: p.id, p2: 'dedos', nivel: 'treino', rounds: 1, tempo: 0, semente: 5, pedras }, { jogo, quadro, a, b } = novaLuta(op, () => {}, true);
  for (let i = 0; i < 90; i++) quadro(1 / 60, false); a.pos.set(lugar * 40, 0, 0); b.pos.set(lugar * 40 + 2, 0, 0); a.mirar(1); b.vida = 1000; jogo.iniciarCena(a, b); const c = jogo.cine; let n = 0; while (jogo.cine && n++ < 4000) quadro(1 / 60, false); r[p.especial.cena + lugar] = [c.dado / p.energia, (n / 60).toFixed(1) + 's']; }
console.log(JSON.stringify(r)); process.exit(0);

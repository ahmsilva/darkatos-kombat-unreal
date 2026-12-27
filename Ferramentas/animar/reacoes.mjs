// Transforma as reações a golpe e o pouso do boneco Manny (capturas.py) em diferenças para somar à pose de cada lutador: Content/Dados/reacoes.json.
// Só a diferença interessa: assim o Boris reage com a mão na bainha, e a arma que o Manny segura nessas capturas não aparece.
// Uso: node reacoes.mjs <capturas.json> <saida.json>
import fs from 'node:fs';
import { juntas } from './juntas.mjs';
const [, , ENTRA, SAI] = process.argv, dados = JSON.parse(fs.readFileSync(ENTRA)), { inteira } = juntas(dados);
// ganho: quanto a captura cresce em quadril, tronco, cabeça, ombro, braço e pé. O Manny leva empurrão de gente; aqui a pancada é de anime
const DOR = [1.3, 1.4, 1.2, 1.2, 0.85, 1], CAMPOS = ['q', 't', 'c', 'od', 'bd', 'id', 'oe', 'be', 'ie'];
const QUAIS = { // espelha: todas viram o rosto e o quadril para o mesmo lado, o do golpe que vem da esquerda; o jogo vira para o outro
  Dor_Front_Lgt_01: {}, Dor_Front_Lgt_02: { espelha: 1 }, Dor_Front_Lgt_03: { espelha: 1 }, Dor_Front_Lgt_04: {}, Dor_Front_Med_01: {}, Dor_Front_Med_02: { ganho: [1.2, 1, 0.8, 1.2, 0.85, 1] },
  Dor_Front_Hvy_01: { espelha: 1, ganho: [1, 1.4, 1, 1.2, 0.85, 1] }, Dor_Back_Med_01: { ganho: [1.2, 1.3, 1, 1.2, 0.7, 1] }, Aterrissa: { fim: 1, ganho: [1, 0.8, 0.8, 1, 0.8, 1] },
};
const volta = (v) => ((v + 540) % 360 + 360) % 360 - 180, angulo = (k, i) => !((k === 'q' || k[0] === 'i') && i < 3);
const vira = (s) => ({ q: s.q.map((v, i) => i === 0 || i > 3 ? -v : v), t: [s.t[0], -s.t[1], -s.t[2]], c: [s.c[0], -s.c[1], -s.c[2]], od: s.oe, oe: s.od, bd: s.be, be: s.bd, id: s.ie, ie: s.id });
const firme = (s) => { for (const k of ['bd', 'be']) { const u = Math.max(0, Math.min(1, (s[k][3] - 12) / 38)); s[k].push(u * u * (3 - 2 * u)); } return s; }; // com o braço quase reto o giro dele não quer dizer nada e salta de um quadro para o outro
const sai = {
  _leia: 'Reações a golpe e pouso, tirados das animações que vêm com o Unreal por Ferramentas/animar/capturas.py e reacoes.mjs. Cada quadro (30 por segundo) é uma diferença somada à pose do lutador: quadril[x,y,z,frente,gira,lado], tronco[3], cabeça[3] e, da direita e depois da esquerda, ombro[2], braço[4], pé[5]. ganho: quanto cada parte cresce [quadril,tronco,cabeça,ombro,braço,pé]. dor: as capturas que servem para cada reação; o jogo sorteia.',
  dor: { dor_rosto: ['Dor_Front_Lgt_02', 'Dor_Front_Lgt_04', 'Dor_Front_Hvy_01'], dor_cabeca: ['Dor_Front_Med_01', 'Dor_Front_Lgt_01'], dor_corpo: ['Dor_Front_Med_02', 'Dor_Front_Lgt_03'], dor_perna: ['Dor_Front_Lgt_03', 'Dor_Front_Lgt_04'], costas: ['Dor_Back_Med_01'] },
  capturas: {},
};
for (const [nome, op] of Object.entries(QUAIS)) {
  const c = dados.clipes[nome]; if (!c) throw new Error('Falta ' + nome);
  const F = c.quadros.map((f) => firme(inteira(f))), B = op.fim ? F[F.length - 1] : F[0];
  const quadros = F.map((s) => { const d = Object.fromEntries(CAMPOS.map((k) => [k, s[k].slice(0, k[0] === 'b' ? 4 : 6).map((v, i) => (angulo(k, i) ? volta(v - B[k][i]) : v - B[k][i]) * (k[0] === 'b' && i === 2 ? s[k][4] : 1))])), e = op.espelha ? vira(d) : d; return CAMPOS.flatMap((k) => e[k].map((v) => +v.toFixed(1) + 0)); });
  sai.capturas[nome] = { dur: +c.dur.toFixed(3), ganho: op.ganho || DOR, quadros };
}
fs.writeFileSync(SAI, JSON.stringify(sai).replace(/\]\],/g, ']],\n').replace(/"(dor|capturas)":\{/g, '\n"$1":{\n').replace(/\]\]\},/g, ']]},\n') + '\n');

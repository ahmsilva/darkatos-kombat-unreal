// Transforma as juntas do boneco Manny (capturas.py) nos ângulos da FDKPose e guarda um ciclo de cada andar em Content/Dados/passadas.json.
// Uso: node capturas.mjs <capturas.json> <saida.json>
import fs from 'node:fs';
import { juntas, sub } from './juntas.mjs';
const [, , ENTRA, SAI] = process.argv, dados = JSON.parse(fs.readFileSync(ENTRA)), { clipes } = dados, { p, pose, ESC } = juntas(dados);
const N = 32, sai = { _leia: 'Um ciclo de cada andar, tirado das animações que vêm com o Unreal por Ferramentas/animar/capturas.py e .mjs. Cada quadro: quadril[x,y,z,frente,gira,lado], tronco[3], braço direito[4], pé direito[5], braço esquerdo[4], pé esquerdo[5]. O ciclo começa com o pé direito pousando', passadas: {} };
for (const [nome, c] of Object.entries(clipes)) {
  if (!/^(Trote|Passo|Corrida)/.test(nome)) continue;
  const n = c.quadros.length - 1, vai = sub(p(c.quadros[n], 'pelvis'), p(c.quadros[0], 'pelvis')), F = c.quadros.map((f, i) => pose(f.map((o) => [o[0] - vai[0] * i / n, o[1] - vai[1] * i / n, ...o.slice(2)]))); // parado no lugar: quem anda é a luta
  const V = F.map((s) => [...s.q, ...s.t, ...s.bd, ...s.id, ...s.be, ...s.ie]);
  // o clipe tem mais de uma passada: o período é o que melhor repete os pés, e o fim da passada se funde com o quadro de antes do começo
  let ERRO = 1e9, W = n; for (let w = Math.round(n * 0.22); w <= n * 0.62; w++) { let e = 0, m = 0; for (let i = 0; i + w <= n; i++, m++) for (const j of [14, 15, 23, 24]) e += Math.abs(V[i][j] - V[i + w][j]); if (e / m < ERRO) { ERRO = e / m; W = w; } }
  const bruto = (x) => { x = ((x % n) + n) % n; const i = Math.floor(x), u = x - i; return V[i].map((v, j) => v + (V[i + 1][j] - v) * u); };
  const no = (x) => { x = ((x % W) + W) % W; const a = bruto(x), u = Math.max(0, (x / W - 0.7) / 0.3), k = u * u * (3 - 2 * u); return k ? a.map((v, j) => v + (bruto(x - W)[j] - v) * k) : a; };
  // começo: o pé direito chega ao chão (desce abaixo de 3 cm)
  let ini = 0; for (let i = 0; i < W; i++) if (no(i)[15] >= 3 && no(i + 1)[15] < 3) { ini = i + 1; break; }
  const avanca = Math.hypot(vai[0], vai[1]) * ESC * W / n, meio = [0, 1].map((k) => { let m = 0; for (let i = 0; i < W; i++) m += no(i)[k]; return m / W; });
  sai.passadas[nome] = { dur: +(c.dur * W / n).toFixed(3), avanca: +avanca.toFixed(1), quadros: Array.from({ length: N }, (_, i) => no(ini + i * W / N).map((v, j) => +(j === 0 || j === 1 ? v - meio[j] : j === 13 ? v + meio[0] : j === 22 ? v - meio[0] : j === 14 || j === 23 ? v - meio[1] : v).toFixed(1))) };
  console.log(nome, 'ciclo', sai.passadas[nome].dur, 's, avança', sai.passadas[nome].avanca, 'cm', 'erro', ERRO.toFixed(1));
}
fs.writeFileSync(SAI, JSON.stringify(sai).replace(/\]\],/g, ']],\n').replace(/"passadas":\{/, '\n"passadas":{\n').replace(/\]\]\},/g, ']]},\n'));

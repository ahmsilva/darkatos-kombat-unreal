// Transforma as reações a golpe e o pouso do boneco Manny (capturas.py) em diferenças para somar à pose de cada lutador: Content/Dados/reacoes.json.
// Só a diferença interessa: assim o Boris reage com a mão na bainha, e a arma que o Manny segura nessas capturas não aparece.
// Do Game Animation Sample (capturas.py ... gasp) saem as freadas, que também são diferença, o levantar, que é a pose inteira, e o voo mole de quem foi arremessado.
// Uso: node reacoes.mjs <capturas.json> <gasp.json> <saida.json>
import fs from 'node:fs';
import { juntas, corpo, mul, inv, gira, eixo, prende, G } from './juntas.mjs';
const [, , ENTRA, GASP, SAI] = process.argv, dados = JSON.parse(fs.readFileSync(ENTRA)), { inteira } = juntas(dados);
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
  _leia: 'Reações a golpe e pouso, tirados das animações que vêm com o Unreal por Ferramentas/animar/capturas.py e reacoes.mjs; as freadas, o levantar e o voo mole são do Game Animation Sample, da Epic. Cada quadro (30 por segundo) é uma diferença somada à pose do lutador: quadril[x,y,z,frente,gira,lado], tronco[3], cabeça[3] e, da direita e depois da esquerda, ombro[2], braço[4], pé[5]. ganho: quanto cada parte cresce [quadril,tronco,cabeça,ombro,braço,pé]. dor: as capturas que servem para cada reação; o jogo sorteia.',
  dor: { dor_rosto: ['Dor_Front_Lgt_02', 'Dor_Front_Lgt_04', 'Dor_Front_Hvy_01'], dor_cabeca: ['Dor_Front_Med_01', 'Dor_Front_Lgt_01'], dor_corpo: ['Dor_Front_Med_02', 'Dor_Front_Lgt_03'], dor_perna: ['Dor_Front_Lgt_03', 'Dor_Front_Lgt_04'], costas: ['Dor_Back_Med_01'] },
  capturas: {}, inteiras: {},
};
for (const [nome, op] of Object.entries(QUAIS)) {
  const c = dados.clipes[nome]; if (!c) throw new Error('Falta ' + nome);
  const F = c.quadros.map((f) => firme(inteira(f))), B = op.fim ? F[F.length - 1] : F[0];
  const quadros = F.map((s) => { const d = Object.fromEntries(CAMPOS.map((k) => [k, s[k].slice(0, k[0] === 'b' ? 4 : 6).map((v, i) => (angulo(k, i) ? volta(v - B[k][i]) : v - B[k][i]) * (k[0] === 'b' && i === 2 ? s[k][4] : 1))])), e = op.espelha ? vira(d) : d; return CAMPOS.flatMap((k) => e[k].map((v) => +v.toFixed(1) + 0)); });
  sai.capturas[nome] = { dur: +c.dur.toFixed(3), ganho: op.ganho || DOR, quadros };
}

/* ---------- Game Animation Sample ---------- */
const gasp = JSON.parse(fs.readFileSync(GASP)), M = juntas(gasp), suave = (a, b, x) => { const u = prende((x - a) / (b - a), 0, 1); return u * u * (3 - 2 * u); };
const clipe = (nome) => { const c = gasp.clipes[nome]; if (!c) throw new Error('Falta ' + nome); return c.quadros.map(M.daRaiz); }, linha = (e, campos) => campos.flatMap((k) => e[k].map((v) => +v.toFixed(1) + 0));
for (const d of ['F', 'B', 'LL', 'RR']) for (const pe of 'LR') // da passada que trava até o corpo assentar; o fim é a pose parada, então a diferença morre sozinha
{
  const nome = `Freia_${d}_${pe}`, bruto = gasp.clipes[nome].quadros, anda = bruto.map((f, i) => i ? Math.hypot(f[0][0] - bruto[i - 1][0][0], f[0][1] - bruto[i - 1][0][1]) * 30 : 999), para = anda.findIndex((v) => v < 90) - 4;
  const F = clipe(nome).slice(para, para + 37).map((f) => firme(M.inteira(f))), B = F[F.length - 1];
  const quadros = F.map((s) => linha(Object.fromEntries(CAMPOS.map((k) => [k, s[k].slice(0, k[0] === 'b' ? 4 : 6).map((v, i) => (angulo(k, i) ? volta(v - B[k][i]) : v - B[k][i]) * (k[0] === 'b' && i === 2 ? s[k][4] : 1)).map((v, i) => k[0] === 'i' && i === 4 ? prende(v, -25, 50) : v)])), CAMPOS));
  sai.capturas[nome] = { dur: +((F.length - 1) / 30).toFixed(3), ganho: [1, 0.9, 0.6, 0.8, 0.6, 1], quadros };
}
const INTEIRA = ['q', 't', 'c', 'od', 'bd', 'pd', 'id', 'nd', 'oe', 'be', 'pe', 'ie', 'ne']; // n: quanto o pé está preso no chão
{ // deitado de costas, "gira" e "lado" são o mesmo giro e saltam: ali quem conta o corpo apoiado num quadril é a torção no próprio eixo, que vai sumindo quando ele se senta
  const F = clipe('Levanta').slice(8, 66).map((f, i) => {
    const s = firme(M.inteira(f)), q = M.desde(f, 'pelvis'), x = gira(q, [1, 0, 0]), y = gira(q, [0, 1, 0]), w = y[2] > 0 ? Math.atan2(x[2], y[2]) * suave(0.35, 0.75, y[2]) : 0, a = corpo(mul(q, inv(eixo(2, w))));
    if (Math.abs(a.l) > 90) { a.f = Math.sign(a.f) * 180 - a.f; a.g = volta(a.g + 180); a.l = volta(a.l + 180); } // quadril mais alto que os ombros: passou de 90 graus, não virou de lado
    s.q = [...s.q.slice(0, 3), a.f, a.g, a.l, w * G];
    for (const k of 'de') { s['b' + k] = s['b' + k].slice(0, 4).map((v, i) => i === 2 ? v * s['b' + k][4] : v); s['n' + k] = [suave(32, 46, i) * (1 - suave(4, 11, s['i' + k][2])) * (1 - suave(25, 50, Math.abs(s['i' + k][4])))]; }
    return s;
  });
  for (const k of ['nd', 'ne']) { const v = F.map((s) => s[k][0]); F.forEach((s, i) => { let t = 0; for (let j = -3; j <= 3; j++) t += v[prende(i + j, 0, v.length - 1)]; s[k] = [t / 7]; }); }
  for (const k of INTEIRA) for (let i = 1; i < F.length; i++) F[i][k] = F[i][k].map((v, j) => angulo(k, j) && k[0] !== 'n' ? F[i - 1][k][j] + volta(v - F[i - 1][k][j]) : v); // sem volta inteira de um quadro para o outro
  sai.inteiras.Levanta = { dur: +((F.length - 1) / 30).toFixed(3), quadros: F.map((s) => INTEIRA.flatMap((k) => s[k].map((v) => +v.toFixed(k[0] === 'n' ? 2 : 1) + 0))) };
}
{ // braços, pernas e tronco soltos no ar: a diferença para a média, em ciclo de 3 segundos com a emenda misturada
  const N = 90, MISTURA = 18, F = clipe('Voa_Mole').map((f) => { const s = firme(M.inteira(f)); for (const k of 'de') s['b' + k] = s['b' + k].slice(0, 4).map((v, i) => i === 2 ? v * s['b' + k][4] : v); return s; }), CAMPO = ['t', 'c', 'od', 'bd', 'pd', 'oe', 'be', 'pe'];
  for (const k of CAMPO) for (let i = 1; i < F.length; i++) F[i][k] = F[i][k].map((v, j) => F[i - 1][k][j] + volta(v - F[i - 1][k][j]));
  for (const k of ['bd', 'be']) for (const j of [0, 2]) // com o braço todo aberto, frente e torção não querem dizer nada: ali valem menos
  {
    const m = F.reduce((t, s) => t + s[k][j], 0) / F.length, v = F.map((s) => m + (s[k][j] - m) * 0.7 * suave(0, 0.8, Math.cos(s[k][1] / G)));
    F.forEach((s, i) => { let t = 0, n = 0; for (let a = -8; a <= 8; a++) { const p = 1 + Math.cos(a / 9 * Math.PI); t += p * v[prende(i + a, 0, v.length - 1)]; n += p; } s[k][j] = t / n; });
  }
  const Q = F.slice(0, N).map((s, i) => Object.fromEntries(CAMPO.map((k) => [k, s[k].map((v, j) => i < MISTURA ? F[N + i][k][j] + (v - F[N + i][k][j]) * suave(0, MISTURA, i) : v)]))), quadros = Q.map(() => []);
  for (const k of INTEIRA) { const n = { q: 7, t: 3, c: 3, o: 2, b: 4, p: 5, i: 5, n: 1 }[k[0]]; for (let j = 0; j < n; j++) { const m = CAMPO.includes(k) ? Q.reduce((s, x) => s + x[k][j], 0) / N : 0; Q.forEach((x, i) => quadros[i].push(CAMPO.includes(k) ? +(50 * Math.tanh((x[k][j] - m) / 50)).toFixed(1) + 0 : 0)); } }
  quadros.push(quadros[0]); sai.inteiras.Voa_Mole = { dur: N / 30, quadros };
}
sai._leia += ' inteiras: 47 números por quadro: quadril[7, com a torção], tronco[3], cabeça[3] e, de cada lado, ombro[2], braço[4], perna solta[5], pé no chão[5] e quanto o pé está preso (0 a 1). Levanta é a pose toda; Voa_Mole é diferença, em ciclo.';
fs.writeFileSync(SAI, JSON.stringify(sai).replace(/\]\],/g, ']],\n').replace(/"(dor|capturas|inteiras)":\{/g, '\n"$1":{\n').replace(/\]\]\},/g, ']]},\n') + '\n');

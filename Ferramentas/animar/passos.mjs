// Do Game Animation Sample, da Epic (capturas.py ... passos): a arrancada, a inversão de rumo e o pouso já correndo, que entram em passadas.json ("especiais"), e a freada da corrida rápida e os pousos de quem para, que entram em reacoes.json.
// Só troca o que é dele: rode depois de capturas.mjs, reacoes.mjs e cmu/montar.py.
// Uso: node passos.mjs <passos.json> <passadas.json> <reacoes.json>
import fs from 'node:fs';
import { juntas, prende } from './juntas.mjs';
const [, , ENTRA, PASSADAS, REACOES] = process.argv, { clipes, ...resto } = JSON.parse(fs.readFileSync(ENTRA)), M = juntas(resto);
const pas = JSON.parse(fs.readFileSync(PASSADAS)), rea = JSON.parse(fs.readFileSync(REACOES)), volta = (v) => ((v + 540) % 360 + 360) % 360 - 180;
const vel = (b) => b.map((f, i) => i ? Math.hypot(f[0][0] - b[i - 1][0][0], f[0][1] - b[i - 1][0][1]) * 30 * M.ESC : 0);
const clipe = (nome) => { if (!clipes[nome]) throw new Error('Falta ' + nome); return clipes[nome].quadros; };

/* ---------- passadas que só acontecem uma vez ---------- */
// Cada uma vai do apoio até um ciclo e meio depois, contado em passadas e não em segundos: assim os pés do jogo e os da captura pisam juntos em qualquer velocidade.
// _D: o primeiro pé a pousar é o direito, em 0,5 ciclo; _E: o esquerdo. O lado direito sai do espelho do esquerdo, como nas outras passadas.
const PASSO = 1 / 24, FIM = 1.5, ANG = [3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 16, 17, 18, 19, 20, 21, 25, 26];
const espelha = (v) => { const q = v.slice(0, 6), t = v.slice(6, 9); for (const i of [0, 4, 5]) q[i] = -q[i]; t[1] = -t[1]; t[2] = -t[2]; return [...q, ...t, ...v.slice(18, 27), ...v.slice(9, 18)]; };
const em = (V, x) => { x = prende(x, 0, V.length - 1); const i = Math.min(V.length - 2, Math.floor(x)), u = x - i; return V[i].map((v, j) => v + (V[i + 1][j] - v) * u); };
const LADO = { Fwd: 'F', Bwd: 'B', Bwd_Left: 'BL', Left: 'L', Fwd_Left: 'FL' }, OPOSTO = { F: 'F', B: 'B', BL: 'BR', L: 'R', FL: 'FR' }, rumo = (d) => ({ LL: 'L', LR: 'L', RL: 'R', RR: 'R' })[d] || d;
const base = (lado) => pas.passadas['Trote_' + lado].quadros, naBase = (lado, f) => em([...base(lado), base(lado)[0]], (f - Math.floor(f)) * base(lado).length);

/** o clipe em ciclos, e qual pé pousa primeiro */
function ciclos(tipo, nome) {
  const b = clipe(nome), S = b.map((f) => M.pose(M.daRaiz(f))), V = S.map((s) => [...s.q, ...s.t, ...s.bd, ...s.id, ...s.be, ...s.ie]), v = vel(b);
  for (let i = 1; i < V.length; i++) for (const j of ANG) V[i][j] = V[i - 1][j] + volta(V[i][j] - V[i - 1][j]);
  let de; // o instante em que o corpo começa a ir para onde quer
  if (tipo === 'Sai') de = v.findIndex((x) => x > 40);
  else if (tipo === 'Vira') { de = 5; for (let i = 5; i < v.length - 30; i++) if (v[i] < v[de]) de = i; }
  else de = nome.includes('Light') ? 16 : 31; // os dois pés no chão
  const altura = (i, l) => S[i][l][2], pousos = []; // na inversão, a ponta do pé arrasta e sobe mais: ali só conta passo alto
  for (const l of ['id', 'ie']) { let alto = false; for (let i = de; i < S.length; i++) { if (altura(i, l) > (tipo === 'Vira' ? 13 : 10)) alto = true; else if (alto && altura(i, l) < 6) { alto = false; pousos.push([i, l]); } } }
  pousos.sort((x, y) => x[0] - y[0]); if (pousos.length < 3 || pousos[0][1] === pousos[1][1] || pousos[1][1] === pousos[2][1]) return null;
  let larga = pousos[0][0] - 1; while (larga > de && altura(larga, pousos[0][1]) >= 6) larga--; // onde esse pé deixou o chão
  const t0 = tipo === 'Corre' ? de : Math.max(de, larga - 4), T = [t0, pousos[0][0], pousos[1][0], pousos[2][0]];
  if (T[1] - T[0] < 6) return null; // não chegou a dar o passo: só assentou o pé
  const N = Math.round(FIM / PASSO) + 1, Q = Array.from({ length: N }, (_, i) => { const a = i * PASSO * 2, k = Math.min(2, Math.floor(a)); return em(V, T[k] + (T[k + 1] - T[k]) * (a - k)); });
  return { Q, direito: pousos[0][1] === 'id', T };
}
/** centrada como as outras passadas, com os ângulos na mesma volta que elas; o tombo do corpo cresce um pouco menos */
function acerta({ Q, direito, T }, lado, nome) {
  const c = Q.slice(-13, -1), m = [0, 1].map((k) => c.reduce((s, q) => s + q[k], 0) / c.length), fase = direito ? 0.5 : 0;
  const R = Q.map((q) => q.map((v, j) => j === 0 || j === 1 ? v - m[j] : j === 13 ? v + m[0] : j === 22 ? v - m[0] : j === 14 || j === 23 ? v - m[1] : v));
  let erro = 0; const fim = R.length - 1;
  for (const j of ANG) { const alvo = naBase(lado, fase + FIM)[j], d = Math.round((alvo - R[fim][j]) / 360) * 360; for (const q of R) q[j] += d; }
  for (const j of [3, 6]) { const media = base(lado).reduce((s, q) => s + q[j], 0) / base(lado).length; for (const q of R) q[j] = media + (q[j] - media) * 0.8; }
  for (let i = R.length - 13; i < R.length; i++) { const alvo = naBase(lado, fase + i * PASSO); for (const j of [4, 13, 14, 15, 22, 23, 24]) erro += Math.abs(R[i][j] - alvo[j]); }
  let pulo = 0; for (let i = 1; i < R.length; i++) for (const j of ANG) pulo = Math.max(pulo, Math.abs(R[i][j] - R[i - 1][j]));
  return { Q: R, erro: erro / 13 / 7 + Math.max(0, pulo - 40) / 4, T, nome, vira: Math.abs(R[fim][4] - naBase(lado, fase + FIM)[4]) }; // vira: quanto o quadril ainda teria de girar para entrar na passada
}
const especiais = {}, grava = (nome, Q) => { especiais[nome] = Q.map((q) => q.map((v) => +v.toFixed(1) + 0)); };
const QUAIS = { Sai: (n) => /^Sai_/.test(n) && rumo(n.split('_')[1]), Vira: (n) => /^Vira_/.test(n) && rumo(n.split('_')[2]), Pousa: (n) => /^Corre_.*Light/.test(n) && rumo(n.split('_')[1]), Tomba: (n) => /^Corre_.*Heavy/.test(n) && rumo(n.split('_')[1]) };
for (const [tipo, para] of Object.entries(QUAIS)) {
  const tem = Object.keys(clipes).filter(para).map((n) => ({ n, d: para(n), c: ciclos(/^Corre/.test(n) ? 'Corre' : tipo, n) }));
  for (const { n, c } of tem) if (!c) console.log('  fora:', n);
  for (const [lado, d] of Object.entries(LADO)) for (const pe of 'DE') {
    const vale = []; for (const { n, d: dele, c } of tem) if (c) { if (dele === d && c.direito === (pe === 'D')) vale.push(acerta(c, lado, n)); if (dele === OPOSTO[d] && c.direito !== (pe === 'D')) vale.push(acerta({ ...c, Q: c.Q.map(espelha), direito: !c.direito }, lado, n + ' espelhado')); }
    if (!vale.length) continue;
    const s = vale.filter((x) => x.vira < 65).sort((x, y) => x.erro - y.erro)[0]; if (!s || s.erro > 28) { console.log(`${tipo}_${lado}_${pe}`.padEnd(18), 'nenhuma encaixa'); continue; } // o jogo usa o outro pé, ou o pouso leve
    grava(`${tipo}_${lado}_${pe}`, s.Q); console.log(`${tipo}_${lado}_${pe}`.padEnd(18), s.nome.padEnd(28), 'erro', s.erro.toFixed(1), 'quadros', s.T.join(' '), 'de', vale.length);
  }
  if (tipo === 'Pousa' || tipo === 'Tomba') for (const [diag, reto] of [['Fwd_Left', 'Fwd'], ['Bwd_Left', 'Bwd']]) for (const pe of 'DE') { // o pacote só pousa em quatro lados: a diagonal é o meio do caminho
    const a = especiais[`${tipo}_${reto}_${pe}`], b = especiais[`${tipo}_Left_${pe}`]; if (a && b) grava(`${tipo}_${diag}_${pe}`, a.map((q, i) => q.map((v, j) => (v + b[i][j]) / 2)));
  }
}
pas.especiais = especiais;
pas._leia = pas._leia.replace(/ especiais: .*$/, '') + ' especiais: a arrancada (Sai), a inversão de rumo (Vira) e o pouso já correndo, leve (Pousa) e pesado (Tomba), do Game Animation Sample, da Epic, por Ferramentas/animar/passos.mjs. Vão do apoio até um ciclo e meio depois, 24 quadros por ciclo; _D: o direito é o primeiro pé a pousar, em meio ciclo; _E: o esquerdo.';

/* ---------- diferenças, como as freadas ---------- */
const CAMPOS = ['q', 't', 'c', 'od', 'bd', 'id', 'oe', 'be', 'ie'], angulo = (k, i) => !((k === 'q' || k[0] === 'i') && i < 3);
const firme = (s) => { for (const k of ['bd', 'be']) { const u = prende((s[k][3] - 12) / 38, 0, 1); s[k].push(u * u * (3 - 2 * u)); } return s; }; // com o braço quase reto o giro dele não quer dizer nada
function diferenca(nome, clip, de, n, ganho) {
  const F = clipe(clip).slice(de, de + n).map((f) => firme(M.inteira(M.daRaiz(f)))), B = F[F.length - 1]; if (F.length < n) throw new Error(clip + ' acaba antes');
  const quadros = F.map((s) => CAMPOS.flatMap((k) => s[k].slice(0, k[0] === 'b' ? 4 : 6).map((v, i) => { let d = (angulo(k, i) ? volta(v - B[k][i]) : v - B[k][i]) * (k[0] === 'b' && i === 2 ? s[k][4] : 1); if (k[0] === 'i' && i === 4) d = prende(d, -25, 50); return +d.toFixed(1) + 0; })));
  rea.capturas[nome] = { dur: +((n - 1) / 30).toFixed(3), ganho, quadros };
  let pulo = 0; for (let i = 1; i < n; i++) for (let j = 0; j < 34; j++) pulo = Math.max(pulo, Math.abs(quadros[i][j] - quadros[i - 1][j])); console.log(nome.padEnd(18), clip.padEnd(20), 'quadril', Math.min(...quadros.map((q) => q[2])), 'maior pulo', pulo.toFixed(0));
}
for (const p of 'LR') { const v = vel(clipe('FreiaVeloz_' + p)); diferenca(`Freia_V_${p}`, 'FreiaVeloz_' + p, v.findIndex((x, i) => i && x < 20) - 9, 42, [1, 0.9, 0.6, 0.8, 0.6, 1]); }
for (const [d, n] of Object.entries({ F: 'F', B: 'B', LL: 'LL', RR: 'RL' })) for (const [f, de] of [['Light', 16], ['Heavy', 31]]) for (const p of f === 'Light' ? 'LR' : 'R') diferenca(`Pousa_${d}_${f === 'Light' ? 'leve' : 'pesado'}_${p}`, `Pousa_${n}_${f}_${p}`, de, 40, f === 'Light' ? [1, 0.8, 0.7, 0.9, 0.7, 1] : [1, 0.85, 0.7, 0.9, 0.7, 1]);
const NOTA = ' Freia_V (a freada da corrida rápida) e Pousa_ (os pousos de quem vem de lado, de frente ou de ré e para) são do mesmo pacote, por Ferramentas/animar/passos.mjs.';
if (!rea._leia.includes(NOTA)) rea._leia += NOTA;

// dos pousos pesados só serve o R: no L o tronco dobra tanto que o giro dele salta de um quadro para o outro

/** um clipe por linha, com o fim de linha que o arquivo já tinha */
function salva(arq, o) {
  const crlf = fs.readFileSync(arq).includes('\r\n'), c = Object.entries(o), L = ['{'];
  c.forEach(([k, v], i) => { const fim = i + 1 < c.length ? ',' : ''; if (v && typeof v === 'object' && !Array.isArray(v)) { const d = Object.entries(v); L.push(`${JSON.stringify(k)}:{`, ...d.map(([a, b], j) => `${JSON.stringify(a)}:${JSON.stringify(b)}${j + 1 < d.length ? ',' : ''}`), '}' + fim); } else L.push(`${JSON.stringify(k)}:${JSON.stringify(v)}${fim}`); });
  const t = L.join('\n') + '\n}\n'; JSON.parse(t); fs.writeFileSync(arq, crlf ? t.replaceAll('\n', '\r\n') : t);
}
salva(PASSADAS, pas); salva(REACOES, rea);

// Joga as mesmas lutas no jogo do navegador e no porte e compara tudo, quadro a quadro.
// Uso: JOGO=<pasta do jogo> node comparar.mjs <comparar.exe> <pasta temporária> [lutas por tipo]
import { novaLuta, semente, PERSONAGENS, ESTILOS, T as T3 } from './original.mjs'; import fs from 'node:fs'; import path from 'node:path'; import { execFileSync, spawn } from 'node:child_process'; import { fileURLToPath } from 'node:url';
if (process.argv[5] === undefined) { // o processo principal só divide e junta
  const [, eu, exe, tmp, n = '1'] = process.argv, r = await Promise.all([0, 1, 2, 3, 4, 5].map((g) => new Promise((ok) => { const p = spawn(process.execPath, [eu, exe, tmp, n, String(g)]); let t = ''; p.stdout.on('data', (d) => t += d); p.stderr.on('data', (d) => t += d); p.on('close', () => ok(t)); })));
  const partes = r.map((t) => { try { return JSON.parse(t.trim().split('\n').at(-1)); } catch { console.log(t.slice(-1500)); process.exit(1); } }), soma = (k) => partes.reduce((a, p) => a + p[k], 0), visto = {}, ruins = partes.flatMap((p) => p.ruins); for (const p of partes) for (const k in p.visto) visto[k] = (visto[k] || 0) + p.visto[k];
  console.log(`${soma('iguais')} de ${soma('total')} lutas iguais do começo ao fim (${soma('quadros')} quadros conferidos, maior diferença ${Math.max(...partes.map((p) => p.maior)).toExponential(1)})`);
  const naoSairam = partes.flatMap((p) => p.faltou); console.log(naoSairam.length ? 'combos que o teste não conseguiu montar: ' + naoSairam.join(', ') : 'todos os combos da lista foram feitos'); for (const x of ruins.slice(0, 8)) console.log(' - ' + x); console.log('passou por:', Object.entries(visto).sort((a, b) => b[1] - a[1]).map(([k, n]) => `${k} ${n}`).join(', ')); process.exit(ruins.length ? 1 : 0);
}
const [, , EXE, TMP, N = 1, GRUPO] = process.argv, GRUPOS = 6, dados = fileURLToPath(new URL('../../Content/Dados', import.meta.url)), { pedras } = JSON.parse(fs.readFileSync(dados + '/regras.json')), ids = PERSONAGENS.map((p) => p.id), lutas = []; let s0 = 11;
// computador contra computador
for (let k = 0; k < N; k++) for (const p1 of ids) for (const p2 of ids) for (const nivel of ['facil', 'normal', 'dificil']) lutas.push({ p1, p2, nivel, rounds: 3, tempo: 60, demo: 1, semente: s0 += 7919, quadros: 60 * 60, ap: [] });
// uma pessoa apertando de tudo no teclado, contra o computador e no treino
const T = ['KeyW', 'KeyS', 'KeyA', 'KeyD', 'Space', 'KeyC', 'ShiftLeft', 'KeyJ', 'KeyJ', 'KeyJ', 'KeyJ', 'KeyN', 'KeyN', 'KeyN', 'KeyK', 'KeyK', 'KeyL', 'KeyL', 'KeyU', 'KeyU', 'KeyI', 'KeyO', 'KeyO', 'KeyH', 'KeyF', 'KeyP'];
for (let k = 0; k < N * 2; k++) for (const p1 of ids) for (const p2 of ids) for (const nivel of ['treino', 'normal', 'dificil']) { const r = semente(s0 += 6133), ap = [], fim = {}; for (let q = 100; q < 3600; q++) { for (const t in fim) if (fim[t] === q) { ap.push([q, t, 0]); delete fim[t]; } if (r() < 0.16) { const t = T[Math.floor(r() * T.length)]; if (!(t in fim)) { ap.push([q, t, 1]); fim[t] = q + 1 + Math.floor(r() ** 2 * 60); } } } lutas.push({ p1, p2, nivel, rounds: 3, tempo: 60, demo: 0, semente: s0, quadros: 3600, ap }); }
// controle de Xbox: botões e analógicos ao acaso
for (let k = 0; k < N; k++) for (const p1 of ids) for (const nivel of ['treino', 'normal']) { const r = semente(s0 += 4391), ap = [], fim = {}; for (let q = 100; q < 2400; q++) { for (const t in fim) if (fim[t] === q) { ap.push([q, 'P' + t, 0]); delete fim[t]; } if (r() < 0.14) { const t = [0, 0, 1, 1, 2, 2, 2, 3, 3, 4, 5, 5, 6, 7, 7, 7, 10, 11][Math.floor(r() * 18)]; if (!(t in fim)) { ap.push([q, 'P' + t, 1]); fim[t] = q + 1 + Math.floor(r() ** 2 * 50); } } if (r() < 0.05) ap.push([q, 'X' + Math.floor(r() * 4), Math.round((r() * 2 - 1) * 100) / 100]); } lutas.push({ p1, p2: ids[k % 3], nivel, rounds: 3, tempo: 60, demo: 0, semente: s0, quadros: 2400, ap }); }
// cada combo da lista, no chão e no ar: joga no original apertando na hora certa, guarda os apertos e repete nos dois
const faltou = []; if (+GRUPO === 0) for (const p of PERSONAGENS) for (const ar of [false, true]) for (const [nome, cmd] of ESTILOS[p.golpes][ar ? 'ar' : 'combos']) {
  const L = { p1: p.id, p2: 'dedos', nivel: 'treino', rounds: 1, tempo: 0, demo: 0, semente: s0 += 101, quadros: 420, ap: [] }; let achou = false, k = 0, solta = []; const { quadro, tecla, a } = novaLuta({ ...L, demo: false, pedras }, (e) => { if (e.toLowerCase() === `aviso 0 ${nome.toLowerCase()}!`) achou = true; });
  const faz = (q, t, d) => { L.ap.push([q, t, d]); tecla(t, d); }; let nAntes = -1, em = 122;
  for (let q = 0; q < 420; q++) {
    for (const x of solta.filter((x) => x[0] === q)) faz(q, x[1], 0); if (q === 120) faz(q, ar ? '@ar' : '@perto', 1);
    if (k > 0 && k < cmd.length && a.estado === 'ataque' && a.n !== nAntes && a.t > 0.05) { nAntes = a.n; em = q + 1; }
    if (q === em && k < cmd.length) { const c = cmd[k++], dir = 'fu'.includes(c) ? 'KeyW' : 'tb'.includes(c) ? 'KeyS' : null; if (dir) { faz(q, dir, 1); solta.push([q + 3, dir]); } const t = c === 'k' ? 'KeyK' : c === 'h' ? 'KeyO' : 'sft'.includes(c) ? 'KeyJ' : 'KeyN'; faz(q, t, 1); solta.push([q + 3, t]); }
    quadro(1 / 60, false);
  }
  if (!achou) faltou.push(p.id + ' ' + nome); lutas.push({ ...L, de: 0 });
}
// disputa de raios, vencida e perdida, e o fim do tempo
for (const p1 of ids) for (const aperta of [0, 4, 9]) { const ap = [[150, '@longe', 1], [151, '@raio', 1], [151, 'KeyI', 1], [153, 'KeyI', 0], [420, '@fim', 1]]; if (aperta) for (let q = 200; q < 400; q += aperta) ap.push([q, 'KeyJ', 1], [q + 1, 'KeyJ', 0]); ap.sort((x, y) => x[0] - y[0]); lutas.push({ p1, p2: ids[aperta % 3], nivel: 'normal', rounds: 3, tempo: 60, demo: 0, semente: s0 += 977, quadros: 900, ap }); }
// cada especial contra cada rival, no meio da arena, no canto e no alto: no treino a cena vai até o fim; valendo, o golpe mata e entra a cena final
for (const p1 of ids) for (const p2 of ids) for (const [x, y] of [[0, 0], [70, 0], [-30, 9]]) for (const nivel of ['treino', 'normal']) lutas.push({ p1, p2, nivel, rounds: 1, tempo: 60, demo: 0, semente: s0 += 389, quadros: 2100, ap: [[130, '@cena' + (nivel === 'treino' ? 1000 : 300) + ',' + x + ',' + y, 1]] });
const minhas = lutas.filter((_, k) => lutas[k].de === undefined ? k % GRUPOS === +GRUPO : lutas[k].de === +GRUPO); lutas.length = 0; lutas.push(...minhas); const ARQ = path.join(TMP, `lutas${GRUPO}.txt`);
fs.writeFileSync(ARQ, lutas.map((l) => [l.p1, l.p2, l.nivel, l.rounds, l.tempo, l.demo, l.semente, l.quadros, l.ap.length, ...l.ap.flat()].join(' ')).join('\n') + '\n');
const saida = path.join(TMP, `porte${GRUPO}.txt`); execFileSync(EXE, [dados, ARQ, saida], { stdio: 'inherit' });
const porte = fs.readFileSync(saida, 'utf8').split('\n'); let i = 0, iguais = 0, quadros = 0, maior = 0; const visto = {}, ruins = [];
// o Dedos daqui não tem ki: os sons dele são outros, tocados nas mesmas horas, e os do ar não existem lá
const TROCA = { sonico: 'barreira', voo_som: 'voo', campo: 'ki', ar: 'ki', decola_forte: 'decola' };
const limpa = (s) => s.split('|').filter((x) => x && !/^som (esp_saca|esp_vento|ar_suga|ar_some|ar_solta|campo_mao)$/.test(x)).map((x) => x.toLowerCase().replace(/^som (\w+)$/, (m, n) => 'som ' + (TROCA[n] || n))).join('|');
const CAMPOS = ['fase', 'tFase', 'tempo', 'choque', 'tiros', 'vit1', 'vit2', ...[1, 2].flatMap((k) => ['estado', 't', 'x', 'y', 'z', 'vx', 'vy', 'vz', 'dx', 'dz', 'vida', 'ki', 'hab', 'invul', 'n', 'perseg', 'comboTomado', 'dano', 'maiorCombo', 'laser'].map((c) => c + k)), 'trecho', 'tCena', 'cenaFinal', ...['camera', 'mira'].flatMap((c) => ['x', 'y', 'z'].map((e) => c + e)), 'fov', 'k', ...['fera', 'goela', 'garra0', 'garra3', 'ponta0', 'ponta6', 'ponta8'].flatMap((c) => ['x', 'y', 'z'].map((e) => c + e))];
const cena = (c) => { if (!c) return []; const F = c.fera, G = F?.g.visible && c.t > 0 ? /* no instante zero ela ainda não foi posta no lugar */ (F.g.updateMatrixWorld(true), [F.g.position, F.goela(v3()), F.garra(0, v3()), F.garra(3, v3()), F.ponta(0, v3()), F.ponta(6, v3()), F.ponta(8, v3())].flatMap((p) => p.toArray())) : []; visto['cena ' + c.a.cfg.especial.cena + (c.roteiro[c.roteiro.length - 1].dur === Infinity ? ' final' : '')] = (visto['cena ' + c.a.cfg.especial.cena + (c.roteiro.at(-1).dur === Infinity ? ' final' : '')] || 0) + 1; return [c.i, c.t, +(c.roteiro.at(-1).dur === Infinity), ...c.cam.pos.toArray(), ...c.cam.olha.toArray(), c.cam.fov, c.cam.k, ...G]; }, v3 = () => new T3.Vector3();
for (const L of lutas) {
  let d = ''; const { jogo, quadro, tecla } = novaLuta({ ...L, demo: !!L.demo, pedras }, (e) => { d += '|' + e; }); i++; let ka = 0, historia = [], erro = null, comeco = null; const inicio = i; d = '';
  for (let q = 0; q < L.quadros && !erro; q++) {
    d = ''; while (ka < L.ap.length && L.ap[ka][0] === q) { tecla(L.ap[ka][1], L.ap[ka][2]); ka++; } try { quadro(1 / 60, false); } catch (e) { ruins.push(`${L.p1} x ${L.p2} ${L.nivel} ${L.demo ? 'computador' : 'teclado'} semente ${L.semente}, quadro ${q}: o original parou com erro: ${e.message}\n     estados: ${jogo.l.map((l) => l.estado + ' ' + l.t.toFixed(3) + ' antes ' + l.antes?.estado).join(' / ')}; ultimos eventos: ${historia.slice(-6).join(' ; ')}`); erro = 'x'; break; } quadros++; if (d) historia.push(q + d);
    const meu = [jogo.fase, jogo.tFase, jogo.tempo ?? -1, jogo.choque ? jogo.choque.pos : -1, jogo.projeteis.length, ...jogo.vit, ...jogo.l.flatMap((l) => [l.estado, l.t, l.pos.x, l.pos.y, l.pos.z, l.vel.x, l.vel.y, l.vel.z, l.dir.x, l.dir.z, l.vida, l.ki, l.hab, l.invul, l.n, l.perseg, l.comboTomado, l.stats.dano, l.stats.maiorCombo, l.cargaL]), ...cena(jogo.cine)];
    const [nums, ev] = porte[i + q].split('\t'), dele = nums.split(' ');
    if (jogo.choque) visto['disputa de raios'] = (visto['disputa de raios'] || 0) + 1; for (const e of d.split('|')) if (/^letreiro (tempo|empate|k\.o)/i.test(e)) visto[e.slice(9)] = (visto[e.slice(9)] || 0) + 1;
    for (const l of jogo.l) visto[l.estado] = (visto[l.estado] || 0) + 1; for (const e of d.split('|')) if (/^aviso/.test(e)) { const k = e.slice(8); visto[k] = (visto[k] || 0) + 1; }
    if (dele.length !== meu.length) erro = `quantidade de números: original ${meu.length}, porte ${dele.length}`;
    for (let c = 0; c < meu.length && !erro; c++) if (typeof meu[c] === 'string') { if (meu[c] !== dele[c]) erro = `${CAMPOS[c]}: original ${meu[c]}, porte ${dele[c]}`; } else { const dif = Math.abs(meu[c] - dele[c]); if (dif > 1e-3) erro = `${CAMPOS[c]}: original ${meu[c]}, porte ${dele[c]}`; else { maior = Math.max(maior, dif); if (dif > 1e-8 * Math.max(1, Math.abs(meu[c])) && !comeco) comeco = `${CAMPOS[c]} no quadro ${q}, ${dif.toExponential(1)}, ${jogo.l.map((l) => l.estado).join('/')}`; } }
    if (!erro && limpa(d) !== limpa(ev)) erro = `sons e avisos: original ${limpa(d)} / porte ${limpa(ev)}`;
    if (erro) ruins.push(`${L.p1} x ${L.p2} ${L.nivel} ${L.demo ? 'computador' : 'teclado'} semente ${L.semente}, quadro ${q}: ${erro}\n     começou em ${comeco}\n     estados: ${jogo.l.map((l) => l.estado + ' ' + l.t.toFixed(3)).join(' / ')}`);
  }
  if (!erro) iguais++; i = inicio + L.quadros;
}
console.log(JSON.stringify({ iguais, total: lutas.length, quadros, maior, ruins, visto, faltou })); process.exit(0);

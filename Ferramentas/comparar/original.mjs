// Põe para rodar, sem tela, a luta do jogo do navegador: o código é o próprio src/, incluindo o laço de main.js.
import { JOGO } from '../animar/gancho.mjs';
import fs from 'node:fs'; import { pathToFileURL } from 'node:url';
// as mesmas contas do Regras.h com DK_COMPARAR
if (!process.env.CONTAS_NORMAIS) {
  Math.exp = (x) => { const y = x / 1024; let r = 1; for (let i = 10; i > 0; i--) r = 1 + r * y / i; for (let i = 0; i < 10; i++) r *= r; return r; };
  Math.hypot = (...v) => { let t = 0; for (const x of v) t += x * x; return Math.sqrt(t); };
  Math.acos = (x) => { let t = Math.sqrt((1 - x) / (1 + x + 1e-300)); for (let i = 0; i < 4; i++) t = t / (1 + Math.sqrt(1 + t * t)); let r = 0; for (let k = 15; k >= 0; k--) r = 1 / (2 * k + 1) - r * t * t; return r * t * 32; };
}
const do_jogo = (f) => import(pathToFileURL(JOGO + '/src/' + f).href);
export const T = await import('three'), { Lutador, REGRAS } = await do_jogo('lutador.js'), { IA, NIVEIS } = await do_jogo('ia.js'), { Entrada } = await do_jogo('entrada.js'), { PERSONAGENS } = await do_jogo('personagens.js'), { Arena } = await do_jogo('arena.js'), { Especial } = await do_jogo('especial.js'), { ESTILOS } = await do_jogo('golpes.js');
const nada = new Proxy(function () {}, { get: (t, k) => k === Symbol.toPrimitive ? () => 0 : k === 'then' ? undefined : k === Symbol.iterator ? function* () {} : nada, apply: () => nada, construct: () => nada, set: () => true, has: () => true });
document.body = nada; document.querySelectorAll = () => []; document.activeElement = null;
const V = (x = 0, y = 0, z = 0) => new T.Vector3(x, y, z);
const texto = fs.readFileSync(JOGO + '/src/main.js', 'utf8').replace(/\r/g, ''), corte = (de, ate) => { const i = texto.indexOf(de), j = texto.indexOf(ate, i); if (i < 0 || j < 0) throw new Error('main.js mudou: não achei ' + (i < 0 ? de : ate)); return texto.slice(i, j); };
const FONTE = [corte('const jogo = window.jogo = {', '\nconst OPCOES'), corte("const NUMERO = ['',", '// desenha os botões'), corte('const NADA = ', '/* ---------- câmera'), corte('function limparProjeteis()', '\nfunction irMenu'), corte('let sobra = 0;', '// usado nos testes: avança')].join('\n');

/** gerador igual ao do comparar.cpp */
export const semente = (s) => () => { s = (s * 16807) % 2147483647; return s / 2147483647; };
/** op: { p1, p2, nivel, rounds, tempo, demo, semente }. aoEvento(texto) recebe sons, falas e avisos */
export function novaLuta(op, aoEvento = () => {}, cenaReal = false) {
  const sorte = semente(op.semente); let vez = null; Math.random = () => (vez ? vez() : 0.5);
  if (!IA.prototype.original) { IA.prototype.original = IA.prototype.pensar; } IA.prototype.pensar = function (...a) { vez = sorte; const r = this.original(...a); vez = null; return r; };
  globalThis.aoTocar = (n) => aoEvento('som ' + n);
  const pedras = op.pedras.map((p) => ({ ...p, viva: true, x0: p.x, z0: p.z, malha: { visible: true, position: V(p.x, 0, p.z) } }));
  const arena = { pedras, pedraEm: Arena.prototype.pedraEm, dentro: Arena.prototype.dentro, marcar() {}, atualizar() {}, tempestade() {}, ceu: { visible: true, position: V() }, reiniciar() { for (const p of pedras) { p.viva = true; p.x = p.x0; p.z = p.z0; } } };
  const fx = new Proxy({ tremor: 0, dl: [], quebrar(p) { p.viva = false; } }, { get: (t, k) => k in t ? t[k] : nada, set: (t, k, v) => (t[k] = v, true) });
  const ouvintes = {}; globalThis.addEventListener = (n, f) => { (ouvintes[n] ||= []).push(f); }; const entradas = [new Entrada(), new Entrada({}, -1)]; globalThis.addEventListener = () => {};
  const amb = { cena: nada, arena, fx, entradas, entrada: entradas[0], entrada2: entradas[1], IA, NIVEIS, REGRAS, T, THREE: T, V, URLSearchParams, location, PASSO: 1 / 60, calmo: false, cam: { position: V(0, 3, 20) }, cenario: [], vistas: [{ yaw: 0 }, { yaw: 0 }], partida: false, claro: 0,
    duracaoFala: () => 1.5, falaPara: () => null, quemComeca: (a) => a, tocar: (n) => aoEvento('som ' + n), dizer: (id, e) => { if (id === 'narrador') aoEvento('narrador ' + e); }, letreiro: (s) => aoEvento('letreiro ' + s),
    estoura: () => aoEvento('som blast_forte'), voltarArena: () => arena.reiniciar(), novoTiro: () => new T.Object3D(), novaBola: () => new T.Object3D(), novoLaser: () => new T.Object3D(), encerrarOriginal: nada, window: {}, FOGO: { cor: '#f80' },
    Especial: cenaReal ? Especial : class { // a mesma cena provisória do porte
      constructor(jogo, a, v) { Object.assign(this, { jogo, a, v, t: 0, n: 0, cam: { pos: V(), olha: V() }, dano: DANO[a.cfg.especial.cena] }); for (const l of [a, v]) { l.pararRaio(); l.sopro = null; l.muda('cine'); l.vel.set(0, 0, 0); l.dashing = false; l.gelo.visible = false; } jogo.fala(a, 'especial_acerto'); }
      passo(dt) { const { a, v, jogo } = this; this.t += dt; for (const l of [a, v]) { l.t += dt; l.tRajada += dt; l.brilhoHit -= dt; } v.tCombo = 1;
        while (this.n < 10 && this.t > 0.15 + this.n * 0.2) { this.n++; const d = this.dano / 10 * (a.multDano ?? 1) * a.cfg.energia; v.vida = Math.max(1, v.vida - d); v.brilhoHit = 0.1; v.comboTomado++; a.stats.golpes++; a.stats.dano += d; a.stats.maiorCombo = Math.max(a.stats.maiorCombo, v.comboTomado); if (v.vida <= 1) this.matou = true; aoEvento('som punho_forte'); }
        if (this.t < 2.4) return; jogo.cine = null; for (const l of [a, v]) { l.pos.y = Math.max(0, l.pos.y); l.vel.set(0, 0, 0); } a.invul = 0.5; a.muda('livre'); v.muda('caido'); v.comboTomado = 0; a.perseg = 0; arena.dentro(a.pos); arena.dentro(v.pos); if (this.matou && !jogo.treino) { v.vida = 0; jogo.nocaute(v, a); } }
    } };
  const { jogo, quadro, iniciarRound } = new Function('amb', 'with (amb) { ' + FONTE.replace('const jogo = window.jogo = ', 'const jogo = ') + '\n return { jogo, quadro, iniciarRound }; }')(new Proxy(amb, { has: (t, k) => typeof k === 'string' && (k in t || !(k in globalThis)) && k !== 'amb', get: (t, k) => k === Symbol.unscopables ? undefined : k in t ? t[k] : nada, set: (t, k, v) => (t[k] = v, true) }));
  jogo.fala = (l, ev) => { if (ev) aoEvento(`fala ${jogo.l.indexOf(l)} ${ev}`); return !!ev; }; jogo.aviso = (l, s) => aoEvento(`aviso ${jogo.l.indexOf(l)} ${s}`);
  jogo.l = [op.p1, op.p2].map((id) => { // o corpo de mentira devolve pontos fixos em relação ao lutador; o comparar.cpp usa os mesmos
    const cfg = PERSONAGENS.find((p) => p.id === id), l = Object.create(Lutador.prototype), lado = (k) => V(-l.dir.z, 0, l.dir.x).multiplyScalar(k);
    const corpo = { raiz: nada, baque: { bate() {} }, espada: cfg.espada ? { ponta: (v) => v.copy(l.pos).add(V(0, 1.2, 0)).addScaledVector(l.dir, 1.5), base: (v) => v.copy(l.pos).add(V(0, 1.2, 0)), g: { getWorldPosition: (v) => v.copy(l.pos) } } : null, j: new Proxy({}, { get: () => ({ getWorldPosition: (v) => v.copy(l.pos), getWorldQuaternion: (q) => q, position: V(), quaternion: new T.Quaternion() }) }),
      mao: (s, v) => v.copy(l.pos).add(V(0, 1.2, 0)).addScaledVector(l.dir, 0.5).add(lado(s === 'R' ? 0.2 : -0.2)), rosto: (s, v) => v.copy(l.pos).add(V(0, 1.65, 0)).addScaledVector(l.dir, 0.1).add(lado(s * 0.03)) };
    Object.assign(l, { cfg, corpo, jogo, pod: cfg.poderes, corR: cfg.corRaio || cfg.cor, pos: V(), vel: V(), dir: V(0, 0, 1), frente: V(0, 0, 1), d3: V(), aura: { atualizar() {}, alvo: 0 }, gelo: { visible: false }, rv: { mostrar() {}, esconder() {}, luz: {} }, rv2: { mostrar() {}, esconder() {}, luz: {} } });
    l.desenhar = function () { if (this.laser && this.estado !== 'laser') this.pararRaio(); }; l.reset(V()); return l; });
  const [a, b] = jogo.l; a.alvo = b; b.alvo = a; const parado = !!NIVEIS[op.nivel].parado;
  Object.assign(jogo, { demo: !!op.demo, dois: false, nivel: op.nivel, treino: parado, vit: [0, 0], round: 1, alvo: parado ? 1 : (op.rounds + 1) / 2, limite: parado ? null : op.tempo || null, pausado: false, andar: null });
  entradas[0].ativa = true; aoEvento('som gongo'); iniciarRound();
  const pad = { connected: true, index: 0, id: 'xbox', mapping: 'standard', axes: [0, 0, 0, 0], buttons: Array.from({ length: 16 }, () => ({ pressed: false, value: 0 })) }; let temPad = false; Object.defineProperty(globalThis, 'navigator', { configurable: true, value: { getGamepads: () => temPad ? [pad] : [] } });
  // além das teclas: P<n> botão do controle, X<n> analógico, @perto e @ar põem os dois lado a lado, @longe afasta e enche o ki dos dois, @raio faz o rival soltar o raio, @fim deixa 0,5 s no relógio
  const tecla = (code, desce) => {
    if (code[0] === 'P') { temPad = true; const b = pad.buttons[+code.slice(1)]; b.pressed = !!desce; b.value = desce; return; } if (code[0] === 'X') { temPad = true; pad.axes[+code.slice(1)] = desce; return; }
    if (code === '@perto' || code === '@ar') { const y = code === '@ar' ? 9 : 0; a.pos.set(0, y, 1.6); b.pos.set(0, y, 0); a.vel.set(0, 0, 0); b.vel.set(0, 0, 0); return; } if (code === '@longe') { a.pos.set(0, 0, 14); b.pos.set(0, 0, -14); a.ki = b.ki = 100; return; } if (code === '@raio') { b.pararRaio(); b.muda('livre'); b.mirar(1); b.iniciarRaio(); return; } if (code === '@fim') { jogo.tempo = 0.5; return; }
    for (const f of ouvintes[desce ? 'keydown' : 'keyup'] || []) f({ code, repeat: false, preventDefault() {} }); };
  return { jogo, quadro, tecla, a, b };
}
export const DANO = Object.fromEntries(JSON.parse(fs.readFileSync(new URL('../../Content/Dados/personagens.json', import.meta.url))).personagens.map((p) => [p.especial.cena, p.especial.dano]));

// Deixa o código do jogo do navegador rodar no Node, sem tela: só o esqueleto e as poses interessam aqui.
import { registerHooks } from 'node:module';
import fs from 'node:fs';
import { pathToFileURL, fileURLToPath } from 'node:url';
export const JOGO = process.env.JOGO; if (!JOGO) throw new Error('Diga onde está o jogo original: JOGO=<pasta>');
const TRES = pathToFileURL(JOGO + '/vendor/three.module.js').href;
registerHooks({
  resolve: (s, c, n) => s === 'three' ? { url: TRES, format: 'module', shortCircuit: true } : n(s, c),
  load: (u, c, n) => { if (!/\/(src|vendor)\/[^/]+\.js$/.test(u)) return n(u, c); let s = fs.readFileSync(fileURLToPath(u), 'utf8');
    // todos os golpes pelo nome que têm no código, e um aviso a cada som pedido
    if (u.endsWith('/src/golpes.js')) s += '\nexport const TODOS = { ' + [...s.matchAll(/[\s,](\w+) = (?:G\(|\{ \.\.\.kiPerto)/g)].map((m) => m[1]).join(', ') + ' };';
    if (u.endsWith('/src/som.js')) s = s.replace('export function tocar(n) {', 'export function tocar(n) { globalThis.aoTocar?.(n);') + '\nexport { SONS, LACOS };';
    if (u.endsWith('/src/som.js')) s = s.replace('export function dizer(id, ev) {', 'export function dizer(id, ev) { globalThis.aoDizer?.(id, ev);').replace('export const duracaoFala = (id, ev) => ', 'export const duracaoFala = (id, ev) => globalThis.duracaoFixa ?? ');
    if (u.endsWith('/src/lutador.js')) s += '\nexport { INVESTIDA };';
    return { format: 'module', source: s, shortCircuit: true }; },
});
const nada = new Proxy(function () {}, { get: (t, k) => k === Symbol.toPrimitive ? () => 0 : k === 'then' ? undefined : nada, apply: () => nada, set: () => true });
globalThis.document = { createElementNS: () => nada, createElement: () => nada, querySelector: () => nada, addEventListener() {}, hidden: false }; globalThis.window = globalThis.self = globalThis; globalThis.addEventListener ??= () => {};
globalThis.matchMedia = () => ({ matches: false }); globalThis.location = { search: '' }; globalThis.ProgressEvent = class {};
const original = globalThis.fetch;
globalThis.fetch = async (u, o) => { const s = String(u?.url || u); if (!s.startsWith('file:')) return original(u, o); return new Response(fs.readFileSync(fileURLToPath(s))); };

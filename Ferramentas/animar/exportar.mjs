// Tira do jogo do navegador todos os números da luta e grava em Content/Dados. Uso: JOGO=<pasta do jogo> node exportar.mjs <pasta Content/Dados>
import { JOGO } from './gancho.mjs';
import fs from 'node:fs'; import path from 'node:path'; import { pathToFileURL } from 'node:url';
const do_jogo = (f) => import(pathToFileURL(JOGO + '/src/' + f).href), T = await import('three');
const { REGRAS, INVESTIDA } = await do_jogo('lutador.js'), { ESTILOS, TODOS, CUSTO_KI } = await do_jogo('golpes.js'), { PERSONAGENS } = await do_jogo('personagens.js'), { NIVEIS } = await do_jogo('ia.js'), { lerGolpe } = await do_jogo('modelo.js');
const { Arena, RAIO_ARENA, TETO } = await do_jogo('arena.js');
const nomeDe = new Map(Object.entries(TODOS).map(([k, g]) => [g, k])), id = (g) => { if (!nomeDe.has(g)) throw new Error('golpe sem nome'); return nomeDe.get(g); };
const mapa = (o, f) => Object.fromEntries(Object.entries(o).map(([k, v]) => [k, f(v)]));
const arena = new Arena(new T.Scene());
// dano somado de cada especial (sem o final), medido por ../comparar/especiais.mjs
const DANO = JSON.parse(process.env.DANO || '{"aco":429,"flash":305,"tempestade":305}');
const pasta = process.argv[2], grava = (n, o) => fs.writeFileSync(path.join(pasta, n), JSON.stringify(o, null, 1).replace(/\[\s+("[^\]{}]*?")\s+\]/g, (m, a) => '[' + a.replace(/\s*\n\s*/g, ' ') + ']') + '\n');
grava('regras.json', { _leia: 'Metros e segundos. Mude aqui: o jogo lê ao abrir.', regras: { ...REGRAS, custoKiCombo: CUSTO_KI, raioArena: RAIO_ARENA, teto: TETO },
  niveis: Object.entries(NIVEIS).map(([k, n]) => ({ id: k, ...n })), pedras: arena.pedras.map((p) => ({ x: p.x, z: p.z, r: p.r, h: p.h })) });
grava('golpes.json', { _leia: 'bate = quando acerta, dur = duração, lanca = arremessa, altura = 1 joga para cima e -1 para baixo. Nos combos: s soco, f cima + soco, t baixo + soco, c chute, u cima + chute, b baixo + chute, k ki, h habilidade.',
  investida: { bate: INVESTIDA.bate, dur: INVESTIDA.dur, dano: INVESTIDA.dano, lanca: INVESTIDA.lanca, carga: INVESTIDA.carga, alcance: INVESTIDA.alcance },
  golpes: mapa(TODOS, ({ anim, ...g }) => { const L = lerGolpe(anim); return { ...g, zona: L.zona, lado: L.lado, varre: L.varre, membro: L.membro }; }),
  estilos: mapa(ESTILOS, (E) => { const combos = (L) => L.map(([nome, cmd, gs]) => ({ nome, cmd, golpes: gs.map(id) })); return { combos: combos(E.combos), ar: combos(E.ar), solto: mapa(E.solto, (v) => v.map(id)), fecha: mapa(E.fecha, id), fim: mapa(E.fim, id), nomes: E.nomes, forte: mapa(E.forte, id), forteC: mapa(E.forteC, id), persegue: E.persegue.map(id), persegueC: E.persegueC.map(id), some: id(E.some) }; }) });
grava('personagens.json', { personagens: PERSONAGENS.map((p) => ({ id: p.id, nome: p.nome, estilo: p.estilo, altura: p.altura, forca: p.forca, velocidade: p.velocidade, energia: p.energia, golpes: p.golpes, raio: p.raio, cor: p.cor, corRaio: p.corRaio, corUI: p.corUI, espada: !!p.espada, capa: !!p.capa, repouso: p.repouso, postura: p.postura, poderes: p.poderes, especial: { ...p.especial, dano: DANO[p.especial.cena] ?? 0 } })) });
// quantas gravações cada som tem, os sons contínuos e quando cada fala sai
const { SONS, LACOS } = await do_jogo('som.js'), { ROTEIRO } = await do_jogo('falas.js');
grava('sons.json', { sons: SONS, lacos: LACOS, falas: mapa(ROTEIRO, (R) => Object.fromEntries(R.falas.map((f) => [f.evento, { chance: f.chance, prio: f.prio, espera: f.espera }]).reverse())) });
console.log(Object.keys(TODOS).length, 'golpes,', arena.pedras.length, 'pedras'); process.exit(0);

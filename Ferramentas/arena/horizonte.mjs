// O chão e as luzes da cidade que se vê além do mapa da Praça Sete e não se alcança: Belo Horizonte de verdade em volta, até a Serra do Curral, no fim da Afonso Pena. Os prédios, as casas e as árvores são de cidade.mjs; os carros, de transito.mjs; a parte que se alcança, de entorno.mjs.
// Os lugares, as ruas e o relevo vêm de horizonte_dados.json (horizonte_dados.mjs); o desenho do asfalto, da terra e das luzes é de Ferramentas/materiais/horizonte.hlsl.
// Uso: node horizonte.mjs <pasta do projeto>: grava Fonte/Praca/SM_Horizonte_0 a 7 (e, com "leve" no fim, SM_Horizonte_L_0 a 7), uma fatia do círculo cada, para a placa de vídeo só desenhar as que estão na frente; depois, importar.py horizonte (ou horizonte_leve).
// Metros, contados do Pirulito, y para cima. U0 = lugar | U1 = sorteio e tipo | U2 = dois números de cada tipo.
// Tipos: 2 terra (U0 = x e z; U2 = quanto há de cidade ali, altura), 3 lâmpada de rua (U0 de -1 a 1), 4 luz vermelha de topo (U0 de -1 a 1), 5 rua (U0 = metros ao longo e, na largura, de -1 a 1; além de 1 é calçada; U2 = largura, distância).
import { mkdirSync } from 'node:fs';
import { D, BORDA, FIM, FATIAS, sorteio, sv, chao, meiaRua, sobeRua, pedacos, vazio, ponto, tri, quadra, grava, contorno, meio } from './horizonte_base.mjs';
import { escolhe } from './entorno.mjs';
const LEVE = process.argv[3] === 'leve'; // a versão da qualidade baixa: as luzes têm um triângulo em vez de dois, e a calçada acaba antes. O relevo e o asfalto são os mesmos, senão os prédios e os carros afundariam neles
const ale = sorteio(5), F = Array.from({ length: FATIAS }, vazio), fatia = (x, z) => F[Math.floor(((Math.atan2(z, x) / (2 * Math.PI) + 1 + 0.5 / FATIAS) % 1) * FATIAS) % FATIAS];
/** uma luz: um losango miudinho, que o material abre até r metros, sempre virado para a câmera (horizonte.hlsl) */
const luz = (x, y, z, r, tipo) => { const M = fatia(x, z), d = Math.hypot(x, z), c = [-x / d, 0, -z / d], l = [-c[2], c[0]], s = ale(), g = 0.02, q = (LEVE ? [[-1.07, -0.62], [1.07, -0.62], [0, 1.24]] /* a mesma área do losango */ : [[-1, 0], [0, -1], [1, 0], [0, 1]]).map(([a, b]) => ponto(M, [x + l[0] * a * g, y + b * g, z + l[1] * a * g], c, a, b, s, tipo, d, r)); if (LEVE) tri(M, ...q); else quadra(M, q); };

// ---------- as luzes vermelhas no topo dos prédios altos: a antena é de cidade.mjs, que usa a mesma conta ----------
export const antena = (alto, c) => alto > 78 && (Math.abs(Math.sin(c[0] * 12.9898 + c[1] * 78.233)) * 43758.5453) % 1 < 0.55 ? 6 + 12 * ((Math.abs(Math.sin(c[0] * 3.17 + c[1] * 9.71)) * 9731.17) % 1) : 0;
/** a altura do prédio k de horizonte_dados.json na tela: a partir de 900 m eles sobem um quarto, para aparecerem por cima dos da frente */
export const altura = (q, d) => q[0] / 10 * (1 + 0.25 * sv(400, 900, d));

if (process.argv[1]?.endsWith('horizonte.mjs')) {
  const { feitos: daqui } = escolhe();
  for (const [k, q] of D.predios.entries()) { const P = contorno(q), c = meio(P), d = Math.hypot(...c); if (d > FIM - 200 || daqui.has(k)) continue; const alto = altura(q, d), h = antena(alto, c); if (h) luz(c[0], Math.min(...P.map((p) => chao(...p))) + alto + h + 0.6, c[1], Math.max(0.5, d * 0.0013), 4); }

  // ---------- as ruas: o asfalto, a calçada e um cordão de lâmpadas ----------
  const cheio = new Map(), casa = (x, z) => Math.round(x / 250) + ',' + Math.round(z / 250); let lampadas = 0, sobra = 0;
  for (const [larg, ...v] of D.ruas) for (let i = 0; i + 3 < v.length; i += 2) {
    const a = [v[i], v[i + 1]], b = [v[i + 2], v[i + 3]], l = Math.hypot(b[0] - a[0], b[1] - a[1]); if (l < 1) continue; const u = [(b[0] - a[0]) / l, (b[1] - a[1]) / l], w = larg * 1.25, da = Math.hypot(...a), db = Math.hypot(...b), beira = Math.max(da, db), meia = meiaRua(larg);
    for (let s = sobra; ; ) { const x = a[0] + u[0] * s, z = a[1] + u[1] * s, d = Math.hypot(x, z), passo = 42 + d * 0.013; if (s > l) { sobra = Math.min(s - l, 60); break; } s += passo; if (d < BORDA + 5 || d > FIM - 300) continue; const lado = (lampadas % 2 ? 1 : -1) * (d < 1700 ? meia - 1.2 : w * 0.32); luz(x - u[1] * lado, chao(x, z) + 9, z + u[0] * lado, Math.max(0.35, d * 0.00085), 3); lampadas++; const k = casa(x, z); cheio.set(k, (cheio.get(k) ?? 0) + passo); }
    if (beira > (larg < 24 ? 2600 : 6500) || Math.min(da, db) + l < BORDA) continue; let e = u; if (e[0] < 0 || (e[0] === 0 && e[1] < 0)) e = e.map((x) => -x); // e: o rumo não depende do sentido do trecho, para os faróis passarem de um para o outro
    const N = pedacos(l, beira), h = beira < 2600 ? meia : w * 0.36;
    for (let k = 0; k < N; k++) {
      const p = [k / N, (k + 1) / N].map((t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]), d = Math.hypot((p[0][0] + p[1][0]) / 2, (p[0][1] + p[1][1]) / 2); if (d < BORDA - 1) continue; const M = fatia(...p[0]);
      const faixa = (v0, v1, baixa) => quadra(M, [[p[0], v0], [p[1], v0], [p[1], v1], [p[0], v1]].map(([o, t]) => ponto(M, [o[0] - e[1] * t * h, chao(...o) + sobeRua(larg, Math.hypot(...o)) - baixa, o[1] + e[0] * t * h], [0, 1, 0], o[0] * e[0] + o[1] * e[1], t, 0.5, 5, h * 2, d)));
      faixa(-1, 1, 0); if (d > 545 && d < (LEVE ? 900 : 1900)) { const c = 1 + 3.4 / h; faixa(-c, -1, 0.035); faixa(1, c, 0.035); } // a calçada fica um pouco mais baixa: no cruzamento, quem passa por cima é o asfalto da outra rua. Até 545 m ela é de entorno.mjs
    }
  }
  const cidade = (x, z) => { let m = 0; for (const [a, b] of [[0, 0], [125, 0], [-125, 0], [0, 125], [0, -125]]) m += Math.min(1, (cheio.get(casa(x + a, z + b)) ?? 0) / 700) / 5; return m; };

  // ---------- a terra, em anéis cada vez mais largos, e as luzes das antenas da serra ----------
  const VOLTA = 256, PERTO = [434, 438, 442.5, 450, 470, 495, 520], ANEIS = 58, raio = (j) => j < PERTO.length ? PERTO[j] : 520 * (FIM / 520) ** ((j - PERTO.length + 1) / (ANEIS - PERTO.length + 1));
  for (let f = 0; f < FATIAS; f++) { const M = F[f], por = VOLTA / FATIAS, id = []; for (let j = 0; j <= ANEIS; j++) for (let i = 0; i <= por; i++) { const a = ((f - 0.5) * por + i) / VOLTA * 2 * Math.PI, r = raio(j), x = Math.cos(a) * r, z = Math.sin(a) * r, e = Math.max(20, r * 0.012), N = [chao(x - e, z) - chao(x + e, z), 2 * e, chao(x, z - e) - chao(x, z + e)], l = Math.hypot(...N); id.push(ponto(M, [x, chao(x, z), z], N.map((v) => v / l), x, z, 0.5, 2, cidade(x, z), chao(x, z))); }
    for (let j = 0; j < ANEIS; j++) for (let i = 0; i < por; i++) { const a = id[j * (por + 1) + i], b = id[j * (por + 1) + i + 1], c = id[(j + 1) * (por + 1) + i], e = id[(j + 1) * (por + 1) + i + 1]; tri(M, a, b, c); tri(M, b, e, c); } }
  for (const [x, y, z, h] of torres()) for (const k of [0.5, 1]) luz(x, y + h * k + 4, z, 10, 4);

  const SAI = process.argv[2] + '/Fonte/Praca'; mkdirSync(SAI, { recursive: true }); let soma = 0;
  F.forEach((M, f) => { const nome = 'SM_Horizonte_' + (LEVE ? 'L_' : '') + f, t = grava(SAI, nome, M); soma += t; console.log(nome, t, 'triângulos', M.pos.length / 3, 'pontos'); });
  console.log(lampadas, 'lâmpadas,', soma, 'triângulos');
}

/** as torres de TV e rádio no alto da Serra do Curral: x, y, z e a altura */
export function torres() {
  const ale = sorteio(71), topo = [], postas = []; for (let j = 0; j < D.n; j++) for (let i = 0; i < D.n; i++) { const x = -D.meia + i * D.passo, z = -D.meia + j * D.passo; if (x > 1500 && z > 1500 && Math.hypot(x, z) < 8200) topo.push([chao(x, z), x, z]); } topo.sort((a, b) => b[0] - a[0]);
  for (const [y, x, z] of topo) { if (postas.length > 6) break; if (postas.some((p) => Math.hypot(p[0] - x, p[2] - z) < 420)) continue; postas.push([x, y, z, 90 + 70 * ale()]); } return postas;
}

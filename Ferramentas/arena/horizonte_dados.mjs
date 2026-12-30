// Baixa o que existe de verdade em volta da Praça Sete, para a cidade do horizonte (horizonte.mjs): prédios com altura e ruas da Prefeitura de Belo Horizonte (BHMap / IDE-BHGEO) e o relevo, com a Serra do Curral (Terrain Tiles, dados abertos).
// Uso: node horizonte_dados.mjs: grava horizonte_dados.json ao lado. Só precisa rodar de novo para mudar o alcance. Precisa do ffmpeg, que abre as imagens do relevo.
// Tudo sai em metros do jogo, contado do Pirulito, com o mesmo giro de 15 graus e a mesma ampliação de 1,25 de praca_planta.json: x para a direita, z para baixo do mapa.
import { execFileSync } from 'node:child_process';
import { writeFileSync, readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
const WFS = 'https://bhmap.pbh.gov.br/v2/api/idebhgeo/wfs', GIRO = 15 * Math.PI / 180, AMPLIA = 1.25;
const PLANTA = JSON.parse(readFileSync(new URL('./praca_planta.json', import.meta.url))).predios;

async function pega(url, tenta = 4) { for (let i = 0; ; i++) try { const r = await fetch(url, { signal: AbortSignal.timeout(90000) }); if (!r.ok) throw new Error(r.status + ' ' + url.slice(0, 120)); return r; } catch (e) { if (i >= tenta) throw e; await new Promise((f) => setTimeout(f, 1500 * (i + 1))); } }
/** todas as formas de uma camada, em blocos baixados em paralelo */
async function camada(tipo, filtro, campos) {
  const base = { service: 'WFS', version: '2.0.0', request: 'GetFeature', typeNames: 'ide_bhgeo:' + tipo, cql_filter: filtro, srsName: 'EPSG:31983' }, q = (o) => WFS + '?' + new URLSearchParams({ ...base, ...o });
  const n = +/numberMatched="(\d+)"/.exec(await (await pega(q({ resultType: 'hits' }))).text())[1], T = 1000, blocos = Array.from({ length: Math.ceil(n / T) }, (_, i) => i), sai = [];
  await Promise.all(Array.from({ length: 5 }, async () => { while (blocos.length) { const i = blocos.shift(); sai[i] = (await (await pega(q({ outputFormat: 'application/json', count: T, startIndex: i * T, sortBy: campos[0], propertyName: campos.join() }))).json()).features; } }));
  console.log(tipo, n, filtro.slice(0, 90)); return sai.flat();
}

// onde fica o Pirulito no mapa oficial: o deslocamento que mais prédios da planta confirmam
const MEIO0 = [611050, 7797250], bruto = (e, n) => { const a = e - MEIO0[0], b = n - MEIO0[1]; return [AMPLIA * (a * Math.cos(GIRO) - b * Math.sin(GIRO)), -AMPLIA * (a * Math.sin(GIRO) + b * Math.cos(GIRO))]; };
const caixa = (r, c = MEIO0) => `BBOX(GEOMETRIA,${c[0] - r},${c[1] - r},${c[0] + r},${c[1] + r})`, ED = ['ID_EDIF', 'ALT_EST_MODAMDE_MINMDT', 'GEOMETRIA'];
const area = (p) => { let s = 0; p.forEach((a, i) => { const b = p[(i + 1) % p.length]; s += a[0] * b[1] - b[0] * a[1]; }); return Math.abs(s / 2); }, meio = (p) => { let x = 0, y = 0; for (const a of p) { x += a[0]; y += a[1]; } return [x / p.length, y / p.length]; };
const aneis = (F) => F.flatMap((f) => (f.geometry?.coordinates ?? []).map((m) => ({ alto: +f.properties.ALT_EST_MODAMDE_MINMDT || 0, p: m[0].slice(0, -1).map(([e, n]) => bruto(e, n)) })));
const [perto, medio, longe, fundo, ruas, avenidas] = await Promise.all([
  camada('EDIFICACAO', caixa(1000) + ' AND ALT_EST_MODAMDE_MINMDT>5', ED), camada('EDIFICACAO', caixa(2000) + ' AND ALT_EST_MODAMDE_MINMDT>12', ED), camada('EDIFICACAO', caixa(4500) + ' AND ALT_EST_MODAMDE_MINMDT>22', ED), camada('EDIFICACAO', caixa(7000) + ' AND ALT_EST_MODAMDE_MINMDT>35', ED),
  camada('TRECHO_LOGRADOURO', caixa(5200), ['ID_TRECHO_LOGRADOURO', 'NOME_LOGRADOURO', 'LARGURA', 'GEOMETRIA']), camada('TRECHO_LOGRADOURO', caixa(7500) + ' AND LARGURA>=20', ['ID_TRECHO_LOGRADOURO', 'NOME_LOGRADOURO', 'LARGURA', 'GEOMETRIA'])]);
const votos = new Map(), porArea = aneis(perto).map((q) => ({ n: q.p.length, a: area(q.p), c: meio(q.p) }));
for (const q of PLANTA) { const a = area(q.p), c = meio(q.p); for (const g of porArea) if (g.n === q.p.length && Math.abs(g.a - a) < 0.6 && a > 60) { const k = [c[0] - g.c[0], c[1] - g.c[1]], v = k.map((x) => Math.round(x / 2)).join(); const w = votos.get(v) ?? []; w.push(k); votos.set(v, w); } }
const certo = [...votos.values()].sort((a, b) => b.length - a.length)[0], DESVIO = [0, 1].map((e) => certo.map((k) => k[e]).sort((a, b) => a - b)[certo.length >> 1]); console.log('deslocamento', DESVIO, 'confirmado por', certo.length, 'prédios');
if (certo.length < 12) throw new Error('não achei o Pirulito no mapa oficial');
const no = (e, n) => { const v = bruto(e, n); return [v[0] + DESVIO[0], v[1] + DESVIO[1]]; };

/** tira os pontos que quase não mudam o contorno */
const enxuga = (p, tol) => { if (p.length < 5) return p; const vai = (a, b) => { let m = 0, k = -1; const A = p[a], B = p[b % p.length], l = Math.hypot(B[0] - A[0], B[1] - A[1]) || 1e-9; for (let i = a + 1; i < b; i++) { const d = Math.abs((B[0] - A[0]) * (A[1] - p[i][1]) - (A[0] - p[i][0]) * (B[1] - A[1])) / l; if (d > m) { m = d; k = i; } } return m > tol ? [...vai(a, k), ...vai(k, b)] : [A]; }; let o = 0, d = 0; p.forEach((v, i) => { const l = Math.hypot(v[0] - p[0][0], v[1] - p[0][1]); if (l > d) { d = l; o = i; } }); const r = [...vai(0, o), ...vai(o, p.length)]; return r.length < 3 ? p : r; };
/** o menor retângulo que abraça o contorno */
const retangulo = (p) => { let melhor = null, menor = 1e18; p.forEach((a, i) => { const b = p[(i + 1) % p.length], l = Math.hypot(b[0] - a[0], b[1] - a[1]); if (l < 0.5) return; const u = [(b[0] - a[0]) / l, (b[1] - a[1]) / l]; let x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; for (const v of p) { const x = v[0] * u[0] + v[1] * u[1], y = v[1] * u[0] - v[0] * u[1]; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); } const s = (x1 - x0) * (y1 - y0); if (s < menor) { menor = s; melhor = [[x0, y0], [x1, y0], [x1, y1], [x0, y1]].map(([x, y]) => [x * u[0] - y * u[1], x * u[1] + y * u[0]]); } }); return melhor ?? p; };
const dm = (v) => Math.round(v * 10), vistos = new Set(), predios = [];
for (const F of [perto, medio, longe, fundo]) for (const f of F)
{
  if (vistos.has(f.properties.ID_EDIF)) continue; vistos.add(f.properties.ID_EDIF);
  for (const m of f.geometry?.coordinates ?? []) { const p = m[0].slice(0, -1).map(([e, n]) => no(e, n)), a = area(p); if (a < 60) continue; const c = meio(p), d = Math.hypot(...c), q = d < 1100 && a > 250 ? enxuga(p, 1.6) : retangulo(p); predios.push([dm(+f.properties.ALT_EST_MODAMDE_MINMDT), ...(q.length > 14 ? retangulo(p) : q).flatMap(([x, z]) => [dm(x), dm(z)])]); }
}
const jaVi = new Set(), linhas = []; for (const f of [...ruas, ...avenidas]) { if (jaVi.has(f.properties.ID_TRECHO_LOGRADOURO)) continue; jaVi.add(f.properties.ID_TRECHO_LOGRADOURO); for (const l of f.geometry?.coordinates ?? []) linhas.push([Math.round(f.properties.LARGURA), ...l.flatMap(([e, n]) => no(e, n).map(Math.round))]); }

// o relevo: quadrados de 256 pontos, cada um com a altitude na cor. UTM vira latitude por uma conta curta, boa para 15 km
const lat0 = -19.9190, lon0 = -43.9386, Z = 12, tile = (lat, lon) => { const n = 2 ** Z, r = lat * Math.PI / 180; return [(lon + 180) / 360 * n, (1 - Math.asinh(Math.tan(r)) / Math.PI) / 2 * n]; };
const NORTE = 110680, LESTE = 111320 * Math.cos(lat0 * Math.PI / 180), CONV = -Math.atan(Math.tan((lon0 + 45) * Math.PI / 180) * Math.sin(lat0 * Math.PI / 180)); // CONV: quanto o norte da grade foge do verdadeiro
const daqui = (x, z) => { const a = x / AMPLIA, b = z / AMPLIA, e = a * Math.cos(GIRO) - b * Math.sin(GIRO), n = -(a * Math.sin(GIRO) + b * Math.cos(GIRO)), E = e * Math.cos(CONV) - n * Math.sin(CONV), N = e * Math.sin(CONV) + n * Math.cos(CONV); return [lat0 + N / NORTE, lon0 + E / LESTE]; };
const PASSO = 100, MEIA = 11000, n = MEIA * 2 / PASSO + 1, tiles = new Map(), tmp = mkdtempSync(join(tmpdir(), 'relevo-'));
const quer = new Set(); for (let j = 0; j < n; j += 4) for (let i = 0; i < n; i += 4) { const t = tile(...daqui(-MEIA + i * PASSO, -MEIA + j * PASSO)); for (const a of [-0.02, 0.02]) for (const b of [-0.02, 0.02]) quer.add(Math.floor(t[0] + a) + '/' + Math.floor(t[1] + b)); }
await Promise.all([...quer].map(async (k) => { const f = join(tmp, k.replace('/', '_') + '.png'); writeFileSync(f, Buffer.from(await (await pega(`https://s3.amazonaws.com/elevation-tiles-prod/terrarium/${Z}/${k}.png`)).arrayBuffer())); tiles.set(k, execFileSync('ffmpeg', ['-v', 'error', '-i', f, '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], { maxBuffer: 1 << 24 })); }));
rmSync(tmp, { recursive: true });
const ponto = (px, py) => { const b = tiles.get(Math.floor(px / 256) + '/' + Math.floor(py / 256)), o = ((py & 255) * 256 + (px & 255)) * 3; return b[o] * 256 + b[o + 1] + b[o + 2] / 256 - 32768; };
const altitude = (x, z) => { const t = tile(...daqui(x, z)).map((v) => v * 256 - 0.5), i = Math.floor(t[0]), j = Math.floor(t[1]), u = t[0] - i, v = t[1] - j; return (ponto(i, j) * (1 - u) + ponto(i + 1, j) * u) * (1 - v) + (ponto(i, j + 1) * (1 - u) + ponto(i + 1, j + 1) * u) * v; };
const relevo = []; let alto = 0, onde = null; for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const h = altitude(-MEIA + i * PASSO, -MEIA + j * PASSO); relevo.push(Math.round(h)); if (h > alto) { alto = h; onde = [-MEIA + i * PASSO, -MEIA + j * PASSO]; } }
const praca = altitude(0, 0); console.log('altitude da praça', praca.toFixed(0), 'ponto mais alto', alto.toFixed(0), onde);
writeFileSync(new URL('./horizonte_dados.json', import.meta.url), JSON.stringify({ _leia: 'O entorno real da Praça Sete, feito por horizonte_dados.mjs. predios: altura e contorno em decímetros; ruas: largura e pontos em metros; relevo: altitude em metros, numa grade de passo metros. Contado do Pirulito, com o giro e a ampliação de praca_planta.json (as alturas, sem ampliar).', praca: Math.round(praca), passo: PASSO, meia: MEIA, n, relevo, predios, ruas: linhas }));
console.log(predios.length, 'prédios', linhas.length, 'trechos de rua');

// Transforma as juntas do boneco Manny (capturas.py) nos ângulos da FDKPose e guarda um ciclo de cada andar em Content/Dados/passadas.json.
// Uso: node capturas.mjs <capturas.json> <saida.json>
import fs from 'node:fs';
const [, , ENTRA, SAI] = process.argv, { ossos, repouso, clipes } = JSON.parse(fs.readFileSync(ENTRA)), I = Object.fromEntries(ossos.map((o, i) => [o, i])), G = 180 / Math.PI;
const p = (f, o) => f[I[o]].slice(0, 3), r = (f, o) => f[I[o]].slice(3), sub = (a, b) => a.map((v, i) => v - b[i]), tam = (a) => Math.hypot(...a), un = (a) => a.map((v) => v / tam(a));
const mul = (a, b) => [a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]];
const inv = (q) => [-q[0], -q[1], -q[2], q[3]], gira = (q, v) => mul(mul(q, [...v, 0]), inv(q)).slice(0, 3), eixo = (e, g) => { const s = Math.sin(g / 2); return [e === 0 ? s : 0, e === 1 ? s : 0, e === 2 ? s : 0, Math.cos(g / 2)]; };
const desde = (f, o) => mul(r(f, o), inv(r(repouso, o))); // giro a partir do repouso
/** giro = Gz(gira) Gx(-frente) Gy(-lado) */
const corpo = (q) => { const y = gira(q, [0, 1, 0]), x = gira(q, [1, 0, 0]), z = gira(q, [0, 0, 1]); return { f: -Math.asin(Math.max(-1, Math.min(1, y[2]))) * G, g: Math.atan2(-y[0], y[1]) * G, l: Math.atan2(x[2], z[2]) * G }; };
const PERNA = 82, dele = tam(sub(p(repouso, 'calf_r'), p(repouso, 'thigh_r'))) + tam(sub(p(repouso, 'foot_r'), p(repouso, 'calf_r'))), ESC = PERNA / dele, chaoPe = p(repouso, 'foot_r')[2];
function pose(f) {
  const q = desde(f, 'pelvis'), t = desde(f, 'spine_05'), P = p(f, 'pelvis'), P0 = p(repouso, 'pelvis'), a = corpo(q), b = corpo(mul(inv(q), t)), s = { q: [-P[0] * ESC, P[1] * ESC, (P[2] - P0[2]) * ESC, a.f, a.g, a.l], t: [b.f, b.g, b.l] };
  for (const l of 'de') {
    const m = l === 'd' ? '_r' : '_l', S = l === 'd' ? -1 : 1, d = gira(inv(t), un(sub(p(f, 'lowerarm' + m), p(f, 'upperarm' + m)))), ba = Math.asin(Math.max(-1, Math.min(1, S * d[0]))), bf = Math.atan2(d[1], -d[2]);
    let e = gira(inv(t), un(sub(p(f, 'hand' + m), p(f, 'lowerarm' + m)))); e = gira(eixo(1, S * ba), gira(eixo(0, -bf), e));
    s['b' + l] = [bf * G, ba * G, S * Math.atan2(-e[0], e[1]) * G, Math.acos(Math.max(-1, Math.min(1, -e[2]))) * G];
    const pe = p(f, 'foot' + m), w = desde(f, 'foot' + m), x = gira(w, [1, 0, 0]), y = gira(w, [0, 1, 0]), g = Math.atan2(x[1], x[0]); s['i' + l] = [S * pe[0] * ESC, pe[1] * ESC, (pe[2] - chaoPe) * ESC, -S * g * G, Math.atan2(-y[2], y[1] * Math.cos(g) - y[0] * Math.sin(g)) * G]; // pelo eixo do lado: com o pé em pé na ponta, a frente dele não diz para onde vira
  }
  return s;
}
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

// A conta que leva as juntas do boneco Manny (capturas.py) aos ângulos da FDKPose. Usada por capturas.mjs (passadas) e reacoes.mjs (reações).
export const G = 180 / Math.PI;
export const sub = (a, b) => a.map((v, i) => v - b[i]), tam = (a) => Math.hypot(...a), un = (a) => a.map((v) => v / tam(a)), prende = (v, a, b) => Math.max(a, Math.min(b, v));
export const mul = (a, b) => [a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]];
export const inv = (q) => [-q[0], -q[1], -q[2], q[3]], gira = (q, v) => mul(mul(q, [...v, 0]), inv(q)).slice(0, 3), eixo = (e, g) => { const s = Math.sin(g / 2); return [e === 0 ? s : 0, e === 1 ? s : 0, e === 2 ? s : 0, Math.cos(g / 2)]; };
/** giro = Gz(gira) Gx(-frente) Gy(-lado) */
export const corpo = (q) => { const y = gira(q, [0, 1, 0]), x = gira(q, [1, 0, 0]), z = gira(q, [0, 0, 1]); return { f: -Math.asin(prende(y[2], -1, 1)) * G, g: Math.atan2(-y[0], y[1]) * G, l: Math.atan2(x[2], z[2]) * G }; };
const PERNA = 82; // cm da coxa ao tornozelo dos nossos lutadores

export function juntas({ ossos, repouso }) {
  const I = Object.fromEntries(ossos.map((o, i) => [o, i]));
  /** o quadro visto da raiz: nos clipes que saem do lugar é ela que anda, e no jogo quem anda é o lutador */
  const daRaiz = (f) => { if (I.root === undefined) return f; const O = f[I.root].slice(0, 3), q = inv(f[I.root].slice(3)); return f.map((b) => [...gira(q, sub(b.slice(0, 3), O)), ...mul(q, b.slice(3))]); };
  repouso = daRaiz(repouso);
  const p = (f, o) => f[I[o]].slice(0, 3), r = (f, o) => f[I[o]].slice(3), desde = (f, o) => mul(r(f, o), inv(r(repouso, o))); // giro a partir do repouso
  const dele = tam(sub(p(repouso, 'calf_r'), p(repouso, 'thigh_r'))) + tam(sub(p(repouso, 'foot_r'), p(repouso, 'calf_r'))), ESC = PERNA / dele, chaoPe = p(repouso, 'foot_r')[2];
  /** quadril, tronco, braços e pés no chão: o que as passadas usam */
  function pose(f) {
    const q = desde(f, 'pelvis'), t = desde(f, 'spine_05'), P = p(f, 'pelvis'), P0 = p(repouso, 'pelvis'), a = corpo(q), b = corpo(mul(inv(q), t)), s = { q: [-P[0] * ESC, P[1] * ESC, (P[2] - P0[2]) * ESC, a.f, a.g, a.l], t: [b.f, b.g, b.l] };
    for (const l of 'de') {
      const m = l === 'd' ? '_r' : '_l', S = l === 'd' ? -1 : 1, d = gira(inv(t), un(sub(p(f, 'lowerarm' + m), p(f, 'upperarm' + m)))), ba = Math.asin(prende(S * d[0], -1, 1)), bf = Math.atan2(d[1], -d[2]);
      let e = gira(inv(t), un(sub(p(f, 'hand' + m), p(f, 'lowerarm' + m)))); e = gira(eixo(1, S * ba), gira(eixo(0, -bf), e));
      s['b' + l] = [bf * G, ba * G, S * Math.atan2(-e[0], e[1]) * G, Math.acos(prende(-e[2], -1, 1)) * G];
      const pe = p(f, 'foot' + m), w = desde(f, 'foot' + m), x = gira(w, [1, 0, 0]), y = gira(w, [0, 1, 0]), g = Math.atan2(x[1], x[0]); s['i' + l] = [S * pe[0] * ESC, pe[1] * ESC, (pe[2] - chaoPe) * ESC, -S * g * G, Math.atan2(-y[2], y[1] * Math.cos(g) - y[0] * Math.sin(g)) * G]; // pelo eixo do lado: com o pé em pé na ponta, a frente dele não diz para onde vira
    }
    return s;
  }
  /** a pose e mais a cabeça, os ombros e as pernas soltas */
  function inteira(f) {
    const s = pose(f), q = desde(f, 'pelvis'), t = desde(f, 'spine_05'), c = corpo(mul(inv(t), desde(f, 'head'))); s.c = [c.f, c.g, c.l];
    for (const l of 'de') {
      const m = l === 'd' ? '_r' : '_l', S = l === 'd' ? -1 : 1, o = gira(mul(inv(t), desde(f, 'clavicle' + m)), [1, 0, 0]); s['o' + l] = [S * Math.asin(prende(o[2], -1, 1)) * G, S * Math.atan2(o[1], o[0]) * G];
      const d = gira(inv(q), un(sub(p(f, 'calf' + m), p(f, 'thigh' + m)))), ab = Math.asin(prende(S * d[0], -1, 1)), fr = Math.atan2(d[1], -d[2]);
      let e = gira(inv(q), un(sub(p(f, 'foot' + m), p(f, 'calf' + m)))); e = gira(eixo(1, S * ab), gira(eixo(0, -fr), e));
      const dobra = Math.acos(prende(-e[2], -1, 1)), torce = -S * Math.atan2(e[0], -e[1]), perna = mul(q, mul(eixo(0, fr), mul(eixo(1, -S * ab), mul(eixo(2, -S * torce), eixo(0, -dobra))))), y = gira(inv(perna), gira(desde(f, 'foot' + m), [0, 1, 0]));
      s['p' + l] = [fr * G, ab * G, torce * G, dobra * G, Math.atan2(-y[2], y[1]) * G];
    }
    return s;
  }
  return { I, p, r, desde, pose, inteira, daRaiz, ESC };
}

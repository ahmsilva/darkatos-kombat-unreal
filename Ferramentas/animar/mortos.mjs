// Transforma os corpos caídos e sentados do pacote Dead Bodies Poses, do nikoff (Fab), em poses nossas: Content/Dados/mortos.json.
// Primeiro capturas.py com "mortos". Uso: node mortos.mjs <mortos_bruto.json> <saida.json>
import fs from 'node:fs';
import { juntas, mul, inv, gira, eixo, tam, sub, un, G } from './juntas.mjs';
const [, , ENTRA, SAI] = process.argv, dados = JSON.parse(fs.readFileSync(ENTRA)), M = juntas(dados);
// quais servem para o quê; as outras do pacote ficam de fora por repetirem estas
const USO = {
  costas: ['Lie_01', 'Lie_03', 'Lie_05', 'Lie_07', 'Lie_19', 'Lie_20'], lado: ['Lie_04', 'Lie_09', 'Lie_18', 'Lie_21'], brucos: ['Lie_13', 'Lie_14', 'Lie_16', 'Lie_17'],
  pedra: ['Sit_02', 'Sit_03', 'Sit_04', 'Sit_07', 'Sit_08'], avulsas: ['Lie_02'], // avulsas: só pelo nome, em movimentos.json (o pescoço quebrado)
};
const n1 = (v) => v.map((x) => +x.toFixed(1) + 0), nome = (n) => 'morto_' + n.toLowerCase();
const Gx = (g) => eixo(0, g / G), Gy = (g) => eixo(1, g / G), Gz = (g) => eixo(2, g / G), corpo = (f, g, l) => mul(Gz(g), mul(Gx(-f), Gy(-l)));
const sai = { _leia: 'Corpos sem vida, tirados do pacote Dead Bodies Poses, do nikoff (Fab), por Ferramentas/animar/capturas.py e mortos.mjs. Mesmos campos das poses de movimentos.json, que pode usar estas pelo nome. usos: em que queda cada uma serve; o jogo sorteia. pedra: sentado, de costas para a rocha em que bateu.', usos: {}, poses: {} };
let pior = 0;
for (const [uso, lista] of Object.entries(USO)) {
  sai.usos[uso] = lista.map(nome);
  for (const n of lista) {
    const f = M.daRaiz(dados.clipes[n].quadros[0]), s = M.inteira(f), q = M.desde(f, 'pelvis'), z = gira(q, [0, 0, 1]);
    // deitado, inclinar e cair de lado se confundem: aqui o corpo sempre cai para trás e o que sobra é o rolar no próprio eixo. Para onde ele aponta quem diz é o jogo
    const cai = -Math.acos(z[2]) * G, vira = Math.atan2(z[0], -z[1]) * G, w = mul(inv(mul(Gz(vira), Gx(-cai))), q), rola = 2 * Math.atan2(w[2], w[3]) * G;
    const torce = ((rola + 540) % 360 + 360) % 360 - 180;
    const p = { q: n1([0, 0, s.q[2] - 3, cai, 0, 0, torce]), t: n1(s.t), c: n1(s.c) }; for (const l of 'de') { p['o' + l] = n1(s['o' + l]); p['b' + l] = n1(s['b' + l].slice(0, 4)); p['m' + l] = [0, 0]; p['p' + l] = n1(s['p' + l]).map((v, i) => (i === 4 ? Math.max(-25, Math.min(65, v)) : v)); }
    sai.poses[nome(n)] = p;
    // refaz os ossos como o jogo faz (DKPose.cpp) e compara com o boneco: se um eixo estiver trocado, aparece aqui
    const Q = mul(mul(Gz(vira), corpo(cai, 0, 0)), Gz(torce)), T = [0.26, 0.34, 0.4].reduce((a, k) => mul(a, corpo(...p.t.map((v) => v * k))), Q), erro = {}, P = (o) => M.p(f, o), mede = (k, a, b, v) => { erro[k] = Math.acos(Math.max(-1, Math.min(1, un(sub(P(b), P(a))).reduce((t, x, i) => t + x * v[i], 0)))) * G; };
    const longe = tam(sub(P('head'), P('neck_01')));
    for (const [l, m, S] of [['d', '_r', -1], ['e', '_l', 1]]) {
      const [bf, ba, bt, co] = p['b' + l], B = mul(mul(T, Gx(bf)), mul(Gy(-S * ba), Gz(S * bt))), [cf, ca, ct, jo] = p['p' + l], C = mul(mul(Q, Gx(cf)), mul(Gy(-S * ca), Gz(-S * ct))), baixo = [0, 0, -1];
      mede('braco' + l, 'upperarm' + m, 'lowerarm' + m, gira(B, baixo)); mede('ante' + l, 'lowerarm' + m, 'hand' + m, gira(mul(B, Gx(co)), baixo)); mede('coxa' + l, 'thigh' + m, 'calf' + m, gira(C, baixo)); mede('perna' + l, 'calf' + m, 'foot' + m, gira(mul(C, Gx(-jo)), baixo));
    }
    const m = Math.max(...Object.values(erro)); pior = Math.max(pior, m); console.log(nome(n).padEnd(14), uso.padEnd(8), 'q', p.q.join(' '), '| c', p.c.join(' '), '| erro', m.toFixed(1), longe > 0 ? '' : '?');
  }
}
console.log('maior erro, em graus:', pior.toFixed(1));
fs.writeFileSync(SAI, '{\n"_leia":' + JSON.stringify(sai._leia) + ',\n"usos":' + JSON.stringify(sai.usos) + ',\n"poses":{\n' + Object.entries(sai.poses).map(([k, v]) => JSON.stringify(k) + ':' + JSON.stringify(v)).join(',\n') + '\n}}\n');

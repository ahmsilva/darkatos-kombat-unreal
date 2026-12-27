// o ar que vibra em volta de quem concentra. U1.y = força, U2 = tempo e sorteio, U3.y = 1 a vibração sai do corpo, -1 corre para dentro dele cada vez mais depressa, U4 = raio e distância de quem olha, em metros
float2 q = U0; float vai = U3.y, r = length(q), g = atan2(q.y, q.x) * 0.15915 + U2.y, dentro = step(vai, 0), v = U2.x * lerp(1, 1.8, dentro), c = lerp(r, r * (0.2 + 0.8 * r), dentro) * U4.x;
float a = K.ru(tN, tNSampler, float2(g * 2, c * 0.1 - vai * v * 0.15 + U2.y)).r, b = K.ru(tN, tNSampler, float2(g * 5, c * 0.17 - vai * v * 0.3)).a, m = K.sv(0.3, 0.72, a * 0.6 + b * 0.4); // vibra em manchas que passeiam, nunca em anéis inteiros
float o = sin(c * 17 - vai * v * 21 + (a - 0.5) * 14), veu = K.sv(0.08, 0.34, r) * (1 - K.sv(0.45, 1, r)) * U1.y;

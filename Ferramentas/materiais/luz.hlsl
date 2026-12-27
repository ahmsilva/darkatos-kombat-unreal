// pontos de luz, sombras, fagulhas, raios elétricos, cortes e ondas de choque. U1.x = tipo
float2 q = U0; int tipo = round(U1.x); float3 cor = Vc * Vc, quente = float3(U5.y, U6), c = 0; float a = 0, vale = saturate((FundoCena - Fundo) / (tipo == 5 ? 25 : 6));
if (tipo == 0) { float gr = U1.y, d = length(q), e = 1 - K.sv(0, 1, d), m = exp(-d * d * 26); e *= e * lerp(1, e, gr); c = (cor * e * lerp(1.3, 0.7, gr) + lerp(cor, float3(1, 1, 1), 0.6) * m * lerp(4.5, 2, gr)) * U2.x; vale = saturate((FundoCena - Fundo) / 25); }
else if (tipo == 1) { a = (1 - K.sv(0.45, 1, length(q))) * U2.x * 0.9; c = cor * a; }
else if (tipo == 2) { float e = 1 - q.x * q.x; e *= e * K.sv(0, 0.75, q.y) * (1 - K.sv(0.93, 1, q.y)); c = cor * U2.x * e; a = e * 0.25; } // metal derretido
else if (tipo == 3) // relâmpago
{
	float x = abs(q.x), fio = 1 - K.sv(0.06, 0.17, x), halo = exp(-x * 5.5) * (1 - x);
	if (U1.y > 1.5) { float g = pow(saturate(1 - x), 2.4); c = (cor * 0.75 + quente * 0.35 * g) * g * 0.42; } // véu: o ar aceso em volta de um raio grande
	else if (U1.y > 0.5) { c = quente * K.sv(0.12, 0.2, x) * (1 - K.sv(0.2, 0.36, x)) * 2.4 + cor * halo * 1.2; a = 1 - K.sv(0.14, 0.24, x); } else { c = lerp(quente, float3(1, 1, 1), 0.6) * fio * 9 + cor * halo * 2.4; a = fio * 0.8; }
	c *= U2.x * q.y; a *= U2.x * q.y;
}
else if (tipo == 4) { a = U2.x; c = cor * U1.y * a; vale = 1; } // risco de um corte: aparece por cima de tudo
else // onda de choque: um fio de luz
{
	float r = length(q), g = atan2(q.y, q.x) * 0.15915, n = K.ru(tN, tNSampler, float2(g * 3, r * 0.35 + U2.y)).r, m = K.ru(tN, tNSampler, float2(g * 6, U2.y - U2.x * 0.3)).a;
	float k = K.sv(0.62 + n * 0.2, 0.955, r) * (1 - K.sv(0.965, 1, r)), fio = K.sv(0.93, 0.96, r) * (1 - K.sv(0.965, 0.985, r)), f = (k * 0.16 * (0.3 + n) + fio * K.sv(0.35, 0.85, m * 0.6 + n * 0.55) * 0.8) * U1.y * U1.y; c = cor * f * lerp(2.2, 0.5, U3.x); a = f * lerp(0.08, 0.25, U3.x);
}
Alfa = a * vale; return c * vale;

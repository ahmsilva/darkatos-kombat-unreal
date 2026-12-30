// pontos de luz, sombras, fagulhas, raios elétricos, cortes e ondas de choque. U1.x = tipo
float2 q = U0; int tipo = round(U1.x); float3 cor = Vc * Vc, quente = float3(U5.y, U6), c = 0; float a = 0, vale = saturate((FundoCena - Fundo) / (tipo == 5 ? 25 : 6));
if (tipo == 0) { float gr = U1.y, d = length(q), e = 1 - K.sv(0, 1, d), m = exp(-d * d * 26); e *= e * lerp(1, e, gr); c = (cor * e * lerp(1.3, 0.7, gr) + lerp(cor, float3(1, 1, 1), 0.6) * m * lerp(4.5, 2, gr)) * U2.x; vale = saturate((FundoCena - Fundo) / 25); }
else if (tipo == 1) { a = (1 - K.sv(0.45, 1, length(q))) * U2.x * 0.9; c = cor * a; }
else if (tipo == 2) { float ponta = saturate(1 - min(q.y, 1 - q.y) * U2.y), e = saturate(1 - q.x * q.x - ponta * ponta); e *= e * K.sv(0, 0.75, q.y) * 1.15; c = cor * U2.x * e; a = e * 0.25; } // metal derretido; U2.y = comprimento em meias larguras: as pontas são redondas e a gota parada vira um pingo, não um quadrado
else if (tipo == 3) // relâmpago realista: núcleo incandescente branco-azulado, filamentos de plasma e corona ionizada
{
	float4 nR = K.ru(tN, tNSampler, float2(q.y * 5.2 + U2.x * 1.7, abs(q.x) * 1.8 + U2.x * 0.6));
	float x = abs(q.x), xJ = saturate(x + (nR.r - 0.5) * 0.095 * (1 - x));
	float fio = 1 - K.sv(0.035, 0.145, xJ), centro = exp(-xJ * xJ * 115.0), arco = pow(saturate(nR.g), 3.0) * (1 - K.sv(0.08, 0.42, x));
	float halo = (exp(-x * 4.2) * 0.75 + exp(-x * 1.85) * 0.28) * (1 - x);
	if (U1.y > 1.5) { float g = pow(saturate(1 - x), 2.1); c = (cor * 0.85 + quente * 0.55 * g + float3(0.75, 0.82, 1.0) * g * g * 0.25) * g * (0.5 + 0.22 * nR.b); } // véu: o ar ionizado em volta de um raio grande
	else if (U1.y > 0.5) { c = quente * K.sv(0.1, 0.19, xJ) * (1 - K.sv(0.19, 0.38, xJ)) * (2.8 + arco * 2.6) + cor * halo * 1.5; a = 1 - K.sv(0.12, 0.24, xJ); }
	else { c = float3(1.0, 0.99, 1.0) * centro * 16.0 + lerp(quente, float3(1, 1, 1), 0.72) * fio * (10.5 + arco * 5.5) + lerp(cor, quente, 0.35 + 0.4 * nR.b) * halo * 3.4; a = max(fio * 0.88, halo * 0.18); }
	c *= U2.x * q.y; a *= U2.x * q.y;
}
else if (tipo == 4) { a = U2.x; c = cor * U1.y * a; vale = 1; } // risco de um corte: aparece por cima de tudo
else // onda de choque: um fio de luz
{
	float r = length(q), g = atan2(q.y, q.x) * 0.15915, n = K.ru(tN, tNSampler, float2(g * 3, r * 0.35 + U2.y)).r, m = K.ru(tN, tNSampler, float2(g * 6, U2.y - U2.x * 0.3)).a;
	float k = K.sv(0.62 + n * 0.2, 0.955, r) * (1 - K.sv(0.965, 1, r)), fio = K.sv(0.93, 0.96, r) * (1 - K.sv(0.965, 0.985, r)), f = (k * 0.16 * (0.3 + n) + fio * K.sv(0.35, 0.85, m * 0.6 + n * 0.55) * 0.8) * U1.y * U1.y;
	if (U3.y > 1.5) // a voz de um grito: três cristas de ar apertado, uma atrás da outra, mais fortes na frente
	{
		float x = saturate((r - 0.52) / 0.44), crista = pow(0.5 - 0.5 * cos(x * 18.85), 5), falha = 0.45 + 0.55 * K.sv(0.25, 0.7, m * 0.6 + n * 0.5); f = (crista * 0.55 + 0.10) * x * x * (1 - K.sv(0.955, 1, r)) * falha * U1.y * K.sv(0, 0.06, U2.x);
	}
	c = cor * f * lerp(2.2, 0.5, U3.x); a = f * lerp(0.08, 0.25, U3.x);
}
Alfa = a * vale; return c * vale;

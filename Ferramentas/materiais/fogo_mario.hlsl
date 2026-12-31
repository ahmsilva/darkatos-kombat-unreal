// O fogo do Mario (ADKFogo): a silhueta é de desenho, língua por língua; o que queima dentro dela é fogo de verdade: os fios de chama do filme simulado (T_Fx_Chama), o calor que sobe em ondas e a beirada que o ar come. Onde está frio é vermelho e deixa ver através; onde está quente brilha mais do que a tela mostra, para o clarão da câmera se espalhar.
// U0 = (de -1 a 1 de uma beirada à outra, ou de 0 a 1 em volta do cano; de 0 a 1 do pé à ponta); U1 = (tipo, camada: 0 borda, 1 meio, 2 miolo, 3 detalhe); U2 = (alfa, 1 = cores da transformação); U3 = (comprimento em meias larguras, ou a volta de 0 a 1 no disco, ou o calor da brasa; sorte)
// tipo 0 faixa, 1 cano (o corte vem do lado do rosto), 2 halo de ar quente, 3 língua, 4 disco, 5 brasa solta
float a = 0, vale = saturate((FundoCena - Fundo) / 6); float3 c = float3(0, 0, 0); int tipo = round(U1.x), k = round(U1.y); float sol = U2.y;
if (tipo == 2) { float r = dot(U0, U0), e = saturate(1 - r); c = lerp(float3(1, 0.13, 0.015), float3(1, 0.3, 0.05), sol) * e * e * exp(-r * 2.2) * U2.x; vale = saturate((FundoCena - Fundo) / 40); }
else if (tipo == 5) { float e = saturate(1 - dot(U0, U0)); c = lerp(float3(1, 0.10, 0.008), float3(1, 0.52, 0.12), U3.x) * (e * e * 0.9 + pow(e, 7) * 5) * U2.x; } // só soma luz: não tampa nada
else if (k == 3) { a = U2.x; c = Vc.rgb * Vc.rgb * (1 + U3.y) * a; } // presas, olhos e listras do tigre: a cor de cada um
else
{
	float t = T * (1 + 0.15 * sol), s = U0.y, f, de, come = 0.10 + 0.40 * s * s; float2 p, q = float2(1.9, 2.3);
	if (tipo == 1) { p = float2(U0.x * 2, U3.x * 0.052 - U3.y * 0.61); q.x = 2; } // no cano e no disco o ruído dá voltas inteiras, para não ter emenda
	else if (tipo == 4) { p = float2(U3.x * 3, U0.x * 0.11 + U3.y * 0.61); q.x = 2; }
	else p = float2(U0.x * 0.21 + U3.y * 0.37, U3.x * 0.052 - U3.y * 0.61);
	float2 torce = K.ru(tN, tNSampler, p * float2(1, 0.8) + float2(0.13, -t * 0.55)).rg - 0.5; // o ar quente entorta tudo o que sobe
	float4 n1 = K.ru(tN, tNSampler, p + torce * 0.16 + float2(0, -t * 0.95)), n2 = K.ru(tN, tNSampler, p * q + torce * 0.34 + float2(0.4, -t * 1.9));
	float n = n1.r * 0.62 + n2.g * 0.38;
	// f: os fios de fogo. Na língua, o filme, que entorta com o vento perto da ponta; no resto, cristas do ruído esticadas no rumo em que ele corre
	if (tipo == 3)
	{
		float xx = U0.x + ((n1.g - 0.5) * 1.3 + (n2.r - 0.5) * 0.6) * s; de = (1 - abs(xx)) * K.sv(-0.03, 0.14, s) * (1 - K.sv(1.0, 1.17, abs(U0.x)));
		f = saturate(K.filme(tF, tFSampler, float2(16, 5), t * 30 + U3.y * 23 + k * 27, 80, true, float2(0.5 + xx * 0.33, 0.03 + s * 0.76)).g * 1.5);
	}
	else
	{
		de = tipo == 1 ? dot(normalize(Face), Olhar) : 1 - abs(U0.x); if (tipo == 1) come = 0.30;
		float v1 = 1 - abs(2 * n2.b - 1), v2 = 1 - abs(2 * n1.g - 1); f = saturate(0.08 + 0.42 * v1 * v1 + 0.34 * v2 * v2 + 0.7 * (n - 0.5));
	}
	// quanto fogo há aqui: a silhueta, menos o que o ar comeu entre um fio e outro
	float d = K.sv(0, 0.7, de) * (0.42 + 0.72 * f + 0.6 * (n - 0.5)) - come * (1.05 - f); a = K.sv(0.02, 0.20 + 0.12 * k, d) * U2.x;
	// o calor: cada camada tem o seu, e os fios o levam para cima e para baixo
	float h = saturate(-0.02 + 0.17 * k + 0.42 * d + 0.52 * (f - 0.45) + 0.25 * (n - 0.5) - 0.20 * s);
	float3 brasa = lerp(float3(0.55, 0.018, 0.002), float3(0.72, 0.030, 0.003), sol), verm = lerp(float3(0.92, 0.060, 0.005), float3(1, 0.085, 0.007), sol), lar = lerp(float3(1, 0.18, 0.012), float3(1, 0.24, 0.018), sol), ama = lerp(float3(1, 0.46, 0.060), float3(1, 0.58, 0.12), sol), claro = float3(1, 0.82, 0.44);
	c = lerp(brasa, verm, K.sv(0, 0.22, h)); c = lerp(c, lar, K.sv(0.16, 0.46, h)); c = lerp(c, ama, K.sv(0.44, 0.78, h)); c = lerp(c, claro, K.sv(0.78, 1, h));
	c *= (0.62 + 1.0 * K.sv(0.05, 0.55, h) + 1.9 * h * h * h) * a; a *= saturate(0.50 + 1.6 * h); // o fogo frio é ralo: soma luz e tampa pouco
}
Alfa = a * vale; return c * vale;

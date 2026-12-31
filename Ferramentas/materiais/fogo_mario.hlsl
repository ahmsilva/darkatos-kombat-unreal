// O fogo do Mario (ADKFogo): a forma continua desenhada, língua por língua, mas por dentro ele queima: o calor sobe em ondas, a beirada é comida pelo ar e o miolo brilha mais do que a tela mostra, para o clarão da câmera se espalhar.
// U0 = (de -1 a 1 de uma beirada à outra, de 0 a 1 do pé à ponta); U1 = (tipo, camada: 0 borda, 1 meio, 2 miolo, 3 detalhe); U2 = (alfa, 1 = cores da transformação); U3 = (comprimento em meias larguras, sorte)
// tipo 0 faixa chapada, 1 cano (o corte vem do lado do rosto), 2 halo de ar quente
float a = 0, vale = saturate((FundoCena - Fundo) / 6); float3 c = 0; int tipo = round(U1.x), k = round(U1.y); float sol = U2.y;
if (tipo == 2) { float d = dot(U0, U0), e = saturate(1 - d); c = lerp(float3(1, 0.13, 0.015), float3(1, 0.3, 0.05), sol) * e * e * exp(-d * 2.2) * U2.x; vale = saturate((FundoCena - Fundo) / 40); }
else if (k == 3) { a = U2.x; c = Vc * Vc * (1 + U3.y) * a; } // presas, olhos e listras do tigre: a cor de cada um
else
{
	float de = tipo == 1 ? dot(normalize(Face), Olhar) : 1 - abs(U0.x), x = tipo == 1 ? U0.x : U0.x * 0.5, t = T * (1 + 0.15 * sol), s = U0.y;
	float2 p = float2(x * 0.42 + U3.y * 0.37, U3.x * 0.052 - U3.y * 0.61);
	float2 torce = K.ru(tN, tNSampler, p * 0.8 + float2(0.13, -t * 0.55)).rg - 0.5; // o ar quente entorta tudo o que sobe
	float4 n1 = K.ru(tN, tNSampler, p + torce * 0.16 + float2(0, -t * 0.95)), n2 = K.ru(tN, tNSampler, p * 2.3 + torce * 0.3 + float2(0.4, -t * 1.9));
	float n = n1.r * 0.62 + n2.g * 0.38, veia = n1.b * 0.55 + n2.b * 0.45;
	// a beirada: firme no pé e cada vez mais rasgada para a ponta
	float come = (0.2 + 0.85 * s * s) * n, macia = k == 0 ? 0.13 : k == 1 ? 0.24 : 0.36;
	a = K.sv(0, macia, (tipo == 1 ? de * 1.15 : de) + 0.02 - come * (tipo == 1 ? 0.7 : 1)) * U2.x; if (tipo == 1 && de <= 0) a = 0;
	// o calor: cada camada tem o seu, e a turbulência o puxa para a de cima ou para a de baixo; é isso que tira a cara de papel recortado
	float h = 0.14 + 0.27 * k + 0.24 * (saturate(de * 1.3) - 0.5) + 0.56 * (n - 0.5) + 0.2 * (veia - 0.55) - 0.16 * s; h = saturate(h);
	float3 brasa = lerp(float3(0.42, 0.010, 0.002), float3(0.62, 0.016, 0.002), sol), verm = lerp(float3(0.72, 0.022, 0.003), float3(1, 0.045, 0.004), sol), lar = lerp(float3(1, 0.17, 0.010), float3(1, 0.27, 0.018), sol), ama = lerp(float3(1, 0.60, 0.075), float3(1, 0.74, 0.22), sol), claro = float3(1, 0.90, 0.58);
	c = lerp(brasa, verm, K.sv(0, 0.24, h)); c = lerp(c, lar, K.sv(0.20, 0.52, h)); c = lerp(c, ama, K.sv(0.50, 0.80, h)); c = lerp(c, claro, K.sv(0.80, 1, h));
	c *= (0.85 + 1.5 * K.sv(0.05, 0.5, h) + 2.3 * h * h * h) * a;
}
Alfa = a * vale; return c * vale;

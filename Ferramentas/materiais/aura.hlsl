// aura: uma cortina de chamas atrás do lutador, labaredas em volta e um contorno que respira
// U1 = fase e força | U2 = tipo (1 = contorno) e espelho | U3 = tempo e quanto acende | U4.x = preta | U4.y e U5 = miolo
float2 q = U0; float fase = U1.x, t = U3.x, f = U3.y, a, h; float3 cor = Vc * Vc, quente = float3(U4.y, U5), c;
if (U2.x > 0.5) // contorno em gota: estreito nos pés, largo no peito e aberto em línguas no alto
{
	float y = q.y, x = (q.x - 0.5) * 2, l = 0.5 * pow(max(sin(3.1416 * pow(clamp(y * 0.93 + 0.02, 0, 1), 0.62)), 0), 0.75) + 0.03; float4 n = K.ru(tN, tNSampler, float2(x * 0.32 + 0.5, y * 0.42 - t * 0.95)), m = K.ru(tN, tNSampler, float2(x * 0.8, y * 0.9 - t * 1.9)); float e = abs(x) / l + (n.r - 0.5) * (0.5 + y * 1.5) + (m.a - 0.5) * 0.45 * y;
	float b = (1 - K.sv(1, 1.35, e)) * K.sv(0.25, 0.98, e), v = pow(n.b, 2.5); h = b * (0.36 + 0.3 * v) * (1 - y * 0.3); h += (1 - K.sv(0.2, 1.2, e)) * 0.05 * (1 - y); h *= K.sv(0, 0.1, y) * (1 - K.sv(0.72, 1, y));
}
else
{
	float2 w = float2(K.ru(tN, tNSampler, float2(q.x * 0.5 + fase, q.y * 0.6 - t * 1.1)).r, K.ru(tN, tNSampler, float2(q.x * 0.5, q.y * 0.6 - t * 1.4 + fase)).g) - 0.5, k = float2(U2.y > 0 ? q.x : 1 - q.x, q.y) + w * float2(0.14, 0.1) * q.y;
	h = K.filme(tF, tFSampler, float2(16, 5), t * 38 + fase * 80, 80, true, k).g; h *= 0.72 + 0.6 * K.ru(tN, tNSampler, float2(q.x * 1.3 + fase, q.y * 1.5 - t * 2.1)).a;
	h *= U1.y * K.sv(0.02, 0.3, q.y + w.x * 0.35 - 0.25 * abs(q.x - 0.5)) * (1 - K.sv(0.7, 1, q.y)) * K.sv(0, 0.12, q.x) * (1 - K.sv(0.88, 1, q.x));
}
if (U4.x > 0.5) { float4 k = K.treva(h * 1.1, cor, quente); c = k.rgb * 0.65; a = k.a * 0.76; } else { c = K.brasa(min(0.95, h * 0.92), cor, quente) * 1.28; a = K.sv(0.04, 0.46, h) * 0.34; }
f *= saturate((FundoCena - Fundo) / 20 + 0.25); Alfa = a * f; return c * f;

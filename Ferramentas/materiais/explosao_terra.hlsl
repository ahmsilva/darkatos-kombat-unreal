// O fogo da Terra no Fim do Mundo: o ponto em brasa por onde o raio entrou, o que jorra do outro lado, por onde ele sai, a luz que vaza das rachaduras e a explosão em volume, com a casca de choque. Anda pelo raio de visão até o pedaço mais próximo, então os destroços furam o fogo e aparecem dentro dele. A placa só diz onde calcular
// eixo = para onde o raio vai; entra, sai e vaza = 0 a 1; raioF e fogo = tamanho e calor da explosão, ex = segundos depois dela
// golpe = 0 a 1, o clarão que nasce atrás do planeta ainda inteiro; ar = 0 a 1, a atmosfera se descolando, e 1 dali em diante
Alfa = 0; float poeira = 0.32 * exp(-ex * 0.24) * K.sv(0.05, 0.6, ex); if (fogo + poeira < 0.012 && entra + sai + vaza + golpe < 0.01 && (ar < 0.01 || ex > 6)) return 0;
float3 o = (WSDemote(Olho) - WSDemote(Centro)).xzy / ASTRO, l = (WSDemote(Lugar) - WSDemote(Centro)).xzy / ASTRO - o; float pl = length(l); float3 d = l / pl; float ate = pl * FundoCena / max(Fundo, 1), b = dot(o, d); float3 m = o - d * b, um = m / max(length(m), 1e-3), c = 0; float perto = length(m), T = 1, sorte = frac(sin(dot(d.xy * 913 + frac(t) * 7, float2(12.9898, 78.233))) * 43758.5453);
if (entra > 0.01) // por onde ele entrou: um ponto em brasa no chão, e o ar quente em volta. O raio nasce lá embaixo: nada vem de fora
{
	float3 q = -eixo * 1.004 - o; float kq = dot(q, d), rq = length(q - d * kq), treme = 0.85 + 0.15 * sin(t * 9) + 0.25 * (E.n3(float3(um.xy * 40, t * 3)) - 0.5);
	c += (float3(1, 0.72, 0.42) * exp(-rq * rq * 2600) * 1.6 + float3(1, 0.3, 0.07) * (exp(-rq * 26) * 0.75 + exp(-rq * 9) * 0.1)) * treme * entra * K.sv(0.22, 0.03, kq - ate); // atrás da beira do planeta ele some aos poucos
}
if (sai > 0.01) // o jorro: rocha derretida cuspida para fora, junto com o raio
{
	float da = dot(d, eixo), oa = dot(o, eixo), den = max(1 - da * da, 0.12), alc = 0.9 / sqrt(den), passo = 2 * alc / 36, k0 = (oa * da - b) / den; // em volta do ponto em que o olhar passa mais perto do eixo
	for (int i = 0; i < 36; i++)
	{
		float k = k0 - alc + (i + sorte) * passo; if (k < 0) continue; if (k >= ate || T < 0.02) break;
		float3 p = o + d * k; float h = dot(p, eixo) - 0.95; if (h < 0) continue; float3 v = p - eixo * dot(p, eixo); float x = length(v) / (0.085 + h * 0.5); if (x > 1.4 || h > 1.7) continue;
		float3 y = v * 8.5 + eixo * (h * 3.4 - t * 3.1) + 9; y += (E.n3(y * 0.8 + 3) - 0.5) * 1.5; float f = E.fb(y), g = E.n3(y * 4.1);
		float corpo = saturate((f * 0.7 + g * 0.3 - 0.33 - x * x * 0.3) * 2.4) * K.sv(1.4, 0.8, x) * K.sv(1.7, 1.1, h) * exp(-h * 1.35 / max(sai, 0.05)) * sai; if (corpo < 0.002) continue; // as beiras somem aos poucos: cortadas de uma vez, viram grão
		float arde = saturate(1.08 - h * 0.5 - x * 0.42 + (f - 0.5) * 0.9), cobre = 1 - exp(-corpo * passo * 30);
		c += T * cobre * (E.calor(arde * 0.95) + float3(0.2, 0.09, 0.05) * (1 - arde)); T *= 1 - cobre;
	}
	float hj = max(0, oa + k0 * da - 0.95), rj = length(o + d * k0 - eixo * (oa + k0 * da)); c += float3(1, 0.42, 0.14) * exp(-rj * 7 - hj * 2.2) * step(0.0001, oa + k0 * da) * sai * 0.6 * step(k0, ate); // clarão em volta do furo
}
float raios = pow(E.n3(um * 6 + t * 0.12), 3) * 1.5 + pow(E.n3(um * 17 - t * 0.09), 5) * 2.4; // riscos de luz que saem do centro
c += float3(1, 0.5, 0.18) * vaza * (raios * 1.2 + 0.12) * exp(-max(0, perto - 0.95) * 2.1) * lerp(K.sv(0.86, 1.04, perto), 1, K.sv(0, 0.25, ex));
if (golpe > 0.001) // a luz vem de trás: só passa por fora do planeta, mais forte do lado por onde o raio saiu
{
	float lado = 0.45 + 0.55 * saturate(0.5 + 0.7 * dot(um, eixo)), fora = max(0, perto - 1), abre = K.sv(0.985, 1.012, perto);
	c += float3(1, 0.93, 0.82) * golpe * abre * lado * (exp(-fora * 14) * 5 + exp(-fora * 1.7) * (1.1 + raios * 0.7));
}
float raioE = raioF * 1.3, s = raioE * raioE - perto * perto;
if (ex > 0 && s > 0 && fogo + poeira > 0.012)
{
	s = sqrt(s); float a = max(0, -b - s), z = min(ate, -b + s), passo = 2 * raioE / 30, oca = K.sv(0.25, 1.6, ex);
	for (int i = 0; i < 30; i++)
	{
		float k = a + (i + sorte) * passo; if (k >= z || T < 0.02) break;
		float3 p = o + d * k; float lp = length(p); float3 up = p / max(lp, 1e-3), u = p / raioF; float r = lp / raioF / (0.72 + 0.56 * E.n3(up * 2.9 + 5)); if (r > 1) continue; // a beira avança em línguas, não numa bola perfeita
		float3 y = u * 3.1 - up * t * 0.22 + 20; y += (E.n3(y * 0.9 + 7) - 0.5) * 1.5; float f = lerp(E.fb(y), E.fb(up * 5.5 + r * 1.3 - ex * 0.5 + 40), 0.42), g = E.n3(y * 5.3); // rolos de fogo misturados com jatos que fogem do centro
		float corpo = saturate((f * 0.72 + g * 0.28 - 0.35 - r * r * 0.3) * 3.6) * lerp(1, K.sv(0, 0.62, r) * 0.85 + 0.15, oca) * K.sv(1, 0.8, r); if (corpo < 0.003) continue;
		float arde = saturate(fogo * (1.14 - r * 0.6) + (f - 0.5) * 1.25 * sqrt(fogo)), cobre = 1 - exp(-corpo * (5.8 * fogo + poeira) * passo * 2.4); // perto do centro branco, na beira vermelho e fumaça
		float3 po_ = float3(0.2, 0.135, 0.1) * (0.3 + 0.7 * saturate(0.5 + 0.5 * dot(u, E.sol()))) + float3(1, 0.24, 0.05) * exp(-r * 2.4) * exp(-ex * 0.4) * 1.3; c += T * cobre * (E.calor(arde * 0.96) * saturate(fogo * 3) + po_ * (1 - arde * 0.7)); T *= 1 - cobre;
	}
}
if (ar > 0)
{
	c += float3(1, 0.62, 0.3) * fogo * fogo * (exp(-perto * 1.9) * 0.75 + raios * exp(-perto * 0.75) * 0.55); // clarão que vaza para os lados, em riscos
	float Rs = 1.01 + 0.10 * ar + 2.6 * (1 - exp(-ex * 0.42)), x = perto / Rs; c += lerp(float3(0.22, 0.52, 1), float3(0.62, 0.78, 1), K.sv(0.3, 2, ex)) * (x < 1 ? pow(x, 26) * 0.55 : exp(-(x - 1) * 120)) * K.sv(0, 0.3, ar) * exp(-ex * 0.75) * (0.35 + 1.1 * E.n3(um * 8 + 2)) * 1.3; // a atmosfera arrancada, uma casca azul e fina que sai antes do fogo: só se vê de lado, onde ela é funda
}
Alfa = 1 - T; return min(c, 9);
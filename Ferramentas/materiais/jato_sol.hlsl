// o plasma que o raio arranca do sol, em volume: sobe do furo, abre como uma flor e esfria. Mesma caminhada pelo raio de visão de fogo_terra.hlsl; os destroços furam o fogo
Alfa = 0; float forca = K.sv(0, 0.12, desde) * (0.25 + 0.75 * exp(-max(0, desde - 1.6) * 0.75)) * pow(saturate(1 - apaga), 1.6) * step(0.0005, desde); if (forca < 0.01) return 0;
float3 o = (WSDemote(Olho) - WSDemote(Centro)).xzy / (5500 * tam), l = (WSDemote(Lugar) - WSDemote(Centro)).xzy / (5500 * tam) - o, C = alvo * 1.42; float pl = length(l); float3 d = l / pl; float ate = pl * FundoCena / max(Fundo, 1), RJ = 0.68, b = dot(o - C, d), s = RJ * RJ - dot(o - C - d * b, o - C - d * b); float3 c = 0; float T = 1;
if (s > 0)
{
	s = sqrt(s); float a = max(0, -b - s), z = min(ate, -b + s), passo = 2 * RJ / 20, sorte = frac(sin(dot(d.xy * 913 + frac(t) * 7, float2(12.9898, 78.233))) * 43758.5453), comprido = 0.12 + 0.95 * (1 - exp(-desde * 1.5));
	for (int i = 0; i < 20; i++)
	{
		float k = a + (i + sorte) * passo; if (k >= z || T < 0.02) break;
		float3 p = o + d * k; float e = dot(p, alvo), h = e - 0.93; if (h < 0) continue; float3 f = p - alvo * e; float w = length(f), h1 = h / comprido, boca = 0.2 + 0.5 * h * (0.4 + h);
		float3 y = p * 4.6 - alvo * t * 1.1 + 20; y += (E.n3(y * 0.8 + 7) - 0.5) * 1.2; float r1 = E.fb(y), r2 = E.n3(y * 4.7), petala = exp(-pow((w - boca) / (0.05 + 0.12 * h), 2)), miolo = exp(-pow(w / (0.1 + 0.16 * h), 2));
		float corpo = saturate((r1 * 0.75 + r2 * 0.3 - 0.4) * 3.2) * (petala * 0.8 + miolo) * K.sv(1.05, 0.5, h1) * K.sv(0, 0.08, h) * K.sv(RJ, RJ * 0.72, length(p - C)); if (corpo < 0.004) continue;
		float arde = saturate((0.98 - 0.55 * h1 + (r1 - 0.5) * 0.8 - 0.25 * petala) * (0.45 + 0.55 * forca)), cobre = 1 - exp(-corpo * 7 * forca * passo * 2); c += T * cobre * E.calor(arde); T *= 1 - cobre;
	}
}
Alfa = 1 - T; return min(lerp(c, c.yxz * float3(0.4, 1, 1), verde), 9);

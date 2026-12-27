// a explosão em volume: anda pelo raio de visão e soma fogo e poeira até o pedaço mais próximo, então os destroços furam o fogo e aparecem dentro dele. A placa só diz onde calcular
Alfa = 0; float poeira = 0.32 * exp(-ex * 0.24) * K.sv(0.05, 0.6, ex); if (fogo + poeira < 0.012) return 0;
float3 o = (WSDemote(Olho) - WSDemote(Centro)).xzy / ASTRO, l = (WSDemote(Lugar) - WSDemote(Centro)).xzy / ASTRO - o; float pl = length(l); float3 d = l / pl; float ate = pl * FundoCena / max(Fundo, 1), b = dot(o, d), perto = length(o - d * b), s = raioF * raioF - perto * perto; float3 c = 0; float T = 1;
if (s > 0)
{
	s = sqrt(s); float a = max(0, -b - s), z = min(ate, -b + s), passo = 2 * raioF / 20, sorte = frac(sin(dot(d.xy * 913 + frac(t) * 7, float2(12.9898, 78.233))) * 43758.5453), oca = K.sv(0.25, 1.6, ex);
	for (int i = 0; i < 20; i++)
	{
		float k = a + (i + sorte) * passo; if (k >= z || T < 0.02) break;
		float3 p = o + d * k; float r = length(p) / raioF; float3 u = p / raioF, y = u * 3.1 - normalize(p + 1e-4) * t * 0.22 + 20; y += (E.n3(y * 0.9 + 7) - 0.5) * 1.3; float f = E.fb(y), g = E.n3(y * 5.3);
		float corpo = saturate((f * 0.72 + g * 0.28 - 0.36 - r * r * 0.3) * 3.4) * lerp(1, K.sv(0, 0.62, r) * 0.85 + 0.15, oca) * K.sv(1, 0.8, r) ; if (corpo < 0.003) continue;
		float arde = saturate(fogo * (1.12 - r * 0.62) + (f - 0.5) * 1.1 * sqrt(fogo)), cobre = 1 - exp(-corpo * (5.5 * fogo + poeira) * passo * 2.2); // perto do centro branco, na beira vermelho e fumaça
		
#ifdef LUA
		float3 po_ = float3(0.17, 0.165, 0.175) * (0.3 + 0.7 * saturate(0.5 + 0.5 * dot(u, normalize(float3(-0.8, 0.3, 0.52))))) + float3(0.35, 0.16, 1) *
#else
		float3 po_ = float3(0.2, 0.135, 0.1) * (0.3 + 0.7 * saturate(0.5 + 0.5 * dot(u, E.sol()))) + float3(1, 0.24, 0.05) *
#endif
		 exp(-r * 2.4) * exp(-ex * 0.4) * 1.3; c += T * cobre * (E.calor(arde * 0.96) * saturate(fogo * 3) + po_ * (1 - arde * 0.7)); T *= 1 - cobre;
	}
}
#ifdef LUA
c += float3(0.6, 0.5, 1) * fogo * fogo * exp(-perto * 1.9) * 1.1;
#else
c += float3(1, 0.62, 0.3) * fogo * fogo * exp(-perto * 1.9) * 1.1; // clarão que vaza para os lados
#endif
#ifdef LUA
c = lerp(c, c.xzy, verde);
#endif
Alfa = 1 - T; return min(c, 9);
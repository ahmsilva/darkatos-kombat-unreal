// Nuvens com volume, percorridas ponto a ponto: um banco de cúmulos entre BASE e TOPO, em km, com o sol atravessando e o buraco que o Dedos abre ao passar.
// Usado pelo céu das arenas (ceu.hlsl), visto do chão, e pela subida (orbita.hlsl), que passa por dentro dele. y para cima
#define NUVEM_BASE 1.0
#define NUVEM_TOPO 2.6
struct FDKNuvens
{
	float sv(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
	float h1(float3 p) { p = frac(p * 0.1031); p += dot(p, p.zyx + 31.32); return frac((p.x + p.y) * p.z); }
	float n3(float3 p) { float3 i = floor(p), f = p - i; f = f * f * (3 - 2 * f); float2 e = float2(0, 1); return lerp(lerp(lerp(h1(i), h1(i + e.yxx), f.x), lerp(h1(i + e.xyx), h1(i + e.yyx), f.x), f.y), lerp(lerp(h1(i + e.xxy), h1(i + e.yxy), f.x), lerp(h1(i + e.xyy), h1(i + e.yyy), f.x), f.y), f.z); }
	/** quanto há de nuvem no ponto p. furo = meio (x, z) e raio do buraco, e w = quanto ela ainda falta para se formar; fino: com os flocos miúdos, que de longe ou na conta da sombra não fazem falta */
	float densa(float3 p, float4 furo, float anda, bool fino)
	{
		float h = (p.y - NUVEM_BASE) / (NUVEM_TOPO - NUVEM_BASE); if (h <= 0 || h >= 1) return 0;
		float3 q = p + float3(anda, 0, anda * 0.4) + 40; float w = n3(q * 1.15) * 0.54 + n3(q * 2.7 + 11) * 0.27; w += fino ? n3(q * 6.3 + 5) * 0.125 + n3(q * 14.5 + 3) * 0.065 : 0.095;
		float lim = 0.43 + 0.27 * h * h + 0.26 * (1 - sv(0, 0.12, h)) + 0.45 * furo.w; // base reta, topo em cúpulas
		if (furo.z > 0.001) { float r = length(p.xz - furo.xy) / furo.z + (w - 0.5) * 0.9; lim += 0.8 * (1 - sv(0.62, 1.12, r)); float b = (r - 1.38) / 0.30; lim -= 0.13 * exp(-b * b); } // o ar empurrado abre o meio e se amontoa na beira
		return saturate((w - lim) * 6.5);
	}
	/** o que se vê de o no rumo d: devolve a luz das nuvens; resta = o que passa por elas; longe = a quantos km está a primeira. s: para o sol; passos: 18 a 24; grao: 0 a 1, um por ponto da tela, para os passos não virarem degraus */
	float3 marcha(float3 o, float3 d, float3 s, float4 furo, float3 corSol, float3 alto, float3 baixo, float anda, int passos, float grao, inout float resta, inout float longe)
	{
		resta = 1; longe = 0; float dy = abs(d.y) < 0.0005 ? (d.y < 0 ? -0.0005 : 0.0005) : d.y, a = (NUVEM_BASE - o.y) / dy, b = (NUVEM_TOPO - o.y) / dy, de = max(min(a, b), 0), ate = max(a, b); if (ate <= de || furo.w >= 1) return 0;
		ate = min(ate, de + 4.5 + de * 0.35); longe = de; float passo = (ate - de) / passos, mu = dot(d, s); float3 L = 0; bool fino = de < 24;
		float g1 = 0.62, g2 = -0.22, fase = 0.62 * (1 - g1 * g1) / pow(max(1 + g1 * g1 - 2 * g1 * mu, 1e-3), 1.5) + 0.38 * (1 - g2 * g2) / pow(max(1 + g2 * g2 - 2 * g2 * mu, 1e-3), 1.5); fase = min(fase, 3.6); // contra o sol a beira acende
		for (int i = 0; i < passos; i++)
		{
			float3 p = o + d * (de + (i + grao) * passo); float x = densa(p, furo, anda, fino); if (x <= 0.004) continue;
			float tapa = densa(p + s * 0.10, furo, anda, false) * 0.16 + densa(p + s * 0.34, furo, anda, false) * 0.34 + densa(p + s * 0.85, furo, anda, false) * 0.5; tapa *= 7.5;
			float sol = (exp(-tapa) * 0.78 * fase + exp(-tapa * 0.22) * 0.34) * (0.62 + 0.38 * (1 - exp(-x * 5))), h = saturate((p.y - NUVEM_BASE) / (NUVEM_TOPO - NUVEM_BASE)); // a segunda parte é a luz que já bateu em muitas gotas
			float a_ = 1 - exp(-x * 7.5 * passo); L += resta * a_ * (corSol * sol + lerp(baixo, alto, sv(0.05, 0.9, h)) * (1 - 0.35 * x)); resta *= 1 - a_; if (resta < 0.02) { resta = 0; break; }
		}
		return L;
	}
};
FDKNuvens Nv;

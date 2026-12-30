// o ar da Terra: a cor do céu e do sol pela luz que o ar, a poeira e o ozônio espalham. Usado pelo céu das arenas (ceu.hlsl) e pela subida do Dedos (orbita.hlsl)
struct FDKAr
{
	/** quanto ar há do ponto (km de altura) até o espaço, no rumo de seno m; H = em quantos km ele rareia */
	float coluna(float km, float m, float H) { float x = (6360 + km) / H, c = sqrt(1.5708 * x); return H * exp(-km / H) * c / ((c - 1) * saturate(m) + 1); }
	float ozonio(float km, float m) { m = saturate(m); return 15 * saturate((40 - km) / 30) / sqrt(m * m + 0.012); }
	/** o que sobra da luz do sol depois do ar */
	float3 passa(float km, float m) { return exp(-(coluna(km, m, 8) * float3(0.005802, 0.013558, 0.0331) + coluna(km, m, 1.2) * 0.0071 + ozonio(km, m) * float3(0.00065, 0.001881, 0.000085))); }
	/** a luz do céu no rumo v (y para cima), com o sol em s; mu = dot(v, s) */
	float3 ceu(float y, float altura, float mu)
	{
		float3 L = 0, some = 0; float b = 6360 * y, fim = sqrt(b * b + 766800.0) - b, antes = 0, g = 0.76;
		float azul = 0.0596831 * (1 + mu * mu), branco = 0.1193662 * (1 - g * g) * (1 + mu * mu) / ((2 + g * g) * pow(max(1 + g * g - 2 * g * mu, 1e-4), 1.5));
		for (int i = 0; i < 10; i++)
		{
			float ate = fim * pow((i + 1) * 0.1, 2.2), t = (antes + ate) * 0.5, d = ate - antes; antes = ate;
			float km = sqrt(40449600.0 + t * t + 12720 * t * y) - 6360; float3 ar = exp(-km / 8) * float3(0.005802, 0.013558, 0.0331); float po = exp(-km / 1.2) * 0.0063936;
			float3 tira = ar + po * 1.11 + saturate(1 - abs(km - 25) / 15) * float3(0.00065, 0.001881, 0.000085);
			L += exp(-some - tira * d * 0.5) * passa(km, altura) * (ar * azul + po * branco + (ar + po) * 0.045) * d; some += tira * d; // 0.045: a luz que já bateu no ar mais de uma vez
		}
		return L;
	}
	/** a mesma conta para quem está a km de altura e pode olhar para baixo. resta: o que ainda passa do que está atrás do ar; chao: a quantos km o olhar bate na Terra, ou -1 */
	float3 visto(float km, float y, float altura, float mu, out float3 resta, out float chao)
	{
		float r0 = 6360 + km, b = r0 * y, no = b * b - km * (12720 + km), g = 0.76; chao = y < 0 && no > 0 ? -b - sqrt(no) : -1; // km * (12720 + km) = r0² - 6360²
		float fim = chao > 0 ? chao : sqrt(max(b * b + (6460 - r0) * (6460 + r0), 0)) - b, antes = 0; float3 L = 0, some = 0;
		float azul = 0.0596831 * (1 + mu * mu), branco = 0.1193662 * (1 - g * g) * (1 + mu * mu) / ((2 + g * g) * pow(max(1 + g * g - 2 * g * mu, 1e-4), 1.5));
		for (int i = 0; i < 12; i++)
		{
			float ate = fim * pow((i + 1) / 12.0, 1.8), t = (antes + ate) * 0.5, d = ate - antes; antes = ate;
			float h = max(km + (t * t + 2 * r0 * t * y) / (2 * r0), 0); float3 ar = exp(-h / 8) * float3(0.005802, 0.013558, 0.0331); float po = exp(-h / 1.2) * 0.0063936;
			float3 tira = ar + po * 1.11 + saturate(1 - abs(h - 25) / 15) * float3(0.00065, 0.001881, 0.000085);
			L += exp(-some - tira * d * 0.5) * passa(h, altura) * (ar * azul + po * branco + (ar + po) * 0.045) * d; some += tira * d;
		}
		resta = exp(-some); return L;
	}
};
FDKAr Ar;

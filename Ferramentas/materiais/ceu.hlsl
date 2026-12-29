// céu físico: o azul, o horizonte e a cor do sol saem da altura do sol (RumoSol, de DKArena), pela luz que o ar, a poeira e o ozônio espalham. As nuvens são as do HDRI original (Ferramentas/arena/ceu.py), acesas pelo sol daqui. Tempestade, Raio e Brasa por cima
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
};
FDKAr Ar;
float3 v = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy, solDir = normalize(RumoSol.xzy); float y = max(v.y, 0); float2 p = v.xz / (y + 0.12) * 1.1;
float mu = dot(v, solDir), frente = saturate(mu); float3 corSol = Ar.passa(0, solDir.y); corSol /= max(corSol.r, 1e-3);
float3 c = Ar.ceu(y, solDir.y, mu) * 13; float baixa = 1 - K.sv(-0.01, 0.17, v.y), lum = dot(c, float3(0.2126, 0.7152, 0.0722));
c = c * (1 - baixa * 0.55) + lum * (float3(1.03, 1.0, 0.97) + float3(0.10, 0, -0.12) * frente * frente * frente) * baixa * 0.55; // a umidade do mar clareia o horizonte
lum = dot(c, float3(0.2126, 0.7152, 0.0722)); c /= 1 + 0.42 * lum * sqrt(lum);
// as nuvens: luz (1 = meio-tom), quanto tampam e o véu fino em volta
float u = frac(0.5950 + (atan2(v.z, v.x) - atan2(solDir.z, solDir.x)) / 6.28318), el = asin(clamp(v.y, -0.02, 1)) / 3.14159;
float3 nuvem = tC.SampleLevel(tCSampler, float2(u, (0.5 - el) * 2048.0 / 1060.0), 0).rgb; float ilum = K.sv(0.62, 1.55, nuvem.r), some = 1 - exp(-y * 13);
float3 corNuvem = float3(0.80, 0.95, 1.22) * 0.232 * (0.95 + 0.50 * ilum) + corSol * float3(1, 0.97, 0.92) * (1.02 * pow(ilum, 1.2) * (0.62 + 0.38 * frente * frente) + 0.06 + 0.9 * pow(frente, 20.0) * (1 - 0.55 * nuvem.g)); // sombra azulada, topo dourado, e a beira que acende contra o sol
c += (corSol * 0.10 + 0.05) * nuvem.b * (1 - nuvem.g) * some;
c = lerp(c, corNuvem, saturate(nuvem.g) * some);
c += corSol * (pow(frente, 380.0) * 2.6 + pow(frente, 48.0) * 0.22) * (1 - 0.6 * nuvem.g); // o clarão em volta do sol
if (View.RenderingReflectionCaptureMask < 0.5) c += corSol * 34.0 * smoothstep(0.99980, 0.99992, mu); // o disco do sol; a luz do céu não o conta, porque o sol já é uma luz à parte
if (Noite > 0) // o céu de Belo Horizonte de noite: as nuvens pegam o amarelo da cidade por baixo. Quem mede a luz recebe um céu mais claro do que se vê, para os lutadores não sumirem
{
	float3 e = lerp(float3(0.115, 0.066, 0.050), float3(0.006, 0.008, 0.022), pow(saturate(y), 0.42)), g = floor(v * 190); float s1 = K.hh(g.xy + g.z * 7.3), brilha = (1 - K.sv(0.05, 0.20, length(frac(v * 190) - 0.5))) * step(0.9965, s1) * K.sv(0.12, 0.5, y) * (1 - saturate(nuvem.g * 1.6));
	e = lerp(e, lerp(float3(0.088, 0.052, 0.048), float3(0.030, 0.026, 0.040), K.sv(0.05, 0.8, y)) * (0.55 + 0.6 * ilum), saturate(nuvem.g) * some * 0.85) + brilha * 0.35 * frac(s1 * 9973);
	c = lerp(c, View.RenderingReflectionCaptureMask < 0.5 ? e : lerp(float3(0.50, 0.40, 0.34), float3(0.24, 0.27, 0.42), K.sv(0, 0.7, y)), Noite);
}
if (Tempestade > 0 && View.RenderingReflectionCaptureMask < 0.5) // a luz que o céu manda continua a de dia, só mais fraca, como no original
{
	float g = 1.6 / (length(v.xz) / (y + 0.15) + 0.35) + T * 0.35; float2 e = float2(cos(g) * p.x + sin(g) * p.y, -sin(g) * p.x + cos(g) * p.y) * 1.3;
	float w = K.rn(e + T * 0.2) * 0.55 + K.rn(e * 2.3 - T * 0.3) * 0.3, fino = K.rn(e * 5) * 0.55 + K.rn(e * 11 + T * 0.25) * 0.3 + K.rn(e * 23) * 0.15; w += fino * 0.15;
	float3 z = lerp(float3(0.02, 0.012, 0.05), float3(0.17, 0.09, 0.34), K.sv(0.35, 0.75, w)); z += float3(0.55, 0.3, 1) * K.sv(0.93, 1, y) * 0.7 * step(0.45, w); z = lerp(z, float3(0.32, 0.14, 0.55), (1 - K.sv(0, 0.12, y)) * 0.6); z *= 0.82 + 0.36 * fino;
	if (Raio > 0) // o clarão nasce dentro da nuvem, em volta de onde o raio saiu: o miolo fino estoura e o grosso fica recortado na frente
	{
		float perto = saturate(dot(v, normalize(OndeRaio.xyz - WSDemote(Meio)).xzy)), grosso = K.sv(0.3, 0.72, w * 0.6 + fino * 0.4);
		z += (float3(0.42, 0.3, 1) * pow(perto, 5) * lerp(1.1, 0.25, grosso) + float3(0.85, 0.8, 1) * pow(perto, 42) * lerp(2.6, 0.7, grosso) + float3(0.05, 0.035, 0.12)) * Raio * K.sv(-0.02, 0.1, v.y);
	}
	c = lerp(c, z, Tempestade);
}
if (Brasa > 0 && View.RenderingReflectionCaptureMask < 0.5) // o chão aberto tinge o céu de baixo para cima; a cor da luz do céu quem muda é DKArena
	c = lerp(c, (CorBrasa + 0.07) * (0.16 + 0.95 * dot(c, float3(0.3, 0.5, 0.2))), Brasa * lerp(0.85, 0.5, K.sv(0, 0.6, v.y)));
return c;

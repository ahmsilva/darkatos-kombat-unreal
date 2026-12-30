// O que já quebrou no chão desta luta. tD é o mapa de dano, pintado por carimbo.hlsl e guardado em DKRuina.cpp: vermelho = racha (0 inteiro, de 0,65 para cima a terra cede, 1 = buraco aberto), verde = queimado, azul = quanto o bloco subiu ou desceu (0,5 = no lugar)
// DanoOnde = meio do mapa e metade do tamanho dele, em metros. A mesma conta serve ao volume (chao_alto.hlsl), à cor e à luz
struct FDano
{
	float sv(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
	float3 ler(Texture2D t, SamplerState s, float2 p, float4 o) { float2 u = (p - o.xy) / max(o.z, 1) * 0.5 + 0.5; float2 f = abs(u - 0.5); return max(f.x, f.y) > 0.499 ? float3(0, 0, 0.5) : t.SampleLevel(s, u, 0).rgb; }
	/** tremido da quebra, de -0,5 a 0,5: a beira sai em dentes e lascas */
	float dente(float2 p) { FDK K; return K.rn(p * 4.3) * 0.5 + K.rn(p * 11.7 + 3) * 0.32 + K.rn(p * 29.0 + 8) * 0.18 - 0.5; }
	/** altura em cm: o bloco solto sai do plano, a beira da fenda se levanta um pouco e a terra cai lá dentro */
	float alto(float3 d, float2 p)
	{
		if (d.r < 0.01) return 0;
		float n = dente(p), x = d.r + n * 0.26 * sv(0.2, 0.5, d.r), perto = sv(0.02, 0.1, d.r), cai = sv(0.615, 0.68, x);
		return perto * ((d.b - 0.5) * 16 + n * 2.2 * (1 - cai)) + 1.8 * sv(0.22, 0.56, x) * (1 - sv(0.57, 0.63, x)) - 1.6 * sv(0.55, 0.63, x) - cai * (13 + 27 * sv(0.66, 0.95, x) + n * 9);
	}
	/** veste a quebra: terra viva nas paredes, sombra no fundo, pó claro na beira e carvão onde queimou. dentro: a cor do que há embaixo */
	void pinta(inout float3 cor, inout float3 normal, inout float aspereza, inout float espelho, inout float oclusao, float3 dentro, Texture2D t, SamplerState s, float2 p, float4 o)
	{
		float3 d = ler(t, s, p, o); if (d.r + d.g < 0.015) return;
		const float e = 0.03; float n = dente(p), h = alto(d, p); float2 g = float2(alto(ler(t, s, p + float2(e, 0), o), p + float2(e, 0)), alto(ler(t, s, p + float2(0, e), o), p + float2(0, e))) - h; g = clamp(g / (e * 100), -5, 5);
		float parede = sv(-2.5, -8, h), fundo = sv(-8, -38, h), solta = sv(0.12, 0.5, d.r) * (1 - parede);
		cor = lerp(cor, lerp(cor, dentro * 1.25, 0.85), solta * saturate(0.6 + n)); cor = lerp(cor, dentro * (0.78 + 0.8 * n + 0.2 * sin(h * 0.85 + n * 7)) * lerp(0.85, 0.16, fundo), parede); // a parede mostra as camadas da terra
		float q = saturate(d.g * (0.85 + 0.7 * n)); cor *= lerp(1, float3(0.17, 0.14, 0.13), q * (1 - 0.4 * parede));
		float2 base = normal.xy / max(normal.z, 0.25) * lerp(1, 0.4, parede); normal = normalize(float3(base - g, 1));
		aspereza = lerp(aspereza, 0.95, max(parede, q * 0.7)); espelho *= 1 - 0.8 * max(parede, q * 0.6); oclusao *= lerp(1, 0.1, fundo) * lerp(1, 0.6, parede) * (1 - 0.25 * sv(0.35, 0.6, d.r));
	}
};
FDano Dano;

// O que o asfalto da Praça Sete usa para não parecer pintado: fotos sem repetição à vista e tintas que, de longe, clareiam em vez de piscar. Contas em metros
// p = o quanto o chão anda de um ponto da tela para o outro. As fotos recebem gx e gy prontos (o rumo da tela no chão), por isso podem ser lidas dentro de um if
struct FAsfalto
{
	/** quanto de uma risca de meia largura h cabe num ponto da tela de largura p; x = distância até o meio dela */
	float risca(float x, float h, float p) { return saturate((min(x + p * 0.5, h) - max(x - p * 0.5, -h)) / p); }
	float soma(float x, float k) { return floor(x) * k + min(frac(x), k); }
	/** o mesmo para riscas que se repetem de 1 em 1, cada uma cheia de 0 a k */
	float tracos(float x, float k, float p) { return saturate((soma(x + p * 0.5, k) - soma(x - p * 0.5, k)) / p); }
	/** retângulo de meio tamanho h, com a beira do tamanho do ponto da tela */
	float caixa(float2 x, float2 h, float p) { return risca(x.x, h.x, p) * risca(x.y, h.y, p); }
	float2 salto(float n) { return frac(sin(float2(n * 12.9898 + 1.7, n * 78.233 + 4.1)) * 43758.5453); }
	/** a mesma foto em dois lugares sorteados, que se revezam conforme "sorte" (um ruído largo): a repetição some e quase todo ponto só lê uma vez. u = lugar na foto; r = relevo de -1 a 1 e os outros dois canais do _N; macia = quantas vezes a cor sai mais borrada que o relevo */
	void foto(Texture2D t, Texture2D tn, SamplerState s, float2 u, float2 gx, float2 gy, float sorte, float macia, out float3 c, out float4 r)
	{
		float n = floor(sorte), f = smoothstep(0.38, 0.62, sorte - n); c = 0; r = 0;
		[branch] if (f < 0.999) { float2 o = u + salto(n); c = t.SampleGrad(s, o, gx * macia, gy * macia).rgb * (1 - f); r = tn.SampleGrad(s, o, gx, gy) * (1 - f); }
		[branch] if (f > 0.001) { float2 o = u + salto(n + 1); c += t.SampleGrad(s, o, gx * macia, gy * macia).rgb * f; r += tn.SampleGrad(s, o, gx, gy) * f; }
		c *= 4; r.xy = r.xy * 2 - 1;
	}
};
FAsfalto As;

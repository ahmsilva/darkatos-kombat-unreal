// Contas de cor e de filme usadas por todos os efeitos, traduzidas de src/energia.js do jogo do navegador.
struct FDK
{
	float modu(float x, float y) { return x - y * floor(x / y); }
	float2 modu2(float2 x, float y) { return x - y * floor(x / y); }
	float sv(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
	/** foto: as do jogo original contam a altura de baixo para cima */
	float4 foto(Texture2D t, SamplerState s, float2 uv) { return t.Sample(s, float2(uv.x, -uv.y)); }
	/** ruído sempre na versão mais fina */
	float4 ru(Texture2D t, SamplerState s, float2 uv) { return t.SampleLevel(s, uv, 0); }
	/** calor de 0 a 1: frio = cor da borda, quente = cor do miolo, e no topo tudo fica branco */
	float3 brasa(float h, float3 cor, float3 quente) { float l = (exp2(h * 7.01) - 1) * 0.25; float3 c = lerp(cor, quente, sv(0.34, 0.72, h)); c = lerp(c, float3(1, 1, 1), sv(0.72, 1, h) * 0.8); return c * l; }
	/** energia preta: o calor forte vira escuridão, e só a borda acende */
	float4 treva(float h, float3 cor, float3 quente) { float b = sv(0.02, 0.16, h) * (1 - sv(0.12, 0.42, h)); return float4(lerp(cor, quente, b * b * 0.6) * b * 1.25, sv(0.06, 0.3, h)); }
	float4 quadro(Texture2D t, SamplerState s, float2 g, float f, float2 q) { f = floor(f); float2 c = float2(modu(f, g.x), floor(f / g.x)); q = clamp(q, 0.004, 0.996); return t.SampleLevel(s, float2((c.x + q.x) / g.x, (c.y + 1 - q.y) / g.y), 0); }
	/** entre um quadro e o seguinte, mistura os dois: o movimento fica liso */
	float4 filme(Texture2D t, SamplerState s, float2 g, float f, float n, bool volta, float2 q) { float a = volta ? modu(f, n) : min(f, n - 1), b = volta ? modu(a + 1, n) : min(a + 1, n - 1); return lerp(quadro(t, s, g, a, q), quadro(t, s, g, b, q), frac(a)); }
	/** ruído calculado, para o formato das manchas e das nuvens */
	float hh(float2 p) { p = frac(p * float2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
	float rn(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(hh(i), hh(i + float2(1, 0)), f.x), lerp(hh(i + float2(0, 1)), hh(i + float2(1, 1)), f.x), f.y); }
};
FDK K;

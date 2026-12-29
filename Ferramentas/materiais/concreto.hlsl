// O que os prédios, o Pirulito inteiro, o Pirulito quebrado e os montes de entulho têm em comum: a mesma foto, na mesma medida e no mesmo lugar. Por isso nada muda de textura quando quebra. Contas em metros, y para cima
struct FConcreto
{
	float3 tg, bt; float2 u, dx, dy; // a face vista de frente: os dois rumos dela, o lugar e quanto ele anda de um ponto da tela para o outro
	void plano(float3 p, float3 n) { bool deitado = abs(n.y) > 0.6; tg = deitado ? float3(1, 0, 0) : normalize(float3(n.z, 0, -n.x) + float3(1e-5, 0, 0)); bt = deitado ? float3(0, 0, 1) : float3(0, 1, 0); float3 a = ddx(p), b = ddy(p); u = float2(dot(p, tg), dot(p, bt)); dx = float2(dot(a, tg), dot(a, bt)); dy = float2(dot(b, tg), dot(b, bt)); }
	/** c: cor em volta de 1; r: relevo de -1 a 1, aspereza e frestas. e: quantas vezes a foto cabe num metro */
	void foto(Texture2D t, Texture2D tn, SamplerState s, float e, float2 o, out float3 c, out float4 r) { float2 v = float2(u.x, -u.y) * e + o, gx = float2(dx.x, -dx.y) * e, gy = float2(dy.x, -dy.y) * e; c = t.SampleGrad(s, v, gx, gy).rgb * 4; r = tn.SampleGrad(s, v, gx, gy); r.xy = r.xy * 2 - 1; }
	/** a mesma foto em duas medidas: a grande quebra a repetição da pequena */
	void parede(Texture2D t, Texture2D tn, SamplerState s, float e, float grande, float2 o, out float3 c, out float4 r) { float3 c2; float4 r2; foto(t, tn, s, e, o, c, r); foto(t, tn, s, e * 0.231, o.yx + 0.37, c2, r2); c = lerp(c, c * c2, grande); r.xy = r.xy + r2.xy * 0.6; r.zw = lerp(r.zw, r2.zw, 0.3); }
	/** o concreto do Pirulito, inteiro ou em pedaços: lugar contado do pé dele. gasto: o ruído de quem chama */
	float3 pirulito(Texture2D t, Texture2D tn, SamplerState s, float3 p, float3 n, float escorre, float larga, inout float3 normal, out float aspero)
	{
		float3 c; float4 r; plano(p, n); parede(t, tn, s, 0.40, 0.7, float2(0.13, 0.41), c, r); normal = normalize(n + (tg * r.x + bt * r.y) * 1.15);
		c *= float3(0.345, 0.335, 0.315) * (0.62 + 0.42 * escorre + 0.28 * larga) * (0.45 + 0.55 * r.w) * lerp(0.62, 1, smoothstep(0.0, 1.6, p.y)); aspero = saturate(0.35 + 0.65 * r.z); return c;
	}
	/** a luz amarela dos postes, que sobe pelas paredes, e o banho dourado dos refletores do Pirulito */
	float3 rua(float y) { return float3(1, 0.60, 0.30) * exp(-max(y - 2, 0) / 15.0); }
	float3 ouro(float3 c, float y, float3 n) { float k = saturate((y - 0.5) / 7.5); k = k * k * (3 - 2 * k); return c * float3(1, 0.70, 0.30) * (0.10 + 0.34 * k) * (0.45 + 0.55 * saturate(n.y * 0.7 + n.x * 0.4 + 0.45)); }
};
FConcreto Co;

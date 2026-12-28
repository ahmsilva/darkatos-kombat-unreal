// O tecido das capas do Dedos e do Soberano: fios grossos de linho (tPn, tPa) e, por cima, os amassados e o desbotado de um pano gasto (tPg). As imagens vêm de Ferramentas/arena/pano.py.
struct FTecido
{
	float2 rel; float fio, gasto, asp, oc;
	/** cm: o lugar no pano, em centímetros */
	void ler(Texture2D n, SamplerState ns, Texture2D a, SamplerState asa, Texture2D g, SamplerState gs, float2 cm)
	{
		float2 u = cm / 36.0; float3 r = n.Sample(ns, u).rgb, t = a.Sample(asa, u).rgb, v = g.Sample(gs, cm / 92.0).rgb;
		rel = (r.xy * 2 - 1) * 1.1 + (v.xy * 2 - 1) * 1.3; fio = t.b; gasto = v.b; oc = lerp(1.0, t.r, 0.7); asp = clamp(0.8 + (t.g - 0.66) * 0.5 + (gasto - 0.5) * 0.12, 0.68, 0.96);
	}
	/** quanto o fio e o uso clareiam ou escurecem a cor do pano; em volta de 1 */
	float tom() { return lerp(0.62, 1.38, fio) * lerp(0.55, 1.5, gasto); }
	/** o azul-noite da capa do Dedos, com os fios gastos mais claros e sem cor */
	float3 noite() { return lerp(float3(0.026, 0.028, 0.044) * tom(), float3(0.085, 0.086, 0.096), smoothstep(0.52, 0.95, gasto * 0.65 + fio * 0.35) * 0.4); }
};
FTecido Tecido;

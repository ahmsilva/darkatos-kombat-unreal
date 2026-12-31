// Pinta o mapa de dano (dano.hlsl): lê o que já estava quebrado em tD e soma a cratera de agora (Buraco0..3, Racha, Queimado) e até oito marcas de pancada (Marca0..7 = lugar, raio e força; negativa, também queima). Só roda quando algo quebra
struct FTrinca
{
	/** x = metros até a fenda, em células de tamanho 1 | y = de quanto este bloco saiu do lugar e tombou, de -1 a 1 */
	float2 acha(float2 p)
	{
		FRuina R; float2 i = floor(p), f = frac(p), m = 0, r = 0; float d = 9, b = 9; int x, y;
		for (y = -1; y <= 1; y++) for (x = -1; x <= 1; x++) { float2 o = float2(x, y), v = o + R.h2(i + o) * 0.86 + 0.07 - f; float l = dot(v, v); if (l < d) { d = l; m = o; r = v; } }
		for (y = -1; y <= 1; y++) for (x = -1; x <= 1; x++) { float2 o = m + float2(x, y), v = o + R.h2(i + o) * 0.86 + 0.07 - f, k = v - r; if (dot(k, k) > 1e-4) b = min(b, dot(0.5 * (v + r), normalize(k))); }
		float2 q = R.h2(i + m + 17.3), w = R.h2(i + m + 41.9) - 0.5; return float2(max(b, 0), clamp((q.x - 0.55) * 1.1 + dot(r, w) * 1.5, -1, 1));
	}
	/** e = metros até a fenda, larg = metade da largura dela: passa de 0,65, onde a terra cede, bem na beira */
	float corta(float e, float larg) { return saturate(1 - 0.35 * e / max(larg, 0.045)) * saturate(larg / 0.045); }
};
FTrinca TR;
float2 p = (UV - 0.5) * 2 * DanoOnde.z + DanoOnde.xy; float3 d = tD.SampleLevel(tDSampler, UV, 0).rgb;
if (Racha > 0.05 || Queimado > 0.01)
{
	float4 l = RU.longe(p, Buraco0); float x = max(0, l.z - RU.beira(l, Buraco0, Buraco1, Buraco3).x * 0.9), alcance = max(Racha, 0.01), onde = RU.fb(float3(p * 0.21, Buraco1.w)), f = RU.racho(l, x, alcance, onde, Buraco1.w);
	if (f > 0) // três tamanhos de fenda: as finas só perto, as grandes vão até o fim. A largura muda pelo caminho
	{
		float2 torto = (float2(RU.n3(float3(p * 0.7, 1)), RU.n3(float3(p * 0.7, 9))) - 0.5) * 0.7 + (float2(RU.n3(float3(p * 3.1, 4)), RU.n3(float3(p * 3.1, 13))) - 0.5) * 0.16; float gordo = 0.35 + 1.3 * RU.n3(float3(p * 0.55, Buraco1.w + 2));
		float2 a = TR.acha((p + torto) * 0.8 + Buraco1.w), b = TR.acha((p + torto * 1.6) * 0.28 + Buraco1.w * 0.37 + 5), c = TR.acha((p + torto * 3) * 0.085 + Buraco1.w * 0.21 + 9);
		float racha = max(TR.corta(a.x / 0.8, 0.07 * gordo * RU.sv(0.40, 1, f)), max(TR.corta(b.x / 0.28, 0.16 * gordo * RU.sv(0.10, 0.8, f)), TR.corta(c.x / 0.085, 0.34 * gordo * RU.sv(0, 0.7, f))));
		float campo = RU.sv(0, 0.18, f); d.b = lerp(d.b, 0.5 + 0.5 * clamp(a.y * 0.35 * RU.sv(0.35, 0.9, f) + b.y * 0.75 * RU.sv(0.05, 0.7, f), -1, 1), campo); d.r = max(d.r, min(max(racha, 0.13 * campo), 0.9));
	}
	d.g = max(d.g, Queimado * (1 - RU.sv(0.3, 1, x / max(Buraco2.x - Buraco1.y, 0.5) + (onde - 0.5) * 0.9)));
}
float4 marcas[8] = { Marca0, Marca1, Marca2, Marca3, Marca4, Marca5, Marca6, Marca7 };
for (int i = 0; i < 8; i++)
{
	float2 v = p - marcas[i].xy; float raio = marcas[i].z, r = length(v) / max(raio, 0.01); if (raio < 0.05 || r > 1.9) continue;
	// cada pancada tem a sua forma, tirada do lugar exato em que pegou: oval, lóbulos, de quatro a nove raios de comprimentos diferentes e fundo torto
	float s = frac(marcas[i].x * 7.37 + marcas[i].y * 5.73) * 40, n = RU.n3(float3(p * 1.7, s)) - 0.5, an = atan2(v.y, v.x), q = abs(marcas[i].w); float2 para = v / max(length(v), 1e-3);
	r /= clamp(1 + cos(2 * (an - s * 5.1)) * 0.24 * frac(s * 1.7) + (RU.n3(float3(para * 1.4, s + 21)) - 0.5) * 0.75, 0.6, 1.3); float bo = r + n * 0.5, raios = 4 + floor(frac(s * 0.913) * 5.99), volta = raios * 0.15915494;
	float cova = (1 - RU.sv(0.1, 0.8, bo)) * (0.55 + 0.9 * RU.n3(float3(p * 1.3 / max(raio, 0.5), s + 9))), beira = RU.sv(0.62, 0.85, bo) * (1 - RU.sv(0.85, 1.1, bo)), bloco = TR.acha(p * 1.35 + s).y;
	float giro = an * volta + (RU.n3(float3(p * 1.1, s + 5)) - 0.5) * 1.1 + s, vai = 0.55 + 0.95 * RU.h3(float3(fmod(floor(giro) + raios * 20, raios), floor(s * 9), 3)), raia = abs(frac(giro) - 0.5) / volta * length(v), miudo = TR.acha((p + n * 0.3) * 1.35 + s).x / 1.35;
	float racha = max(TR.corta(raia, 0.085 * q * (1 - RU.sv(0.35 * vai, vai, r)) * RU.sv(0.08, 0.3, r)), TR.corta(miudo, 0.06 * q * (1 - RU.sv(0.3, 0.75, bo))));
	float vale = 1 - RU.sv(0.9, 1.2, bo); d.b = lerp(d.b, saturate(0.5 - 0.42 * cova * q + 0.2 * beira * q + bloco * 0.12 * q), vale); d.r = max(d.r, min(max(racha, 0.32 * vale), 0.86)); if (marcas[i].w < 0) d.g = max(d.g, 0.85 * vale * (0.75 + n)); // força negativa: queimou
}
if (Abre > 0.5 && Buraco1.x > 0.01) // o buraco fica: a mesma borda de buraco.hlsl
{
	float2 pb = p - Buraco0.xy; float4 lb = RU.longe(p, Buraco0);
	if (lb.z < RU.beira(lb, Buraco0, Buraco1, Buraco3).y + (K.rn(pb * 0.9 + Buraco1.w + 40) - 0.5) * min(1.4, Buraco1.x)) d.r = 1;
}
return d;

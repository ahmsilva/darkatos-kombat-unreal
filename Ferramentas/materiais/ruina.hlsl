// O chão que os especiais abrem: contas comuns à cratera, às placas e às rachaduras. Metros; x e y no plano do chão, z para cima. Quem preenche é DKRuina.cpp
// Buraco0 = as duas pontas do corte (juntas: cratera; separadas: vala) | Buraco1 = raio da área de placas, raio do corte, fundura, sorteio
// Buraco2 = raio e força da queimada, quanto as placas da beira se levantam, altura das que flutuam | Buraco3 = para onde o poço entorta, raio do fundo, quanto do tamanho a vala já tem no começo
struct FRuina
{
	float sv(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
	float h3(float3 p) { p = frac(p * 0.1031); p += dot(p, p.zyx + 31.32); return frac((p.x + p.y) * p.z); }
	float2 h2(float2 p) { float3 q = frac(p.xyx * float3(0.1031, 0.1030, 0.0973)); q += dot(q, q.yzx + 33.33); return frac((q.xx + q.yz) * q.zy); }
	float n3(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1); return lerp(lerp(lerp(h3(i), h3(i + e.yxx), f.x), lerp(h3(i + e.xyx), h3(i + e.yyx), f.x), f.y), lerp(lerp(h3(i + e.xxy), h3(i + e.yxy), f.x), lerp(h3(i + e.xyy), h3(i + e.yyy), f.x), f.y), f.z); }
	float fb(float3 p) { return n3(p) * 0.57 + n3(p * 2.2 + 7) * 0.29 + n3(p * 4.7 + 3) * 0.14; }
	float3 gira(float3 v, float3 k, float a) { return v * cos(a) + cross(k, v) * sin(a) + k * dot(k, v) * (1 - cos(a)); }
	/** do eixo do corte até p: xy = para que lado, z = metros, w = onde no eixo, de 0 a 1 */
	float4 longe(float2 p, float4 e) { float2 d = e.zw - e.xy, v = p - e.xy; float u = saturate(dot(v, d) / max(dot(d, d), 1e-4)); v -= d * u; float l = length(v); return float4(l > 1e-3 ? v / l : float2(1, 0), l, u); }
	/** a boca sorteada: quanto o raio muda para cada lado (fora) neste ponto do corte (base). Um oval, lóbulos largos e dentes, tirados do sorteio s: nenhum buraco sai igual a outro. As regras fazem a mesma conta em Crateras.cpp (Ruina::forma) */
	float forma(float2 base, float2 fora, float s)
	{
		float g = s * 7.3, o = dot(fora, float2(cos(g), sin(g)));
		return clamp(1 + (o * o - 0.5) * 0.42 * frac(s * 3.17) + (n3(float3(base * 0.11 + fora * 1.15, s)) - 0.5) * 0.62 + (n3(float3(base * 0.5 + fora * 3.2, s + 11)) - 0.5) * 0.24, 0.68, 1.25);
	}
	/** o jeito da parede de cada lado: 1 = rampa reta, 2,5 = fundo largo com a beira a pique (Ruina::ladeira) */
	float ladeira(float2 base, float2 fora, float s) { return 1 + 1.5 * n3(float3(base * 0.09 + fora * 0.9, s + 23)); }
	/** x = raio do corte, y = até onde o chão se abre. A vala começa rasa e estreita, e engrossa; a cratera (Buraco3.w = 1) é igual inteira. Nas maiores que a roda de placas, o chão se abre seguindo a boca */
	float2 beira(float u, float2 base, float2 fora, float4 b, float4 c)
	{
		float m = b.y * lerp(lerp(c.w, 1, 0.3), 1, sv(0, 0.35, u)), larga = sv(15, 17, b.x), R = min(m * forma(base, fora, b.w), max(m, b.x - 1 + 99 * larga));
		return float2(R, b.x + (R - m) * larga);
	}
	/** o mesmo, para o que longe devolveu */
	float2 beira(float4 d, float4 e, float4 b, float4 c) { return beira(d.w, lerp(e.xy, e.zw, d.w), d.xy, b, c); }
	float fundura(float u, float4 b, float4 c) { return max(0.5, b.z * lerp(c.w, 1, sv(0, 0.45, u))); }
	/** a parede: s vai do meio do fundo (0) ao patamar por baixo das placas (1), u diz onde no corte, dir para que lado dele */
	float3 poco(float s, float u, float2 dir, float4 e, float4 b, float4 c)
	{
		float2 d = e.zw - e.xy; float comp = length(d); d = comp > 0.01 ? d / comp : float2(1, 0);
		float2 fora = d * dir.x + float2(-d.y, d.x) * dir.y, base = lerp(e.xy, e.zw, u), boca = beira(u, base, fora, b, c); float R = boca.x, F = fundura(u, b, c), r0 = min(c.z, R * 0.8), r, z;
		if (s < 0.2) { r = r0 * s * 5; z = -F; }
		else if (s < 0.8) { float w = (s - 0.2) / 0.6; r = lerp(r0, R, pow(w, ladeira(base, fora, b.w))); z = lerp(-F, -0.5, w); }
		else { r = lerp(R, boca.y + 2.5, (s - 0.8) * 5); z = -0.5; }
		float3 q = float3(base + fora * r, z); float parede = sv(0.2, 0.32, s) * (1 - sv(0.76, 0.88, s)), a = fb(q * float3(0.5, 0.5, 0.7) + b.w) - 0.5, m = n3(q * 1.9 + b.w) - 0.5, degrau = abs(frac(z * 0.8 + a * 1.6) - 0.5) * 2 - 0.5;
		float solta = min(1, R * 0.35); r += parede * solta * (a * 2.4 + m * 0.6 + degrau * (0.15 + 0.7 * frac(b.w * 5.71)));
		z += (1 - parede) * (s < 0.5 ? m * 0.2 + a * 0.9 * sv(0.03, 0.16, s) * min(1, F * 0.3) : (a * 0.5 + m * 0.3)); // o fundo é revolto, menos bem no meio, onde alguém pode estar caído
		if (s > 0.7) z = min(z, -0.3); // o patamar nunca passa das placas
		base += c.xy * saturate((-z - 0.5) / max(F - 0.5, 0.01));
		return float3(base + fora * max(r, 0), z);
	}
	/** cada placa é um corpo rígido: C = meio dela no chão, sorte = os dois sorteios dela. Gira v (ponto) e n (direção) e devolve quanto ela anda */
	float3 placa(float2 C, float2 sorte, float4 e, float4 b, float4 s, float4 c, float t, inout float3 v, inout float3 n)
	{
		float4 d = longe(C, e); float x = d.z - beira(d, e, b, c).x, cai = saturate(-x / 1.5) * (1 - saturate(s.w)); cai *= cai; float3 tang = float3(-d.y, d.x, 0);
		float h = exp(-max(x, 0) / 2.3) * s.z * (0.55 + 0.9 * sorte.x) * (1 - sv(b.x - 3, b.x - 0.5, d.z)) * (1 - cai), ar = s.w * (1 - sv(b.x * 0.45, b.x - 0.5, d.z));
		float ang = min(h * 0.75 * (0.6 + 0.8 * sorte.y), 0.9) - cai * 1.8, ang2 = min(ar, 3) * (sorte.y - 0.5) * 0.55 + sin(t * 0.7 + sorte.y * 20) * 0.1 * saturate(ar); // a beira de dentro sobe; a que despenca vira para o buraco
		float3 k = normalize(float3(cos(sorte.x * 50), sin(sorte.x * 50), 0.3)); v = gira(gira(v, tang, ang), k, ang2); n = gira(gira(n, tang, ang), k, ang2);
		return float3(d.xy * (ar * 0.2 * sorte.y - cai * 1.1) + c.xy * cai, h * 0.85 + ar * (0.3 + 1.1 * sorte.x) + sin(t * (0.9 + sorte.y) + sorte.x * 40) * 0.15 * saturate(ar) - cai * (fundura(d.w, b, c) + 2.5) - 0.02);
	}
	/** distância até a fenda mais próxima de um chão partido em células de tamanho 1 */
	float fenda(float2 p)
	{
		float2 i = floor(p), f = frac(p), m = 0, r = 0; float d = 9, b = 9; int x, y;
		for (y = -1; y <= 1; y++) for (x = -1; x <= 1; x++) { float2 o = float2(x, y), v = o + h2(i + o) * 0.86 + 0.07 - f; float l = dot(v, v); if (l < d) { d = l; m = o; r = v; } }
		for (y = -1; y <= 1; y++) for (x = -1; x <= 1; x++) { float2 o = m + float2(x, y), v = o + h2(i + o) * 0.86 + 0.07 - f, k = v - r; if (dot(k, k) > 1e-4) b = min(b, dot(0.5 * (v + r), normalize(k))); }
		return max(b, 0);
	}
	/** até onde as rachaduras vão, de 1 no corte a 0 no fim: x = metros para fora do corte, onde = a mancha de fb. Cada lado tem o seu alcance */
	float racho(float4 d, float x, float alcance, float onde, float s) { return 1 - x / alcance + ((onde - 0.5) * 0.5 + (n3(float3(d.xy * 1.9 + d.w * 3, s + 31)) - 0.5) * 0.8) * saturate(x * 0.3); }
	/** calor de 0 a 1: apagado, a cor, o miolo quente e, no fim, quase branco */
	float3 arde(float h, float3 cor, float3 quente) { float3 x = lerp(cor, quente, sv(0.35, 0.75, h)); x = lerp(x, lerp(quente, 1, 0.55), sv(0.78, 1, h)); return x * (exp2(h * 4.2) - 1) * 0.42; }
	/** eletricidade: pisca em saltos, cada lugar no seu tempo */
	float pisca(float t, float sorte) { float k = floor(t * 14 + sorte * 9); return 0.35 + 0.65 * h3(float3(k, sorte * 31, 5)) * step(0.35, h3(float3(k * 0.37, 2, sorte * 17))) + 0.25; }
};
FRuina RU;

// O planeta destruído: contas comuns ao chão, ao mar de lava, às montanhas, aos pedaços no ar e ao céu depois do Tengai Shinsei. Metros
struct FFim : FDK
{
	/** manchas em quatro tamanhos, de 0 a 1 */
	float fb(float2 p) { return rn(p) * 0.5 + rn(p * 2.03 + 7.1) * 0.26 + rn(p * 4.11 + 3.7) * 0.15 + rn(p * 8.3 + 1.3) * 0.09; }
	float2 h2(float2 p) { float3 a = frac(p.xyx * float3(0.1031, 0.1030, 0.0973)); a += dot(a, a.yzx + 33.33); return frac((a.xx + a.yz) * a.zy); }
	/** chão partido em placas: x = distância até a fenda, yz = para que lado ela fica, w = sorteio da placa */
	float4 placa(float2 p)
	{
		float2 i = floor(p), f = frac(p), m = float2(0.0, 0.0), r = m, lado = float2(1.0, 0.0); float d = 9.0, b = 9.0;
		for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { float2 o = float2(float(x), float(y)), v = o + h2(i + o) * 0.8 + 0.1 - f; float l = dot(v, v); if (l < d) { d = l; m = o; r = v; } }
		for (int s = -1; s <= 1; s++) for (int q = -1; q <= 1; q++) { float2 o = m + float2(float(q), float(s)), v = o + h2(i + o) * 0.8 + 0.1 - f, k = v - r; if (dot(k, k) > 0.0001) { float e = dot(0.5 * (v + r), normalize(k)); if (e < b) { b = e; lado = normalize(k); } } }
		return float4(max(b, 0.0), lado, h2(i + m + 17.0).x);
	}
	/** rocha derretida: de 0, vermelho quase apagado, a 1, amarelo. Nunca chega ao branco, senão perde a cor */
	float3 arde(float h) { h = saturate(h); float3 c = lerp(float3(0.30, 0.012, 0.001), float3(1.0, 0.13, 0.012), sv(0.0, 0.55, h)); c = lerp(c, float3(1.0, 0.42, 0.07), sv(0.5, 1.0, h)); return c * (h * h * 3.1 + h * 0.35); }
	/** plasma do núcleo: de laranja a quase branco, forte o bastante para estourar em clarão na câmera */
	float3 plasma(float h) { h = saturate(h); return lerp(float3(1.0, 0.30, 0.05), float3(1.0, 0.80, 0.46), sv(0.25, 1.0, h)) * (h * h * 6.5); }
	/** estrelas em volta: v = rumo, esc = quantas casas por lado do cubo */
	float3 estrelas(float3 v, float esc, float t)
	{
		float3 a = abs(v); float2 p; float face; if (a.x > a.y && a.x > a.z) { p = v.yz / a.x; face = 3.0; } else if (a.y > a.z) { p = v.xz / a.y; face = 7.0; } else { p = v.xy / a.z; face = 11.0; }
		p *= esc; float2 i = floor(p), s = h2(i + face * 17.0), o = frac(p) - 0.25 - 0.5 * s; float sorte = hh(i + face * 5.3 + 31.7), forca = pow(saturate((sorte - 0.5) * 2.0), 5.0), pisca = 0.8 + 0.2 * sin(t * (1.0 + 3.0 * s.x) + s.y * 40.0);
		return lerp(float3(1.0, 0.78, 0.58), float3(0.70, 0.84, 1.0), s.x) * (exp(-dot(o, o) * 9000.0 / (esc * lerp(0.55, 1.1, forca))) * (0.05 + 3.2 * forca) * step(0.45, sorte) * pisca);
	}
	/** a pele da lava: crostas escuras que boiam e se rasgam. p anda com a corrente; devolve o calor */
	float pele(float2 p, float t)
	{
		float2 v = p + (float2(rn(p * 0.7 + t * 0.05), rn(p * 0.7 + 9.0 - t * 0.04)) - 0.5) * 1.6; float a = fb(v * 0.9 + float2(t * 0.06, 0.0)), rasgo = 1.0 - abs(rn(v * 1.9 + a * 2.0) * 2.0 - 1.0);
		return saturate(0.30 + 0.75 * sv(0.42, 0.68, a) + 0.5 * pow(rasgo, 6.0));
	}
};
FFim FM;

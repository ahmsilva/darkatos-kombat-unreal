// tudo o que não é o asfalto na Praça Sete (Ferramentas/arena/praca.mjs). U0, U1.x = a cor de cada face; U1.y = o tipo, na lista do começo de praca.mjs; U2 = o lugar dentro da janela. As fotos trazem claro e escuro, relevo e aspereza numa imagem só. Ouro: o banho de luz do Pirulito
#define FT(t, e) t.SampleGrad(t##Sampler, u * (e), dx * (e), dy * (e))
float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy), cor = float3(U0, U1.x); float tipo = floor(U1.y + 0.01), qual = saturate((U1.y - tipo) / 0.9), longe = K.sv(60, 220, Fundo * 0.01);
bool deitado = abs(n.y) > 0.6; float3 tg = deitado ? float3(1, 0, 0) : normalize(float3(n.z, 0, -n.x)), bt = deitado ? float3(0, 0, 1) : float3(0, 1, 0); float2 u = float2(dot(p, tg), dot(p, bt)), dx = ddx(u), dy = ddy(u);
float mancha = K.rn(u * float2(0.23, 0.10)) * 0.45 + K.rn(u * float2(1.7, 0.16) + 4) * 0.35 + K.rn(u * 5.3) * 0.2; // fuligem que escorre
Brilho = 0; Aspereza = 0.86; Espelho = 0.3; Normal = n; float3 rua = float3(1, 0.60, 0.30) * exp(-max(p.y - 2, 0) / 15.0); // a luz amarela dos postes sobe pelas fachadas
if (tipo == 1 || tipo == 3) // janela: caixilho, vidro e, quando acesa, a sala lá dentro
{
	float2 q = U2, w = fwidth(q) + 1e-4; float2 b = min(q, 1 - q); float ferro = 1 - min(smoothstep(0.035, 0.035 + w.x, b.x), smoothstep(0.03, 0.03 + w.y, b.y)); ferro = max(ferro, 1 - smoothstep(0.016, 0.016 + w.x, abs(q.x - 0.5))); if (qual > 0.4) ferro = max(ferro, 1 - smoothstep(0.014, 0.014 + w.y, abs(q.y - 0.72)));
	float pano = step(frac(qual * 23.7), 0.6) * step(q.x < 0.5 ? q.x : 1 - q.x, frac(qual * 57.1) * 0.5), dobra = 0.7 + 0.3 * sin(q.x * 90 + qual * 40);
	if (tipo == 3)
	{
		float3 v = -Olhar.xzy; float3 d = float3(dot(v, tg) / 2.0 * (ddx(q.x) * dx.x + ddy(q.x) * dy.x < 0 ? -1 : 1), v.y / 1.7, max(0.02, -dot(v, n)) / 3.4), o = float3(q, 0), t3 = float3(((d.x > 0 ? 1.35 : -0.35) - o.x) / d.x, ((d.y > 0 ? 1.18 : -0.55) - o.y) / d.y, 1 / d.z); float s = min(t3.x, min(t3.y, t3.z)); float3 h = o + d * s; // a caixa da sala
		float3 tom = qual > 0.62 ? float3(0.78, 0.90, 1) : qual > 0.25 ? float3(1, 0.72, 0.42) : float3(1, 0.84, 0.62); float3 sala = s == t3.y ? (d.y > 0 ? 0.9 + 2.2 * (1 - K.sv(0.08, 0.16, abs(h.x - 0.5))) * step(abs(h.z - 0.5), 0.3) : 0.22) : s == t3.z ? 0.50 - 0.30 * step(h.y, 0.25 + 0.5 * K.hh(floor(h.xx * 3.1) + qual * 91)) : 0.42; sala *= 1 - 0.45 * h.z;
		Brilho = tom * lerp(sala, 0.42 * dobra, pano) * (0.32 + 0.75 * frac(qual * 7.31)) * (1 - ferro);
	}
	else Brilho = rua * 0.02 * pano * dobra * (1 - ferro);
	Aspereza = lerp(0.10 + 0.12 * mancha, 0.5, ferro); Espelho = 0.5; Normal = normalize(n + (tg * (K.rn(u * 0.9 + qual * 30) - 0.5) + bt * (K.rn(u * 0.8 + 9 + qual * 30) - 0.5)) * 0.05 * (1 - ferro)); // cada vidro um pouco torto
	Normal = Normal.xzy; return lerp(cor * 0.12, 0.16, ferro);
}
if (tipo == 2) { Brilho = cor * 2.2; Aspereza = 0.5; Normal = Normal.xzy; return cor * 0.3; }
if (tipo == 9) { float f = frac(u.y * 9.0), a = 1 - longe; Normal = normalize(n + bt * cos(f * 6.283) * 0.55 * a); Aspereza = 0.55; Espelho = 0.5; cor *= (0.55 + 0.5 * mancha) * (0.75 + 0.25 * sin(f * 6.283) * a); }
else if (tipo == 10) { Aspereza = 0.45; Espelho = 0.5; cor *= 0.7 + 0.5 * mancha; }
else
{
	float4 f = 0.5; float r = 0.8;
	[branch] if (tipo == 4) f = lerp(FT(tC, 0.27), FT(tC, 0.071), 0.4); else if (tipo == 5) f = FT(tP, 0.30); else if (tipo == 6) f = lerp(FT(tR, 0.33), FT(tR, 0.083), 0.35); else if (tipo == 7) { f = lerp(FT(tC, 0.37), FT(tC, 0.093), 0.4); cor *= 0.78 + 0.44 * lerp(K.rn(u * 70), 0.5, K.sv(8, 30, Fundo * 0.01)); } else if (tipo == 8) f = FT(tS, 0.36); else r = 0;
	float2 m = (f.gb * 2 - 1) * r; Normal = normalize(n + tg * m.x + bt * m.y); cor *= r > 0 ? 0.25 + 1.5 * f.r : 1; if (r > 0) Aspereza = saturate(0.25 + 0.75 * f.a);
	cor *= deitado ? 0.75 + 0.45 * mancha : 0.55 + 0.75 * mancha; if (!deitado) cor *= lerp(0.55, 1, K.sv(0, 0.9, p.y)); // o pé das paredes é mais sujo
}
Brilho = cor * rua * 0.20 * (0.35 + 0.65 * saturate(1 - abs(n.y)));
if (Ouro > 0) { Brilho += cor * float3(1, 0.70, 0.30) * Ouro * (0.10 + 0.34 * K.sv(0.5, 8, p.y)) * (0.45 + 0.55 * saturate(Normal.z * 0.7 + Normal.x * 0.4 + 0.45)); }
Normal = Normal.xzy; // na ordem do Unreal
#undef FT
return cor;

// tudo o que não é o asfalto na Praça Sete (Ferramentas/arena/praca.mjs). U0, U1.x = a cor de cada face; U1.y = o tipo, na lista do começo de praca.mjs; U2 = o lugar dentro da janela. As fotos trazem claro e escuro, relevo e aspereza numa imagem só. Ouro: o banho de luz do Pirulito
// Ferida0 a Ferida11 = os rombos que a luta abriu nos prédios (DKDestrocos.cpp): lugar em metros, raio em centímetros e, na parte quebrada, quanto ainda arde; Feridas = quantos valem. Apagao de 0 a 1 = as luzes falham
#define FT(t, e) t.SampleGrad(t##Sampler, u * (e), dx * (e), dy * (e))
float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy), cor = float3(U0, U1.x); float tipo = floor(U1.y + 0.01), qual = saturate((U1.y - tipo) / 0.9), longe = K.sv(60, 220, Fundo * 0.01);
bool deitado = abs(n.y) > 0.6; float3 tg = deitado ? float3(1, 0, 0) : normalize(float3(n.z, 0, -n.x)), bt = deitado ? float3(0, 0, 1) : float3(0, 1, 0); float2 u = float2(dot(p, tg), dot(p, bt)), dx = ddx(u), dy = ddy(u);
float mancha = K.rn(u * float2(0.23, 0.10)) * 0.45 + K.rn(u * float2(1.7, 0.16) + 4) * 0.35 + K.rn(u * 5.3) * 0.2; // fuligem que escorre
Brilho = 0; Aspereza = 0.86; Espelho = 0.3; Normal = n; float3 rua = float3(1, 0.60, 0.30) * exp(-max(p.y - 2, 0) / 15.0); // a luz amarela dos postes sobe pelas fachadas
float ferida = 9;
[branch] if (Feridas > 0.5)
{
	float4 fs[12] = { Ferida0, Ferida1, Ferida2, Ferida3, Ferida4, Ferida5, Ferida6, Ferida7, Ferida8, Ferida9, Ferida10, Ferida11 }, f = 0; int quantas = min(12, (int)(Feridas + 0.5)); float3 v = -Olhar.xzy;
	for (int i = 0; i < quantas; i++) { float3 d = p - fs[i].xyz; float raio = max(floor(fs[i].w) * 0.01, 0.05), dn = dot(d, n), s = length(d - n * dn) / raio + max(0, abs(dn) / raio - 0.8); if (s < ferida) { ferida = s; f = fs[i]; } } // o que está fora do plano da parede só conta perto
	if (ferida < 3.2)
	{
		#define QUEBRA(q) ((K.rn((q) * 1.9 + 3) - 0.5) * 0.46 + (K.rn((q) * 5.7) - 0.5) * 0.26 + (K.hh(floor((q) * float2(3.6, 7.5))) - 0.5) * 0.12)
		float raio = max(floor(f.w) * 0.01, 0.05), arde = frac(f.w); ferida += QUEBRA(u); float3 d = p - f.xyz, paraMeio = -normalize(d - n * dot(d, n) + 1e-4), vai = float3(0, 0, 0); float frente = -dot(v, n), grao = K.rn(u * 9) * 0.6 + K.rn(u * 23) * 0.4;
		if (ferida < 1.2)
		{
			Aspereza = 0.95; Espelho = 0.12; float3 brasa = float3(1, 0.20, 0.03) * arde * arde * 4 * K.sv(0.5, 0.85, grao + 0.25 * (1 - abs(ferida - 1) * 4));
			if (ferida < 1 && !deitado && frente > 0.03) // o rombo de verdade: a parede tem 34 cm de grossura, e pelo buraco se vê o andar de dentro
			{
				float t = 0.34 / max(frente, 0.2); float3 q3 = p + v * t, e = q3 - f.xyz; float2 u2 = float2(dot(q3, tg), dot(q3, bt)); float s2 = length(e - n * dot(e, n)) / raio + QUEBRA(u2);
				float3 q4 = p + v * t * 0.5; e = q4 - f.xyz; float2 u4 = float2(dot(q4, tg), dot(q4, bt)), g = abs(frac(u4 / 0.36) - 0.5) * 0.36, fio = max(0.010, abs(dx) + abs(dy)); float s4 = length(e - n * dot(e, n)) / raio + QUEBRA(u4) * 0.5; float2 dedo = float2(K.hh(floor(u4.xx / 0.36) + 3), K.hh(floor(u4.yy / 0.36) + 7)); // vergalhões que sobraram, cada um com um comprimento
				float ferro = max((1 - smoothstep(fio.x, fio.x * 1.8, g.x)) * step(0.50 + 0.45 * dedo.x, s4), (1 - smoothstep(fio.y, fio.y * 1.8, g.y)) * step(0.50 + 0.45 * dedo.y, s4));
				if (ferro > 0.5) { cor = float3(0.10, 0.055, 0.035); Normal = normalize(n + bt * 0.3); Brilho = cor * rua * 0.25 + brasa * 0.5; }
				else if (s2 >= 1) { float g2 = K.rn(u2 * 11) * 0.6 + K.rn(u2 * 27) * 0.4; cor = lerp(float3(0.34, 0.33, 0.31), float3(0.30, 0.12, 0.07), step(0.5, K.rn(u2 * float2(0.7, 2.1) + 9))) * (0.30 + 0.75 * g2); Normal = normalize(paraMeio + n * 0.45 + (g2 - 0.5) * tg); Brilho = cor * rua * 0.16 + brasa; } // a grossura quebrada da parede
				else
				{
					float laje = 3.2, ty = v.y > 0 ? (ceil(q3.y / laje) * laje - q3.y) / max(v.y, 1e-3) : (floor(q3.y / laje) * laje - q3.y) / min(v.y, -1e-3), tz = 4.6 / frente, tt = min(ty, tz); float3 h = q3 + v * tt; float fundo = tt * frente, sujo = K.rn(h.xz * 1.7) * 0.6 + K.rn(h.xz * 5.1 + h.y) * 0.4;
					cor = (tt == ty ? (v.y < 0 ? 0.17 : 0.10) : 0.13) * (0.45 + 0.9 * sujo) * exp(-fundo * 0.42); Normal = tt == ty ? float3(0, v.y < 0 ? 1 : -1, 0) : n; Brilho = cor * (rua * 0.35 + float3(1, 0.32, 0.07) * arde * (1.2 + 0.5 * K.rn(h.xz * 3))); // entulho no piso, teto e parede do fundo
				}
			}
			else // em volta, o reboco caiu e aparece o tijolo
			{
				float2 b = u / float2(0.21, 0.072); b.x += 0.5 * step(0.5, frac(floor(b.y) * 0.5)); float2 c = abs(frac(b) - 0.5); float junta = max(step(0.46, c.x), step(0.40, c.y)) * (1 - longe); cor = lerp(lerp(float3(0.34, 0.13, 0.075), float3(0.24, 0.085, 0.05), K.hh(floor(b))), 0.30, junta) * (0.55 + 0.6 * grao); Normal = normalize(n + paraMeio * 0.35 + tg * (grao - 0.5) * 0.7); Brilho = cor * rua * 0.18 + brasa;
			}
			Normal = Normal.xzy; return cor;
		}
		if (tipo != 1 && tipo != 3 && tipo != 2) // rachaduras que correm para longe, poeira branca e fuligem
		{
			float some = 1 - K.sv(1.2, 2.9, ferida), v2 = abs(K.rn(u * 1.7 + K.rn(u * 5) * 0.7) - 0.5), racha = (1 - smoothstep(0.004, 0.022, v2)) * some * (1 - longe); cor = lerp(cor, 0.42, some * 0.45 * mancha); cor *= (1 - 0.85 * racha) * lerp(1, 0.35 + 0.65 * K.sv(1.2, 2.2, ferida), saturate(arde * 1.5 + 0.2)); Normal = normalize(n + tg * (v2 < 0.03 ? 0.4 * some : 0));
		}
		#undef QUEBRA
	}
}
float viva = (1 - Apagao) * step(1 - K.sv(1.25, 2.8, ferida), K.hh(float2(qual * 313, 5)) + 0.001); // janela perto do rombo apaga
if (tipo == 1 || tipo == 3) // janela: caixilho, vidro e, quando acesa, a sala lá dentro
{
	float2 q = U2, w = fwidth(q) + 1e-4; float2 b = min(q, 1 - q); float ferro = 1 - min(smoothstep(0.035, 0.035 + w.x, b.x), smoothstep(0.03, 0.03 + w.y, b.y)); ferro = max(ferro, 1 - smoothstep(0.016, 0.016 + w.x, abs(q.x - 0.5))); if (qual > 0.4) ferro = max(ferro, 1 - smoothstep(0.014, 0.014 + w.y, abs(q.y - 0.72)));
	float pano = step(frac(qual * 23.7), 0.6) * step(q.x < 0.5 ? q.x : 1 - q.x, frac(qual * 57.1) * 0.5), dobra = 0.7 + 0.3 * sin(q.x * 90 + qual * 40);
	if (tipo == 3)
	{
		float3 v = -Olhar.xzy; float3 d = float3(dot(v, tg) / 2.0 * (ddx(q.x) * dx.x + ddy(q.x) * dy.x < 0 ? -1 : 1), v.y / 1.7, max(0.02, -dot(v, n)) / 3.4), o = float3(q, 0), t3 = float3(((d.x > 0 ? 1.35 : -0.35) - o.x) / d.x, ((d.y > 0 ? 1.18 : -0.55) - o.y) / d.y, 1 / d.z); float s = min(t3.x, min(t3.y, t3.z)); float3 h = o + d * s; // a caixa da sala
		float3 tom = qual > 0.62 ? float3(0.78, 0.90, 1) : qual > 0.25 ? float3(1, 0.72, 0.42) : float3(1, 0.84, 0.62); float3 sala = s == t3.y ? (d.y > 0 ? 0.9 + 2.2 * (1 - K.sv(0.08, 0.16, abs(h.x - 0.5))) * step(abs(h.z - 0.5), 0.3) : 0.22) : s == t3.z ? 0.50 - 0.30 * step(h.y, 0.25 + 0.5 * K.hh(floor(h.xx * 3.1) + qual * 91)) : 0.42; sala *= 1 - 0.45 * h.z;
		Brilho = tom * lerp(sala, 0.42 * dobra, pano) * (0.32 + 0.75 * frac(qual * 7.31)) * (1 - ferro) * viva;
	}
	else Brilho = rua * 0.02 * pano * dobra * (1 - ferro);
	Aspereza = lerp(0.10 + 0.12 * mancha, 0.5, ferro); Espelho = 0.5; Normal = normalize(n + (tg * (K.rn(u * 0.9 + qual * 30) - 0.5) + bt * (K.rn(u * 0.8 + 9 + qual * 30) - 0.5)) * 0.05 * (1 - ferro)); // cada vidro um pouco torto
	if (ferida < 2.4) { float2 q2 = U2 * float2(5, 7) + K.rn(U2 * 14 + qual * 9) * 0.8; float caco = K.hh(floor(q2) + floor(qual * 97)); if (caco > (ferida - 1.0) * 0.75) { Brilho = 0; Aspereza = 0.9; Espelho = 0.05; cor = 0.04; } else Aspereza = max(Aspereza, 0.35); } // o vidro caiu, sobram cacos no caixilho
	Normal = Normal.xzy; return lerp(cor * 0.12, 0.16, ferro);
}
if (tipo == 2) { Brilho = cor * 2.2 * viva; Aspereza = 0.5; Normal = Normal.xzy; return cor * 0.3; }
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

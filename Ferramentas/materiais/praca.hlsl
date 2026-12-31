// tudo o que não é o asfalto na Praça Sete (Ferramentas/arena/praca.mjs). U0, U1.x = a cor de cada face; U1.y = o tipo, na lista do começo de praca.mjs; U2 = o lugar dentro da janela. Local = lugar contado do pé da peça: assim a parede não escorrega quando o prédio desaba
// Ferida0 a Ferida11 = os rombos deste prédio (DKDestrocos.cpp): lugar em metros e, no quarto número, raio em centímetros com o calor na parte quebrada; negativo = só os vidros caíram. Feridas = quantos valem. Ruina de 0 a 1 = quanto falta para desabar. Apagao = as luzes falham. Semente = que prédio é. Ouro: o banho de luz do Pirulito
#define FT(t, e) t.SampleGrad(tCSampler, u * (e), dx * (e), dy * (e))
float3 p = Local.xzy * 0.01, n = normalize(Face.xzy), cor = float3(U0, U1.x); float tipo = floor(U1.y + 0.01), qual = saturate((U1.y - tipo) / 0.9), longe = K.sv(60, 220, Fundo * 0.01);
bool deitado = abs(n.y) > 0.6; Co.plano(p, n); float3 tg = Co.tg, bt = Co.bt; float2 u = Co.u, dx = Co.dx, dy = Co.dy, us = u + Semente * float2(37, 0);
float larga = K.rn(us * float2(0.23, 0.10)), escorre = K.rn(us * float2(1.7, 0.16) + 4), mancha = larga * 0.45 + escorre * 0.35 + K.rn(us * 5.3) * 0.2; // fuligem que escorre
Brilho = 0; Aspereza = 0.86; Espelho = 0.3; Normal = n; Verniz = 0; 
#ifndef ALTURA
#define ALTURA p.y // quebra.hlsl: a altura em que o pedaço está agora
#endif
float3 rua = Co.rua(ALTURA), v = -Olhar.xzy;
float ferida = 9, vidro = 9;
[branch] if (Feridas > 0.5)
{
	float4 fs[12] = { Ferida0, Ferida1, Ferida2, Ferida3, Ferida4, Ferida5, Ferida6, Ferida7, Ferida8, Ferida9, Ferida10, Ferida11 }, f = 0; int quantas = min(12, (int)(Feridas + 0.5));
	for (int i = 0; i < quantas; i++) { float3 d = p - fs[i].xyz; float raio = max(floor(abs(fs[i].w)) * 0.01, 0.05), dn = dot(d, n), s = length(d - n * dn) / raio + max(0, abs(dn) / raio - 0.8); if (fs[i].w < 0) vidro = min(vidro, s); else if (s < ferida) { ferida = s; f = fs[i]; } } // o que está fora do plano da parede só conta perto
	if (ferida < 3.2)
	{
		// cada rombo tem a sua forma, tirada do lugar em que pegou: FORMA diz quantas vezes o raio ele vai para cada lado, e QUEBRA morde a beira
		float2 sorte = f.xz * float2(1.7, 2.3) + f.y * 0.9;
		#define FORMA(lado) (0.68 + 0.66 * K.rn(float2(dot(lado, tg), dot(lado, bt)) / max(length(lado), 0.001) * 1.4 + sorte))
		#define QUEBRA(q) ((K.rn((q) * 1.9 + 3 + sorte) - 0.5) * 0.46 + (K.rn((q) * 5.7 + sorte) - 0.5) * 0.26 + (K.hh(floor((q) * float2(3.6, 7.5))) - 0.5) * 0.12)
		float raio = max(floor(f.w) * 0.01, 0.05), arde = frac(f.w); float3 d = p - f.xyz; ferida = ferida / FORMA(d) + QUEBRA(u); float3 paraMeio = -normalize(d - n * dot(d, n) + 1e-4); float frente = -dot(v, n), grao = K.rn(u * 9) * 0.6 + K.rn(u * 23) * 0.4;
		if (ferida < 1.2)
		{
			Aspereza = 0.95; Espelho = 0.12; float3 brasa = float3(1, 0.20, 0.03) * arde * arde * 4 * K.sv(0.5, 0.85, grao + 0.25 * (1 - abs(ferida - 1) * 4));
			if (ferida < 1 && !deitado && frente > 0.03) // o rombo de verdade: a parede tem 34 cm de grossura, e pelo buraco se vê o andar de dentro
			{
				float t = 0.34 / max(frente, 0.2); float3 q3 = p + v * t, e = q3 - f.xyz; float2 u2 = float2(dot(q3, tg), dot(q3, bt)); float s2 = length(e - n * dot(e, n)) / raio / FORMA(e) + QUEBRA(u2);
				float3 q4 = p + v * t * 0.5; e = q4 - f.xyz; float2 u4 = float2(dot(q4, tg), dot(q4, bt)), g = abs(frac(u4 / 0.36) - 0.5) * 0.36, fio = max(0.010, abs(dx) + abs(dy)); float s4 = length(e - n * dot(e, n)) / raio / FORMA(e) + QUEBRA(u4) * 0.5; float2 dedo = float2(K.hh(floor(u4.xx / 0.36) + 3), K.hh(floor(u4.yy / 0.36) + 7)); // vergalhões que sobraram, cada um com um comprimento
				float ferro = max((1 - smoothstep(fio.x, fio.x * 1.8, g.x)) * step(0.50 + 0.45 * dedo.x, s4), (1 - smoothstep(fio.y, fio.y * 1.8, g.y)) * step(0.50 + 0.45 * dedo.y, s4));
				if (ferro > 0.5) { cor = float3(0.10, 0.055, 0.035); Normal = normalize(n + bt * 0.3); Brilho = cor * rua * 0.25 + brasa * 0.5; }
				else if (s2 >= 1) { float3 c = tQ.SampleGrad(tCSampler, u2 * 1.1, dx * 1.1, dy * 1.1).rgb * 4; float4 r = tQn.SampleGrad(tCSampler, u2 * 1.1, dx * 1.1, dy * 1.1); cor = c * lerp(float3(0.36, 0.35, 0.33), float3(0.32, 0.13, 0.08), step(0.6, K.rn(u2 * float2(0.7, 2.1) + 9))) * (0.35 + 0.75 * r.w); Normal = normalize(paraMeio + n * 0.45 + (r.x - 0.5) * 2 * tg + (r.y - 0.5) * 2 * bt); Brilho = cor * rua * 0.16 + brasa; } // a grossura quebrada da parede
				else
				{
					float laje = 3.2, ty = v.y > 0 ? (ceil(q3.y / laje) * laje - q3.y) / max(v.y, 1e-3) : (floor(q3.y / laje) * laje - q3.y) / min(v.y, -1e-3), tz = 4.6 / frente, tt = min(ty, tz); float3 h = q3 + v * tt; float fundo = tt * frente; float2 uh = tt == ty ? h.xz : float2(dot(h, tg), -h.y); float3 c = tQ.SampleLevel(tCSampler, uh * 0.4, 2 + 3 * longe).rgb * 4;
					cor = (tt == ty ? (v.y < 0 ? 0.20 : 0.11) : 0.14) * c * (0.5 + 0.8 * K.rn(uh * 1.7)) * exp(-fundo * 0.42); Normal = tt == ty ? float3(0, v.y < 0 ? 1 : -1, 0) : n; Brilho = cor * (rua * 0.35 + float3(1, 0.32, 0.07) * arde * (1.2 + 0.5 * K.rn(h.xz * 3))); // entulho no piso, teto e parede do fundo
				}
			}
			else // em volta, o reboco caiu e aparece o tijolo
			{
				float3 c; float4 r; Co.foto(tT, tTn, tCSampler, 0.62, 0.2, c, r); cor = c * float3(0.29, 0.115, 0.068) * (0.35 + 0.65 * r.w) * (0.6 + 0.6 * grao); Normal = normalize(n + paraMeio * 0.3 + (tg * r.x + bt * r.y) * 1.3); Brilho = cor * rua * 0.18 + brasa;
			}
			Normal = Normal.xzy; return cor;
		}
		if (tipo != 1 && tipo != 3 && tipo != 2) // rachaduras que correm para longe, poeira branca e fuligem
		{
			float some = 1 - K.sv(1.2, 2.9, ferida), v2 = abs(K.rn(u * 1.7 + K.rn(u * 5) * 0.7) - 0.5), racha = (1 - smoothstep(0.004, 0.022, v2)) * some * (1 - longe); cor = lerp(cor, 0.42, some * 0.45 * mancha); cor *= (1 - 0.85 * racha) * lerp(1, 0.35 + 0.65 * K.sv(1.2, 2.2, ferida), saturate(arde * 1.5 + 0.2)); n = normalize(n + tg * (v2 < 0.03 ? 0.4 * some : 0));
		}
		#undef QUEBRA
		#undef FORMA
	}
}
float viva = (1 - Apagao) * step(1 - K.sv(1.25, 2.8, ferida), K.hh(float2(qual * 313, 5)) + 0.001) * step(Ruina * 1.15 - 0.1, K.hh(float2(qual * 177, 8))) * (vidro < 1 ? step(0.45, K.hh(float2(qual * 91, 3))) : 1); // janela perto do rombo apaga, e prédio condenado vai ficando no escuro
if (tipo == 1 || tipo == 3) // janela: caixilho, vidro e, quando acesa, a sala lá dentro
{
	float2 q = U2, w = fwidth(q) + 1e-4; float2 b = min(q, 1 - q); float ferro = 1 - min(smoothstep(0.035, 0.035 + w.x, b.x), smoothstep(0.03, 0.03 + w.y, b.y)); ferro = max(ferro, 1 - smoothstep(0.016, 0.016 + w.x, abs(q.x - 0.5))); if (qual > 0.4) ferro = max(ferro, 1 - smoothstep(0.014, 0.014 + w.y, abs(q.y - 0.72)));
	float pano = step(frac(qual * 23.7), 0.6) * step(q.x < 0.5 ? q.x : 1 - q.x, frac(qual * 57.1) * 0.5), dobra = 0.7 + 0.3 * sin(q.x * 90 + qual * 40);
	if (tipo == 3)
	{
		float3 d = float3(dot(v, tg) / 2.0 * (ddx(q.x) * dx.x + ddy(q.x) * dy.x < 0 ? -1 : 1), v.y / 1.7, max(0.02, -dot(v, n)) / 3.4), o = float3(q, 0), t3 = float3(((d.x > 0 ? 1.35 : -0.35) - o.x) / d.x, ((d.y > 0 ? 1.18 : -0.55) - o.y) / d.y, 1 / d.z); float s = min(t3.x, min(t3.y, t3.z)); float3 h = o + d * s; // a caixa da sala
		float3 tom = qual > 0.62 ? float3(0.78, 0.90, 1) : qual > 0.25 ? float3(1, 0.70, 0.38) : float3(1, 0.82, 0.58); float3 sala = s == t3.y ? (d.y > 0 ? 0.9 + 8 * (1 - K.sv(0.08, 0.16, abs(h.x - 0.5))) * step(abs(h.z - 0.5), 0.3) : 0.22) : s == t3.z ? 0.50 - 0.30 * step(h.y, 0.25 + 0.5 * K.hh(floor(h.xx * 3.1) + qual * 91)) : 0.42; sala *= 1 - 0.45 * h.z; // a calha de lâmpadas passa muito do branco: é ela que estoura em clarão
		Brilho = tom * lerp(sala, 0.42 * dobra, pano) * (0.40 + 0.95 * frac(qual * 7.31)) * (1 - ferro) * viva;
	}
	else Brilho = rua * 0.02 * pano * dobra * (1 - ferro);
	Normal = normalize(n + (tg * (K.rn(u * 0.9 + qual * 30) - 0.5) + bt * (K.rn(u * 0.8 + 9 + qual * 30) - 0.5)) * 0.05 * (1 - ferro)); // cada vidro um pouco torto
	float falta = max(ferida < 2.4 ? 1 - (ferida - 1.0) * 0.75 : 0, max(vidro < 1.15 ? step(vidro * vidro * 0.8, K.hh(float2(qual * 61, 2))) * 0.8 : 0, Ruina * 1.3 - 0.5)), po = K.rn(u * 3.1 + qual * 17) * 0.6 + K.rn(u * 11) * 0.4; float2 q2 = U2 * float2(5, 7) + K.rn(U2 * 14 + qual * 9) * 0.8; bool caiu = K.hh(floor(q2) + floor(qual * 97)) < falta;
	if (caiu) { Brilho *= 0.35; Aspereza = 0.9; Espelho = 0.05; cor = 0.04; } // o vidro caiu, sobram cacos no caixilho
	else
	{
		float3 r = reflect(v, Normal); float gira = atan2(r.z, r.x) * 11.5 + Semente * 60, sobe = r.y / max(length(r.xz), 0.05), fila = floor(gira), topo = 0.18 + 0.75 * K.hh(float2(fila, 4)); float2 jan = float2(gira * 9, sobe * 26), fj = fwidth(jan); float acesa = lerp(step(0.80, K.hh(floor(jan))) * step(abs(frac(jan.x) - 0.5), 0.3) * step(abs(frac(jan.y) - 0.5), 0.3), 0.07, saturate(max(fj.x, fj.y) * 0.8 - 0.2)); // a cidade em frente, espelhada no vidro
		float3 fora = sobe < topo && sobe > -0.3 ? float3(0.016, 0.015, 0.017) + float3(1, 0.68, 0.36) * acesa * 0.9 : lerp(float3(0.085, 0.055, 0.045), float3(0.012, 0.016, 0.030), saturate(sobe * 0.8)); if (r.y < -0.05) fora = float3(0.10, 0.062, 0.034) * exp(-p.y / 30);
		float quina = 1 - saturate(dot(-v, Normal)), espelha = 0.09 + 0.75 * quina * quina * quina * quina; Brilho = Brilho * (1 - espelha * 0.6) + fora * espelha * (1 - ferro) * (1 - 0.55 * po);
		Aspereza = lerp(0.07 + 0.16 * po, 0.5, ferro); Espelho = 0.5; Verniz = (1 - ferro) * (1 - 0.5 * po); if (falta > 0) Aspereza = max(Aspereza, 0.35);
	}
	Normal = Normal.xzy; return lerp(cor * 0.12, 0.16, ferro);
}
if (tipo == 2) { Brilho = cor * 4.4 * viva; Aspereza = 0.3; Espelho = 0.5; Verniz = 1; Normal = n.xzy; return cor * 0.3; } // letreiro, vitral e globo de luz: passam do branco e estouram em clarão
Normal = n; float frestas = 1;
if (tipo == 9) { float f = frac(u.y * 9.0), a = 1 - longe; Normal = normalize(n + bt * cos(f * 6.283) * 0.55 * a); Aspereza = 0.5; Espelho = 0.5; cor *= (0.55 + 0.5 * mancha) * (0.75 + 0.25 * sin(f * 6.283) * a); }
else if (tipo == 10) { Aspereza = 0.42; Espelho = 0.5; cor *= 0.7 + 0.5 * mancha; }
else if (tipo == 7 && Ouro > 0) { cor = Co.pirulito(tC, tCn, tCSampler, p, n, K.rn(float2((p.x + p.z) * 1.7, p.y * 0.16) + 4), K.rn(float2(p.x + p.z * 1.3, p.y) * 0.23), Normal, Aspereza); Brilho = cor * rua * 0.13 + Co.ouro(cor, p.y, Normal) * Ouro; Normal = Normal.xzy; return cor; } // a mesma conta de pirulito_quebrado.hlsl
else if (tipo == 8) { float4 f = FT(tS, 0.36); float2 m = f.gb * 2 - 1; Normal = normalize(n + (tg * m.x + bt * m.y) * 0.8); cor *= 0.25 + 1.5 * f.r; Aspereza = saturate(0.25 + 0.75 * f.a); }
else if (tipo >= 4)
{
	float3 c; float4 r; float2 o = float2(Semente * 7.3, Semente * 3.1); float forte = 1;
	[branch] if (tipo == 5) { Co.foto(tP, tPn, tCSampler, 0.52, 0, c, r); float2 cel = floor(float2(u.x * 0.52 * 40, u.y * 0.52 * 13)); c *= 0.82 + 0.36 * lerp(K.hh(cel + Semente * 91), 0.5, longe); Verniz = 0.85 * K.sv(0.45, 0.75, r.w) * (1 - 0.6 * mancha); forte = 1.3; r.z *= 0.75; } // pastilha: esmalte liso, rejunte fosco
	else if (tipo == 6) Co.parede(tR, tRn, tCSampler, 0.31, 0.75, o, c, r); else Co.parede(tC, tCn, tCSampler, 0.38, 0.75, o, c, r);
	if (tipo == 6) { float velho = K.sv(0.60, 0.66, K.rn(us * 0.55) * 0.62 + K.rn(us * 2.7) * 0.24 + K.rn(us * 9) * 0.14 + 0.08 * Semente); cor = lerp(cor, 0.30, velho * 0.8); c = lerp(lerp(float3(1, 1, 1), c, 0.72), c, velho); Normal = n; Aspereza = lerp(0.72, 0.95, velho) * saturate(0.3 + 0.8 * r.z); } // a tinta descasca e deixa ver o reboco
	else Aspereza = saturate(0.18 + 0.82 * r.z);
	frestas = r.w; Normal = normalize(n + (tg * r.x + bt * r.y) * forte); cor *= c * (0.4 + 0.6 * r.w); Espelho = 0.35;
	[branch] if (!deitado && p.y < 130) // o mapa alfa da sujeira: escorre da beirada de cada andar e sobe do chão
	{
		float andar = floor((p.y - 5) / 3.3), alto = frac((p.y - 5) / 3.3); float2 gx = dx * float2(0.11, 0.3), gy = dy * float2(0.11, 0.3);
		float cai = tM.SampleGrad(tCSampler, float2(u.x * 0.11 + K.hh(float2(andar, Semente * 50 + 1)), clamp(alto * 1.05 - 0.05, 0.02, 0.98)), gx, gy).r * step(5, p.y), pe = tM.SampleGrad(tCSampler, float2(u.x * 0.09 + Semente, clamp(1 - p.y / 2.6, 0.02, 0.98)), gx, gy).r * step(p.y, 2.6), topoSujo = saturate((cai * (0.5 + 0.9 * larga) * (0.45 + 0.75 * Semente) + pe * 0.9) * 1.25);
		cor *= 1 - 0.72 * topoSujo * float3(0.92, 0.96, 1); Aspereza = lerp(Aspereza, 0.95, topoSujo * 0.6); Verniz *= 1 - topoSujo;
	}
	float gasto = abs(K.rn(us * 0.62 + K.rn(us * 2.3) * 0.8) - 0.5), fenda = (1 - smoothstep(0.0015, 0.0075 + 0.03 * Ruina, gasto)) * K.sv(0.62 - 0.6 * Ruina, 0.74 - 0.55 * Ruina, K.rn(us * 0.19 + 11)) * (1 - longe); cor *= 1 - 0.8 * fenda; // rachaduras de velhice, que tomam o prédio inteiro quando a base cede
}
cor *= deitado ? 0.75 + 0.45 * mancha : 0.62 + 0.62 * mancha; if (!deitado) cor *= lerp(0.6, 1, K.sv(0, 0.9, p.y)); // o pé das paredes é mais sujo
Brilho = cor * rua * 0.20 * (0.35 + 0.65 * saturate(1 - abs(n.y))) * frestas;
Normal = Normal.xzy; // na ordem do Unreal
#undef FT
return cor;

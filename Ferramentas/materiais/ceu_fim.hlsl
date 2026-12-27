// o céu do planeta destruído: a atmosfera foi arrancada e só sobrou fumaça rasgada perto do horizonte. Por cima dela, o espaço: a galáxia, um pedaço enorme do planeta partido
// com o núcleo à mostra, plasma escorrendo dele, o anel de destroços e as colunas de plasma que ainda vazam daqui. v = para onde se olha, y para cima
float3 v = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy; float y = max(v.y, 0.0), az = atan2(v.z, v.x);
if (Medindo > 0.5) return lerp(float3(0.62, 0.26, 0.13), float3(0.17, 0.19, 0.32), K.sv(0.0, 0.55, v.y)); // a luz que o céu manda: brasa embaixo, o frio do espaço em cima
// o espaço
float faixa = dot(v, normalize(float3(0.46, 0.62, -0.63))), f2 = faixa * faixa, na = FM.fb(v.xz * 3.1 + v.y * 2.3 + 5.0), nb = FM.fb(v.zx * 7.3 - v.y * 5.0), leite = exp(-f2 * 24.0), veio = K.sv(0.42, 0.68, nb * 0.6 + na * 0.4) * exp(-f2 * 80.0);
float3 c = float3(0.004, 0.005, 0.012) + lerp(float3(0.09, 0.12, 0.26), float3(0.36, 0.25, 0.20), exp(-f2 * 110.0)) * leite * (0.25 + 1.0 * na) * (1.0 - 0.8 * veio);
c += lerp(float3(0.20, 0.035, 0.21), float3(0.03, 0.15, 0.21), nb) * K.sv(0.50, 0.82, FM.fb(v.xy * 2.2 + v.z * 1.7 + 20.0)) * 0.75;
c += FM.estrelas(v, 88.0, T) * (1.0 + leite) + FM.estrelas(v.zxy, 190.0, T) * (0.35 + 0.9 * leite);
float3 G = normalize(float3(-0.52, 0.58, 0.63)), GR = normalize(cross(float3(0.0, 1.0, 0.0), G)), GU = cross(G, GR); // a galáxia, um disco visto de lado
[branch] if (dot(v, G) > 0.55)
{
	float2 g = float2(dot(v, GR), dot(v, GU)) / (dot(v, G) * 0.60); g = float2(g.x * 0.88 + g.y * 0.47, g.y * 0.88 - g.x * 0.47); g.y *= 2.0; float g2 = dot(g, g);
	c += pow(tG.SampleLevel(tGSampler, g * 0.5 + 0.5, 1.0).rgb, float3(1.15, 1.15, 1.15)) * 2.0 * (1.0 - K.sv(0.7, 1.0, g2)) + float3(1.0, 0.76, 0.48) * (exp(-g2 * 70.0) * 1.5 + exp(-g2 * 12.0) * 0.10);
}
// o anel de destroços em volta do planeta
float3 B = normalize(float3(-0.30, 0.90, 0.32)), B1 = normalize(cross(B, float3(0.0, 0.0, 1.0))), B2 = cross(B, B1); float lat = dot(v, B) - 0.33, lon = atan2(dot(v, B2), dot(v, B1)) / 6.28318 + T * 0.0004;
[branch] if (abs(lat) < 0.22)
{
	c += float3(0.34, 0.135, 0.055) * exp(-lat * lat * 130.0) * (0.10 + 0.8 * nb) * 0.45;
	for (int a = 0; a < 2; a++)
	{
		float esc = a == 0 ? 120.0 : 310.0; float2 g = float2(lon * esc, lat * esc / 6.0), i = floor(g), s = FM.h2(float2(K.modu(i.x, esc), i.y) + 7.0 + float(a) * 31.0), o = frac(g) - 0.35 - 0.3 * s; float tem = K.hh(float2(K.modu(i.x, esc), i.y) + 3.3), raio = (0.05 + 0.24 * s.x * s.x) * step(1.0 - 0.62 * exp(-lat * lat * (a == 0 ? 170.0 : 90.0)), tem);
		float d = length(o * float2(1.0, 1.0 + 0.8 * s.y)) + (K.rn(g * 7.0) - 0.5) * 0.10, cobre = 1.0 - K.sv(raio * 0.82, raio + 0.012, d), luz = saturate(0.5 - dot(o, float2(0.55, 0.84)) / max(raio, 0.01) * 0.6);
		c = lerp(c, float3(0.030, 0.024, 0.024) * (0.5 + K.rn(g * 11.0)) + float3(0.95, 0.27, 0.07) * luz * luz * 0.55, cobre * step(0.001, raio));
	}
}
// o pedaço do planeta. s = lugar no disco dele, de -1 a 1; D = para onde olha o lado que falta
float3 P = normalize(float3(0.70, 0.37, -0.64)), PR = normalize(cross(float3(0.0, 1.0, 0.0), P)), PU = cross(P, PR), D = normalize(float3(-0.52, -0.26, 0.66)); float2 s = float2(dot(v, PR), dot(v, PU)) / 0.40, nuc = D.xy * 0.42; float r = length(s);
[branch] if (dot(v, P) > 0.0 && r < 3.2)
{
	float2 lado = normalize(D.xy); float rumo = dot(s / max(r, 0.001), lado);
	c += float3(1.0, 0.27, 0.06) * exp(-max(r - 1.0, 0.0) * 6.0) * 0.16 * (0.4 + 0.6 * saturate(rumo + 0.4));
	[branch] if (r < 1.0)
	{
		float z = sqrt(1.0 - r * r), quebra = (FM.fb(s * 2.7 + 3.0) - 0.5) * 0.62 + (K.rn(s * 15.0) - 0.5) * 0.08, corte = 0.34 + quebra; float3 n = float3(s, z), cor; float fora = dot(n, D) - corte, some = 1.0;
		if (fora < 0.0) // a casca: terra e mar queimados, e a crosta rachada cada vez mais acesa perto do rombo
		{
			float2 q = n.xy / (1.0 + n.z); float perto = exp(fora * 3.2), terra = FM.fb(q * 4.2 + 11.0); float4 A = FM.placa(q * 4.6 + (float2(K.rn(q * 9.0), K.rn(q * 9.0 + 5.0)) - 0.5) * 0.5), C = FM.placa(q * 13.0 + 30.0);
			float racha = max(1.0 - K.sv(0.0, 0.025 + 0.06 * perto, A.x), (1.0 - K.sv(0.0, 0.05, C.x)) * K.sv(0.25, 0.8, perto)); float3 luz = normalize(float3(0.45, 0.62, 0.55)); float claro = saturate(dot(normalize(n + float3(A.yz * 0.25 * (1.0 - K.sv(0.0, 0.12, A.x)), 0.0)), luz) * 1.15 - 0.05);
			cor = lerp(float3(0.020, 0.026, 0.038), float3(0.115, 0.078, 0.058), K.sv(0.44, 0.60, terra)) * (0.55 + 0.9 * K.rn(q * 21.0)); cor = lerp(cor, float3(0.24, 0.20, 0.19), K.sv(0.52, 0.74, FM.fb(q * 3.0 + float2(T * 0.004, 40.0))) * 0.6) * (claro * 1.5 + 0.035);
			cor += FM.arde(racha * (0.30 + 0.70 * perto)) * (0.35 + 1.0 * perto) + FM.plasma(racha * perto) * 0.35 + float3(0.85, 0.13, 0.02) * perto * perto * 0.28 + float3(0.35, 0.50, 0.85) * pow(1.0 - z, 4.0) * claro * 0.5; // um fio do ar que ainda resta na beira
		}
		else // dentro: crosta, manto que ferve e o núcleo
		{
			float zc = (corte - 0.05 - dot(s, D.xy)) / D.z; float3 x = float3(s, zc); some = zc > -z ? 1.0 : 0.0;
			float2 m = float2(atan2(x.y - D.y * corte, x.x - D.x * corte), length(x)); float ferve = FM.fb(x.xy * 5.5 + float2(T * 0.018, -T * 0.012)), fino = FM.fb(x.xy * 15.0 - float2(T * 0.03, T * 0.02)), ri = m.y + (ferve - 0.5) * 0.26 + (fino - 0.5) * 0.07;
			float nucleo = 1.0 - K.sv(0.44, 0.60, ri), manto = 1.0 - K.sv(0.86, 0.93, ri), veia = pow(1.0 - abs(ferve * 2.0 - 1.0), 7.0);
			cor = lerp(float3(0.035, 0.024, 0.020) * (0.4 + 1.2 * fino) + float3(0.7, 0.10, 0.015) * 0.20, FM.arde(0.94 - 0.62 * K.sv(0.50, 0.92, ri) - 0.55 * K.sv(0.50, 0.66, fino) * (1.0 - nucleo) + 0.35 * veia), manto);
			cor = lerp(cor, FM.plasma(0.70 + 0.30 * fino) + float3(1.0, 0.85, 0.62) * (0.8 + 2.6 * veia), nucleo);
		}
		c = lerp(c, cor, some * (1.0 - K.sv(0.985, 1.0, r)));
	}
	// lascas da crosta que voam do rombo, acesas do lado do núcleo
	float2 g = s * 6.5 - lado * T * 0.012, i = floor(g), h = FM.h2(i + 53.0), o = frac(g) - 0.35 - 0.3 * h; float solta = K.sv(0.86, 1.08, r) * (1.0 - K.sv(1.25, 2.3, r)) * K.sv(-0.05, 0.6, rumo), raio = 0.32 * h.x * step(1.0 - solta, K.hh(i + 9.0)), dl = length(o * float2(1.0 + 0.7 * h.y, 1.0)) + (K.rn(g * 6.0) - 0.5) * 0.16;
	float acesa = saturate(0.45 + dot(o, normalize(nuc - s + 0.001)) / max(raio, 0.01) * 0.7); c = lerp(c, float3(0.030, 0.022, 0.020) + FM.arde(0.75 * acesa) * acesa, (1.0 - K.sv(raio * 0.8, raio + 0.02, dl)) * step(0.02, raio));
	// o plasma que escorre do núcleo até o nosso horizonte
	float cai = nuc.y - s.y; if (cai > -0.12)
	{
		float qd = max(cai, 0.0), meio = nuc.x + 0.55 * lado.x * (1.0 - exp(-qd * 1.6)) + (K.rn(float2(qd * 3.0 - T * 0.30, 2.0)) - 0.5) * 0.20 * qd, larg = 0.045 + 0.055 * qd, e = (s.x - meio) / larg, corre = K.rn(float2(e * 1.3 + 4.0, qd * 6.0 - T * 0.9)) * 0.6 + K.rn(float2(e * 3.7, qd * 17.0 - T * 1.7)) * 0.4;
		float quente = exp(-e * e * 1.5) * (0.35 + 1.0 * corre) * K.sv(-0.12, 0.05, cai) * (1.0 - 0.45 * K.sv(0.3, 1.8, qd)); c += FM.plasma(quente) + float3(1.0, 0.22, 0.05) * exp(-abs(e) * 0.75) * 0.22 * K.sv(-0.12, 0.05, cai);
	}
	c += float3(1.0, 0.40, 0.12) * exp(-length(s - nuc) * 3.0) * 0.45; // o clarão do núcleo no pó em volta
}
// o que restou da atmosfera: fumaça rasgada, inteira no horizonte e aos farrapos em cima, acesa por baixo
float2 p = v.xz / (y + 0.16), dobra = float2(FM.fb(p * 0.8 + T * 0.010), FM.fb(p * 0.8 + 13.0 - T * 0.008)) - 0.5, e0 = p * 1.15 + dobra * 1.7 + float2(T * 0.012, T * 0.006); float baixo = 1.0 - K.sv(0.0, 0.42, y);
float nu = FM.fb(e0), fi = FM.fb(e0 * 3.3 + dobra * 2.0), cob = K.sv(0.50, 0.74, nu * 0.72 + fi * 0.30 + 0.33 * baixo - 0.07), acende = saturate((nu + fi * 0.35 - FM.fb(e0 + normalize(p + 0.001) * 0.20) - 0.17) * 3.6 + 0.34);
float3 fumo = lerp(float3(0.11, 0.050, 0.036), float3(0.014, 0.012, 0.016), cob) * (0.4 + 1.1 * fi) + float3(0.80, 0.18, 0.036) * acende * acende * (0.07 + 0.85 * baixo * baixo) + float3(0.95, 0.25, 0.07) * cob * (1.0 - cob) * (0.15 + 1.0 * baixo) * fi;
c = lerp(c, fumo, cob * 0.96); float hor = exp(-y * 12.0); c = lerp(c, float3(0.80, 0.185, 0.038) * (0.45 + 0.6 * FM.fb(float2(az * 3.0, y * 9.0 - T * 0.02))), hor * 0.70);
for (int i = 0; i < 5; i++) // colunas de erupção: sobem fervendo, abrem no alto e tombam com o vento
{
	float k = float(i), sobe = y * (1.0 + 0.3 * sin(k * 3.3)), dx = az - (k * 1.257 + 0.45 * sin(k * 7.7)); dx -= 6.28318 * floor(dx / 6.28318 + 0.5); dx -= sobe * sobe * 0.7; float larg = 0.030 + 0.020 * frac(k * 0.37) + sobe * 0.22 + 0.25 * K.sv(0.32, 0.62, sobe);
	[branch] if (abs(dx) < larg * 2.0 && sobe < 0.85)
	{
		float2 g = float2(dx * 13.0 + k * 9.0, sobe * 13.0 - T * 0.12); g += (float2(K.rn(g * 0.9), K.rn(g * 0.9 + 5.0)) - 0.5) * 0.7; float rolo = FM.fb(g) * 0.7 + FM.fb(g * 3.3) * 0.3, f = 1.0 - abs(dx) / larg + (rolo - 0.5) * 1.9;
		float massa = K.sv(0.0, 0.35, f) * (1.0 - K.sv(0.50, 0.85, sobe)), brasa = exp(-sobe * 6.0), lado = saturate(0.35 + (rolo - FM.fb(g + float2(0.0, -0.28)) * 0.7 - 0.15) * 4.0);
		c = lerp(c, float3(0.030, 0.022, 0.022) * (0.3 + 1.5 * rolo) + float3(0.75, 0.16, 0.032) * lado * (0.10 + 0.95 * brasa) + FM.plasma(brasa * K.sv(0.45, 0.8, rolo + 0.35 * f)) * 0.4, massa * 0.94);
	}
}
for (int w = 0; w < 3; w++) // o núcleo vaza: três colunas de plasma que rompem a fumaça e somem no espaço
{
	float k = float(w), dx = az - (0.95 + k * 2.15 + 0.3 * sin(k * 5.1)); dx -= 6.28318 * floor(dx / 6.28318 + 0.5); dx += (K.rn(float2(y * 5.0 - T * 0.5, k * 7.0)) - 0.5) * 0.10 * y;
	[branch] if (abs(dx) < 0.30)
	{
		float larg = 0.006 + 0.022 * exp(-y * 13.0) + 0.012 * y, e = dx * sqrt(saturate(1.0 - y * y)) / larg, corre = K.rn(float2(e * 0.9 + k * 9.0, y * 24.0 - T * 3.0)) * 0.6 + K.rn(float2(e * 2.3, y * 66.0 - T * 5.5)) * 0.4, sobe = (1.0 - K.sv(0.35 + 0.12 * k, 0.90, y)) * (0.86 + 0.14 * sin(T * 1.3 + k * 2.0));
		c += (FM.plasma(exp(-e * e * 1.2) * (0.45 + 0.85 * corre)) + float3(1.0, 0.25, 0.06) * (exp(-abs(e) * 0.55) * 0.26 + exp(-abs(e) * 0.16) * 0.06)) * sobe;
	}
}
for (int j = 0; j < 7; j++) // pedaços do planeta voltando em chamas
{
	float k = float(j), dura = 5.0 + 3.0 * frac(k * 0.71), t = T / dura + k * 0.37, vez = floor(t), u = frac(t), r1 = frac(sin(vez * 12.9 + k * 78.2) * 4375.5), r2 = frac(sin(vez * 39.3 + k * 11.1) * 2475.3);
	float2 o = float2(az, v.y) - float2(-3.14159 + 6.28318 * r1, 0.85); o.x -= 6.28318 * floor(o.x / 6.28318 + 0.5); float2 vai = normalize(float2(r2 - 0.5, -0.75)); float ao = dot(o, vai) - u * 1.25, de = abs(dot(o, float2(-vai.y, vai.x)));
	float cauda = ao < 0.0 ? exp(ao * 24.0) * 0.55 + exp(ao * 160.0) : exp(-ao * 300.0), fio = exp(-de * lerp(230.0, 620.0, saturate(-ao * 9.0))); // cabeça grossa, cauda que afina
	c += float3(1.0, 0.40, 0.11) * cauda * fio * 3.2 * K.sv(0.0, 0.08, u) * K.sv(0.0, 0.04, v.y);
}
return c;

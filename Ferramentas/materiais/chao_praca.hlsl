// o chão da Praça Sete: o asfalto, o círculo vermelho do Pirulito, as faixas de pedestre, as pistas e a calçada portuguesa. O que é cada parte sai da altura: 0 asfalto, 4 cm guia, 5 cm calçada, 6 cm ilha (praca.mjs). Tudo pintado aqui, para abrir junto com as crateras. Praca.xy = onde fica o Pirulito, Praca.z = dele até a linha de parada
// As fotos do asfalto (praca_asfalto.mjs): tA a brita, tP o piche do recape, tM a rua vista de cima, tC a trinca de couro de jacaré, tG a planta, com a distância até a guia. Todas usam o leitor de tA: só cabem 16
#define RF(f, o) tR.SampleGrad(tASampler, (q * (f) + (o)) * 0.03125, gx * (f) * 0.03125, gy * (f) * 0.03125).r
#define RL(x) (tR.SampleLevel(tASampler, (x) * 0.03125, 0).r - 0.5)
float2 q = WSDemote(Lugar).xy * 0.01 - Praca.xy, gx = ddx(q), gy = ddy(q); float d = length(q), alto = WSDemote(Lugar).z, perto = 1 - K.sv(25, 90, Fundo * 0.01), ponto = clamp(max(length(gx), length(gy)), 0.0005, 40);
float gd = RF(0.05, 3), md = RF(0.31, 0), largo = RF(0.013, 11), miudo = RF(1.7, 5), poca = 0, umido = 0; float3 cor; float2 g; float asp, fresta = 1; Espelho = 0.36;
float brejo = RF(0.11, 7) * 0.8 + md * 0.2, cheia = lerp(0.73, 0.47, Molhado); // onde a água para: quanto maior, mais fundo
if (alto > 1) // guia de concreto, calçada de pedra portuguesa e ilha
{
	float4 fs = tS.SampleGrad(tASampler, q * 0.36, gx * 0.36, gy * 0.36); float2 c = abs(q.x) < abs(q.y) ? q.yx : q; bool rua = abs(c.y) < 12.5 && abs(c.x) > 33; // rua: os quarteirões fechados
	float borda = max(0.05, ponto * 5), onda = K.sv(-borda, borda, sin((c.y + 0.42 * sin(c.x * 1.45)) * 3.4)); float2 malha = (0.5 - abs(frac(q / 4.2) - 0.5)) * 4.2;
	float escuro = rua ? onda * step(abs(c.y), 9.5) : max(As.risca(malha.x, 0.168, ponto), As.risca(malha.y, 0.168, ponto)); float3 pedra = lerp(float3(0.40, 0.385, 0.35), float3(0.060, 0.058, 0.056), escuro);
	bool guia = alto < 4.5, ilha = alto > 5.5; float grao = lerp(0.5, K.rn(q * 23) * 0.6 + K.rn(q * 61) * 0.4, perto);
	cor = guia ? float3(0.30, 0.29, 0.265) * (0.45 + 0.75 * md + 0.35 * (miudo - 0.5)) * (0.8 + 0.4 * grao) : ilha ? float3(0.24, 0.23, 0.21) * (0.25 + 1.5 * fs.r) : pedra * (0.25 + 1.5 * fs.r) * (0.72 + 0.5 * gd); cor *= 1 - 0.35 * K.sv(0.55, 0.8, md); // chiclete, fuligem e pisada
	g = guia ? 0 : float2(fs.g * 2 - 1, 1 - fs.b * 2) * 1.1 * perto; asp = guia ? 0.86 : 0.30 + 0.6 * fs.a; // o verde do relevo aponta para o alto da foto, que é o y menor
	umido = 0.6 * K.sv(cheia - 0.05, cheia + 0.03, brejo); poca = K.sv(cheia, cheia + 0.06, brejo);
}
else
{
	// o rumo da rua: as fotos acompanham a avenida mais perto; nas outras ruas, a malha do centro
	const float R2 = 0.70710678; float2 lado = float2(dot(q, float2(R2, R2)), dot(q, float2(R2, -R2))), ab = abs(lado); bool nela = min(ab.x, ab.y) < 27; float2 e = nela ? (ab.x < ab.y ? float2(R2, -R2) : float2(-R2, -R2)) : float2(1, 0), f = float2(-e.y, e.x);
	float2 r = float2(dot(q, e), dot(q, f)), rx = float2(dot(gx, e), dot(gx, f)), ry = float2(dot(gy, e), dot(gy, f));
	float3 cm; float4 nm; As.foto(tM, tMn, tASampler, r / 34, rx / 34, ry / 34, RF(0.021, 4) * 9 + (nela ? 0 : 3) + (ab.x < ab.y ? 0 : 5), clamp(0.07 / ponto, 1, 60), cm, nm); // a foto de drone, 34 m por volta: marcas de pneu, manchas e trincas de verdade. De perto a cor dela sai borrada: o grão é da brita
	float3 ca = 1; float4 na = float4(0, 0, 0.8, 0.5); float grao = 1 - K.sv(0.05, 0.12, ponto); // a brita: de longe a média dela é 1, e nem se lê
	[branch] if (grao > 0) { As.foto(tA, tAn, tASampler, q * 0.36, gx * 0.36, gy * 0.36, RF(0.27, 1) * 7, 1, ca, na); ca = lerp(1, ca, grao); na = lerp(float4(0, 0, 0.8, 0.5), na, grao); }
	float2 dg = abs(q.x) < 510 && abs(q.y) < 510 ? tG.SampleGrad(tASampler, q / 1024 + 0.5, gx / 1024, gy / 1024).rg * 12 : 12; float beira = min(dg.x, dg.y), altura = na.w - 0.5;

	// por onde os carros passam e o que se pinta: j = 0 Amazonas, 1 Afonso Pena
	float trilho = 0, oleo = 0, verm = As.risca(d - 9.95, 1.6, ponto), bran = 0, tampa = 9; float2 naTampa = 0;
	for (int j = 0; j < 2; j++)
	{
		float a = 0.7853982 + j * 1.5707963; float2 w = float2(cos(a), -sin(a)), wf = float2(-w.y, w.x); float u = dot(q, w), v = dot(q, wf), av = abs(v), au = abs(u), pu = max(abs(dot(gx, w)) + abs(dot(gy, w)), 0.001), pv = max(abs(dot(gx, wf)) + abs(dot(gy, wf)), 0.001);
		float faixa = As.risca(au - 44, 5, pu) * step(av, 27); verm = max(verm, faixa); bran = max(bran, As.risca(au - 44, 4, pu) * step(av, 27) * As.tracos(v / 1.7, 0.5, pv / 1.7)); // a travessia
		float x = saturate((au - 24) / 36), s = x * x * (3 - 2 * x), p0 = lerp(12.4, j ? 9.0 : 6.2, s), p1 = lerp(15.6, j ? 14.0 : 10.6, s), risca = step(17.5, au) * step(au, 470) * step(15, abs(au - 221)) * (1 - faixa); // as mesmas contas de daPista, em Regras/Carros.cpp; perto de 221 m fica o outro cruzamento
		float traco = As.tracos(u / 6.0 + 0.55, 0.55, pu / 6.0); bran = max(bran, As.risca(av - (p0 + p1) * 0.5, 0.075, pv) * traco * risca); if (j) bran = max(bran, As.risca(av - p1 - 2.4, 0.075, pv) * traco * risca * step(50, au)); bran = max(bran, As.risca(av - p0 + 2.0, 0.075, pv) * risca * step(50, au));
		bran = max(bran, As.risca(au - Praca.z - 0.5, 0.22, pu) * step(2.6, av) * step(av, 24));
		float nela2 = step(av, 19) * step(8, au), pista = av - (av < (p0 + p1) * 0.5 ? p0 : p1), roda = (abs(pista) - 0.95) / 0.42, meio = pista / 0.55; trilho = max(trilho, exp(-roda * roda) * nela2);
		oleo = max(oleo, exp(-meio * meio) * nela2 * K.sv(0.42, 0.72, tR.SampleLevel(tASampler, float2(u * 0.16, v * 0.9 + 7) * 0.03125, 0).r + 0.16 * K.sv(85, 52, au) * step(48, au))); // pinga mais onde se espera o sinal
		float2 b = float2(frac(u / 38.0) - 0.5, av - p0) * float2(38, 1); if (au > 55 && length(b) < tampa) { tampa = length(b); naTampa = b; }
	}

	// o que a prefeitura remendou: recapes compridos, buracos quadrados e a vala que corta a rua. E o que ela selou com piche
	float fora = step(27, max(ab.x, ab.y)), fino = 1 - K.sv(0.10, 0.30, ponto), torto = RL(r * 1.3 + 2) * 0.10 + RL(r * 5.1) * 0.03, piche = 0, remendo = 0, recape = 0;
	{ float2 c = r / float2(43, 3.7), n = floor(c), o = (frac(c) - 0.5) * float2(43, 3.7); float h = K.hh(n + 3.7); recape = fora * step(0.74, h) * As.caixa(o + torto, float2(9 + 12 * K.hh(n + 9.1), 1.78), ponto) * (0.55 + 0.45 * K.hh(n + 21.3)); }
	{ float2 c = r / float2(11, 4.1) + 0.37, n = floor(c), o = (frac(c) - 0.5) * float2(11, 4.1) + (float2(K.hh(n + 1.3), K.hh(n + 6.1)) - 0.5) * float2(5, 1), t = float2(0.7 + 1.6 * K.hh(n + 14.2), 0.45 + 0.75 * K.hh(n + 31.7)); if (fora * K.hh(n + 5.5) > 0.88) { remendo = As.caixa(o + torto, t, ponto); piche = remendo * (1 - As.caixa(o + torto, t - 0.045, ponto)); } }
	{ float n = floor(r.x / 61 + 0.5), h = K.hh(float2(n, nela ? 4 : 9)), x = r.x - n * 61 - (h - 0.5) * 26 + r.y * (h - 0.5) * 0.3 + torto, l = 0.45 + 0.3 * h, vala = h > 0.45 && (h > 0.85 || (r.y > 0) == (frac(h * 37) > 0.5)) ? As.risca(x, l, ponto) * (0.55 + 0.45 * frac(h * 91)) : 0; vala *= fora; piche = max(piche, vala * (1 - As.risca(x, l - 0.05, ponto))); remendo = max(remendo, vala); }
	[branch] if (fino > 0) // as trincas seladas: um cordão torto de piche ao longo da pista e outros de lado a lado
	{
		float s = floor(r.y / 6.5), v = (frac(r.y / 6.5) - 0.5) * 6.5 + RL(float2(r.x * 0.21, s * 7.3)) * 3.2 + RL(float2(r.x * 1.1, s * 3.1)) * 0.5 + torto; float cordao = As.risca(v, 0.035 + 0.05 * miudo, ponto) * K.sv(0.0, 0.05, RL(float2(r.x * 0.05, s * 5.7 + 3)));
		float n = floor(r.x / 15), h = K.hh(float2(n, 2.3)), u = (frac(r.x / 15) - 0.5) * 15 + (h - 0.5) * 9 + RL(float2(r.y * 0.33, n * 5.3)) * 3 + RL(float2(r.y * 1.3, n * 2.9 + 8)) * 0.5 + torto; cordao = max(cordao, As.risca(u, 0.03 + 0.05 * miudo, ponto) * K.sv(-0.02, 0.03, RL(float2(r.y * 0.11, n * 4.1 + 6)) + h * 0.12 - 0.05));
		float junta = min(d > 11.6 && max(ab.x, ab.y) < 40 ? abs(ab.x - ab.y) * R2 : 9, abs(min(ab.x, ab.y) - 27)); cordao = max(cordao, As.risca(junta + torto, 0.05, ponto)); // onde um asfalto encontra o outro
		piche = max(piche, cordao * fino * (1 - remendo));
	}

	// a trinca de couro de jacaré, onde o chão cansou: mais no trilho das rodas
	float cansado = K.sv(0.60, 0.68, RF(0.047, 17) + 0.07 * trilho + 0.05 * (md - 0.5)) * (1 - max(remendo, recape)), racha = saturate(nm.z * 1.2) * (1 - remendo) * (1 - 0.8 * recape); float2 gr = 0;
	[branch] if (cansado * grao > 0.01) { float4 nc = tC.SampleGrad(tASampler, r * 0.29, rx * 0.29, ry * 0.29); float corte = (1 - K.sv(0.18, 0.44, nc.b)) * cansado * grao; racha = max(racha, corte); gr = (nc.rg * 2 - 1) * cansado; fresta *= lerp(1, nc.a, cansado * grao); }

	// a cor: a brita em cima das manchas da rua
	float3 tom = lerp(float3(0.100, 0.096, 0.090), float3(0.083, 0.085, 0.090), K.sv(0.35, 0.65, gd)); cor = tom * (0.62 + 0.76 * largo) * (0.80 + 0.40 * gd) * (0.88 + 0.24 * md) * pow(max(cm, 0.02), 1.15) * lerp(1, ca, 0.85);
	g = float2(na.x, -na.y) * 1.1 + (e * nm.x - f * nm.y) * 0.9 + (e * gr.x - f * gr.y) * 0.9; asp = na.z; float cova = lerp(1, saturate(0.72 + altura * 1.4), grao);
	cor *= lerp(1, 0.80, trilho * (0.5 + 0.5 * miudo)); asp -= 0.20 * trilho; g *= 1 - 0.35 * trilho; // a roda alisa a pedra e deixa borracha
	cor *= lerp(1, 0.68, recape); asp -= 0.05 * recape;
	[branch] if (remendo > 0.01) // recape novo: piche liso, com uma pedrinha ou outra
	{
		float3 cp = tP.SampleGrad(tASampler, r * 0.41, rx * 0.41, ry * 0.41).rgb * 4; float4 np = tPn.SampleGrad(tASampler, r * 0.41, rx * 0.41, ry * 0.41); np.xy = np.xy * 2 - 1;
		cor = lerp(cor, float3(0.046, 0.045, 0.045) * cp * (0.75 + 0.5 * md) * (0.8 + 0.4 * largo), remendo); g = lerp(g, (e * np.x - f * np.y) * 1.1, remendo); asp = lerp(asp, np.z * 0.9, remendo);
	}
	// a tinta: gasta onde a roda passa, some no alto das pedras e racha com o asfalto
	float gasto = K.sv(0.33, 0.53, md * 0.40 + RF(0.9, 5) * 0.38 + miudo * 0.22 - altura * 0.70 * grao - 0.10 * trilho) * (1 - 0.92 * saturate(racha * 1.4)) * (1 - 0.9 * remendo); float3 pedrinha = lerp(1, ca, 0.45);
	cor = lerp(cor, float3(0.27, 0.036, 0.024) * (0.62 + 0.62 * md) * pedrinha * (0.55 + 0.45 * cm.g), verm * gasto * 0.93); cor = lerp(cor, float3(0.52, 0.51, 0.47) * (0.66 + 0.5 * md) * pedrinha * (0.55 + 0.45 * cm.g), bran * gasto * 0.93); float tinta = max(verm, bran) * gasto; asp = lerp(asp, 0.58 + 0.2 * miudo, tinta * 0.8); g *= 1 - 0.45 * tinta;
	// o que caiu em cima: óleo, piche, terra e água
	oleo *= 1 - 0.5 * remendo; cor *= lerp(1, 0.42, oleo); asp = lerp(asp, 0.40, oleo * 0.75);
	piche *= 0.75 + 0.5 * miudo; cor = lerp(cor, float3(0.020, 0.020, 0.021), saturate(piche)); asp = lerp(asp, 0.36, saturate(piche)); g *= 1 - 0.7 * saturate(piche);
	cor *= 1 - 0.78 * racha; fresta *= cova * (1 - 0.55 * racha); asp = lerp(asp, 0.95, racha * 0.6);
	float sarjeta = As.risca(dg.x, 0.42, max(ponto, 0.02)), terra = saturate(exp(-beira * 1.15) * (0.35 + 1.5 * md) + 0.35 * exp(-beira * 0.45) * K.sv(0.45, 0.7, miudo * 0.5 + md * 0.5)); // a sarjeta de cimento e o que o vento junta nela
	cor = lerp(cor, float3(0.200, 0.193, 0.176) * (0.5 + 0.8 * md) * lerp(1, ca, 0.5) * (0.6 + 0.4 * cm.g), sarjeta * 0.85); cor = lerp(cor, float3(0.082, 0.064, 0.046) * lerp(1, ca, 0.7), terra * 0.72); asp = lerp(asp, 0.93, terra * 0.7);
	if (tampa < 0.62) // bueiro: o anel de cimento e a tampa de ferro
	{
		float ferro = 1 - K.sv(0.42 - ponto, 0.42 + ponto, tampa), anel = 1 - K.sv(0.60 - ponto, 0.60 + ponto, tampa); float2 m = frac(naTampa * 9) - 0.5; float xadrez = lerp(0.5, step(0.0, m.x * m.y), fino), aro = K.sv(0.35, 0.37, tampa) * (1 - K.sv(0.385, 0.40, tampa));
		cor = lerp(cor, float3(0.155, 0.150, 0.138) * (0.5 + 0.8 * md) * lerp(1, ca, 0.6), anel); cor = lerp(cor, float3(0.052, 0.049, 0.046) * (0.65 + 0.7 * xadrez) * (1 - 0.6 * aro) * (0.7 + 0.6 * miudo), ferro); cor *= 1 - 0.7 * As.risca(tampa - 0.42, 0.012, max(ponto, 0.004)); g = lerp(g, sign(m) * 0.10 * fino, ferro); asp = lerp(asp, 0.40 + 0.25 * miudo, ferro); fresta *= 1 - 0.4 * aro * ferro;
	}
	brejo += (0.5 - nm.w) * 0.30 + 0.17 * exp(-beira * 1.8) - 0.03 * trilho; umido = K.sv(cheia - 0.10, cheia + 0.01, brejo); poca = K.sv(cheia, cheia + 0.035, brejo - altura * 0.10 * grao); // a água para nos afundados e na sarjeta, e contorna as pedras
}
#undef RL
#undef RF
float2 sopro = float2(K.rn(q * 5.5 + T * float2(1.7, 0.9)) - K.rn(q * 5.5 + 0.3 + T * float2(1.7, 0.9)), K.rn(q.yx * 6.5 - T * float2(1.1, 1.6)) - K.rn(q.yx * 6.5 + 0.3 - T * float2(1.1, 1.6))) * Molhado * 0.1 * perto;
umido = max(umido * (1 - 0.35 * Molhado), Molhado * 0.8); cor *= 1 - 0.42 * umido; cor *= 1 - 0.35 * poca; Espelho = lerp(Espelho, 0.42, poca);
Normal = normalize(float3(lerp(g, sopro, poca), 1)); Aspereza = clamp(lerp(lerp(asp, min(asp, 0.44), umido), 0.07, poca), 0.05, 1); Oclusao = lerp(fresta, 1, poca * 0.7);
float2 qq = q * 0.33; float3 fq = tQ.SampleGrad(tASampler, qq, gx * 0.33, gy * 0.33).rgb; // embaixo do asfalto: brita e terra
Dano.pinta(cor, Normal, Aspereza, Espelho, Oclusao, lerp(fq * 0.42, float3(0.16, 0.115, 0.08), 0.45) * (0.7 + 0.6 * md), tD, tDSampler, WSDemote(Lugar).xy * 0.01, DanoOnde);
return cor;

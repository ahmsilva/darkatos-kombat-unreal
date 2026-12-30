// o asfalto da Praça Sete: remendos, rachaduras, o círculo vermelho do Pirulito, as faixas vermelhas de pedestre, as pistas e a calçada portuguesa. O que é cada parte sai da altura: 0 asfalto, 4 cm guia, 5 cm calçada, 6 cm ilha (praca.mjs). Tudo pintado aqui, para abrir junto com as crateras. Praca.xy = onde fica o Pirulito, Praca.z = dele até a linha de parada
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
float2 q = WSDemote(Lugar).xy * 0.01 - Praca.xy; float d = length(q), alto = WSDemote(Lugar).z, perto = 1 - K.sv(25, 90, Fundo * 0.01);
float gd = RF(q * 0.05 + 3), md = RF(q * 0.31), grao = K.rn(q * 23) * 0.6 + K.rn(q * 61) * 0.4; float4 fa = tA.Sample(tASampler, q * 0.31), fb = tA.Sample(tASampler, q.yx * 0.083 + 0.4), f4 = lerp(fa, fb, 0.35);
float2 rem = floor(q / float2(3.6, 11)), dr = abs(frac(q / float2(3.6, 11)) - 0.5); float remendo = 0.16 * step(0.90, K.hh(rem + 3.7)) * (1 - K.sv(0.44, 0.46, dr.x)) * step(dr.y, 0.2 + 0.25 * K.hh(rem + 9.1)); // recapes compridos, quase da mesma cor
float veia = abs(K.rn(q * 0.42 + RF(q * 0.5) * 2.2) - 0.5), racha = (1 - K.sv(0.004, 0.018, veia)) * K.sv(0.45, 0.7, gd) * perto;
float3 cor = float3(0.120, 0.114, 0.105) * (0.72 + 0.5 * gd) * (0.86 + 0.28 * md) * max(0.12, 0.5 + 3.2 * (f4.r - 0.5) + 0.5 * f4.r); cor *= lerp(1, 0.7, remendo); cor *= 1 - 0.5 * racha;
float gasto = K.sv(0.22, 0.52, md * 0.7 + RF(q * 0.9 + 5) * 0.45), verm = K.sv(8.35, 8.45, d) * (1 - K.sv(11.45, 11.55, d)), bran = 0;
for (int j = 0; j < 2; j++) // as duas avenidas: j = 0 Amazonas, 1 Afonso Pena
{
	float a = 0.7853982 + j * 1.5707963; float2 e = float2(cos(a), -sin(a)); float u = dot(q, e), v = dot(q, float2(-e.y, e.x)), av = abs(v), au = abs(u);
	float faixa = step(39, au) * step(au, 49) * step(av, 27); verm = max(verm, faixa); bran = max(bran, faixa * step(40, au) * step(au, 48) * step(frac(v / 1.7), 0.5)); // a travessia
	float x = saturate((au - 24) / 36), s = x * x * (3 - 2 * x), p0 = lerp(12.4, j ? 9.0 : 6.2, s), p1 = lerp(15.6, j ? 14.0 : 10.6, s), risca = step(17.5, au) * step(au, 240) * (1 - faixa); // as mesmas contas de daPista, em Regras/Carros.cpp
	float traco = step(0.45, frac(u / 6.0)); bran = max(bran, (1 - K.sv(0.055, 0.085, abs(av - (p0 + p1) * 0.5))) * traco * risca); if (j) bran = max(bran, (1 - K.sv(0.055, 0.085, abs(av - p1 - 2.4))) * traco * risca * step(50, au)); bran = max(bran, (1 - K.sv(0.055, 0.085, abs(av - p0 + 2.0))) * risca * step(50, au));
	bran = max(bran, step(abs(au - Praca.z - 0.5), 0.22) * step(2.6, av) * step(av, 24));
	float2 b = float2(frac(u / 19.0) - 0.5, av - p0) * float2(19, 1); float bu = length(b); if (bu < 0.42 && au > 55) { cor = 0.05 * (0.6 + 0.8 * step(0.5, frac(b.x * 9)) * step(0.5, frac(b.y * 9))) * (0.5 + 0.5 * step(bu, 0.38)); bran = 0; }
}
if (alto > 1) { verm = bran = 0; racha *= 0.3; }
float pneu = K.sv(0.52, 0.75, RF(q * float2(0.09, 0.02) + 2)) * 0.25; cor *= 1 - pneu;
cor = lerp(cor, float3(0.33, 0.045, 0.028) * (0.7 + 0.5 * md), verm * gasto * 0.92); cor = lerp(cor, float3(0.60, 0.59, 0.55) * (0.75 + 0.4 * md), bran * gasto * 0.9);
float2 g = (f4.gb * 2 - 1) * 0.9 * perto; float asp = 0.45 + 0.5 * f4.a;
if (alto > 1) // guia de concreto, calçada de pedra portuguesa e ilha
{
	float4 fs = tS.Sample(tSSampler, q * 0.36); float2 c = abs(q.x) < abs(q.y) ? q.yx : q; bool rua = abs(c.y) < 12.5 && abs(c.x) > 33; // rua: os quarteirões fechados
	float onda = K.sv(-0.05, 0.05, sin((c.y + 0.42 * sin(c.x * 1.45)) * 3.4)), escuro = rua ? onda * step(abs(c.y), 9.5) : K.sv(0.46, 0.47, max(abs(frac(q.x / 4.2) - 0.5), abs(frac(q.y / 4.2) - 0.5))); float3 pedra = lerp(float3(0.40, 0.385, 0.35), float3(0.060, 0.058, 0.056), escuro);
	bool guia = alto < 4.5, ilha = alto > 5.5; cor = guia ? float3(0.34, 0.33, 0.30) * (0.7 + 0.5 * md) * (0.8 + 0.4 * grao) : ilha ? float3(0.24, 0.23, 0.21) * (0.25 + 1.5 * fs.r) : pedra * (0.25 + 1.5 * fs.r) * (0.72 + 0.5 * gd); cor *= 1 - 0.35 * K.sv(0.55, 0.8, md); // chiclete, fuligem e pisada
	if (!guia) { g = (fs.gb * 2 - 1) * 1.1 * perto; asp = 0.30 + 0.6 * fs.a; }
}
float nivel = Molhado * 0.75 + 0.18, poca = K.sv(0.62 - nivel * 0.42, 0.72 - nivel * 0.36, RF(q * 0.11 + 7) * 0.8 + md * 0.2) * saturate(0.25 + Molhado * 2); // sempre sobra uma poça ou outra, que devolve a luz dos letreiros
float2 sopro = float2(K.rn(q * 5.5 + T * float2(1.7, 0.9)) - K.rn(q * 5.5 + 0.3 + T * float2(1.7, 0.9)), K.rn(q.yx * 6.5 - T * float2(1.1, 1.6)) - K.rn(q.yx * 6.5 + 0.3 - T * float2(1.1, 1.6))) * Molhado * 0.1 * perto;
Normal = normalize(float3(lerp(g, sopro, poca), 1)); Aspereza = lerp(lerp(asp - 0.1 * verm - 0.12 * bran * gasto, 0.42, Molhado), 0.07, poca); Espelho = lerp(0.30, 0.42, poca); Oclusao = 1 - 0.5 * racha;
#undef RF
cor *= (1 - 0.38 * Molhado) * (1 - 0.35 * poca); float4 fq = tQ.Sample(tQSampler, q * 0.33); // embaixo do asfalto: brita e terra
Dano.pinta(cor, Normal, Aspereza, Espelho, Oclusao, lerp(fq.rgb * 0.42, float3(0.16, 0.115, 0.08), 0.45) * (0.7 + 0.6 * md), tD, tDSampler, WSDemote(Lugar).xy * 0.01, DanoOnde);
return cor;

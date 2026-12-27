// O sol da cena final do Marcão, com fotos da sonda SDO. É o mesmo modelo da Terra (o que cada U guarda está em Ferramentas/cenas/terra.mjs): inteiro, furado pelo raio, rachando e virando rocha.
// alvo = de que lado o raio entra; desde = segundos depois da batida; apaga = 0 aceso, 1 apagado
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / (5500 * tam), S = float3(U2, U3.x), n = normalize(Face.xzy), c = 0; float dentro = floor(U4.x), sP = U1.y, sS = U3.y, bateu = step(0.0005, desde), rS = max(length(S), 0.01);
// 1. onde este pedaço está: os que ficam no caminho do raio são arrancados, os da beira do túnel dobram para fora, e com o tempo mais alguns se soltam
float3 dS = S / rS, az = float3(frac(sS * 17.3), frac(sS * 41.7), frac(sS * 73.1)) - 0.5; float eixo = dot(S, alvo), lado = eixo < 0 ? -1 : 1; float3 fora = S - alvo * eixo; float perto = length(fora), RF = 0.31 + 0.1 * az.x, ang = acos(clamp(abs(dot(dS, alvo)), 0, 1));
float sai = step(perto, RF) * step(0.3, rS) * bateu * (1 - step(0.0005, bico) * step(eixo, 0)), voa = sai * max(0, desde - 1.1 * pow(saturate(perto / RF), 1.6) - 0.15 * sS - (lado < 0 ? 0.3 : 0)), larga = 1 - exp(-voa * 1.1);
float chega = desde * 1.35 - acos(clamp(dot(dS, alvo), -1, 1)), foi = K.sv(0, 0.5, chega) * bateu, casca = step(0.86, rS), beira = exp(-max(0, ang - 0.3) / 0.09) * K.sv(0.1, 1.3, desde) * (1 - sai) * casca; // a rachadura anda pela superfície a partir do furo
float solta = casca * step(0.84, sS) * (1 - sai) * max(0, desde - 1.6 - 13 * frac(sS * 91.7)), gs = 1 - exp(-solta * 0.35);
float3 rumo = normalize(alvo * lado + fora / RF * 0.9 + az * 0.6 + float3(alvo.xy, 0) * lado * 0.9), vai = rumo * ((0.35 + 1.25 * pow(frac(sS * 57.1), 1.5) + (1 - rS) * 1.3) * larga + voa * 0.012) + dS * (foi * casca * (0.002 + 0.02 * sP) + beira * 0.05 + gs * (0.05 + 0.24 * frac(sS * 31.3)));
float3 k1 = normalize(az + 0.01), k2 = normalize(cross(alvo * lado, dS) + 1e-4); float g1 = larga * (0.6 + 4 * frac(sS * 7.3)) + voa * 0.1 + gs * 0.9 + solta * 0.03, g2 = beira * (0.25 + 0.5 * frac(sS * 23.9));
float resta = 1 - step(sS, 0.5) * K.sv(0.4, 3.4, voa); // o raio evapora parte dos pedaços: sem isso eles tapam o furo
float3 p = E.gira(E.gira((p0 - S) * resta, k1, g1), k2, g2) + S + vai; n = E.gira(E.gira(n, k1, g1), k2, g2);
float estica = bico * pow(saturate(dot(p, alvo) * 0.95), 3); p += alvo * estica * 1.15 - (p - alvo * dot(p, alvo)) * saturate(estica * 0.55); Vai = (p - p0).xzy * 5500 * tam; // no final do Raff a massa o puxa, e ele vira uma gota
#if !VERTEXSHADER
// 2. a superfície viva: o mapa escorre devagar por duas cópias que se revezam, então ela ferve sem nunca pular
float3 q = p0 / max(length(p0), 0.01), V = normalize((WSDemote(Olho) - WSDemote(Centro)).xzy / (5500 * tam) - p), w = pow(abs(p0 / max(length(p0), 0.01)), 4); if (dentro > 0.5) w = pow(abs(normalize(Face.xzy)), 4); w /= w.x + w.y + w.z;
float r = length(p0), NV = saturate(abs(dot(n, V))), rug = E.fb(q * 14), miudo = E.n3(q * 60 + float3(0, t * 0.5, 0)), bS = max(0, frac(U4.x) - 0.1) / 4, bP = max(0, U4.y), d = acos(clamp(dot(q, alvo), -1, 1));
float fase = frac(t * 0.13), outra = frac(fase + 0.5), qual = 1 - abs(2 * fase - 1); float3 corre = float3(E.n3(q * 9 + 5), E.n3(q * 9 + 31), E.n3(q * 9 + 67)) - 0.5;
float2 uv = E.mapa(q), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); // sem isso aparece um risco onde o mapa dá a volta
float3 m = lerp(tF.SampleGrad(tFSampler, E.mapa(normalize(q + corre * 0.03 * (outra - 0.5))), dx, dy).rgb, tF.SampleGrad(tFSampler, E.mapa(normalize(q + corre * 0.03 * (fase - 0.5))), dx, dy).rgb, qual); float mancha = 1 - K.sv(0.3, 0.82, m.b);
float gas = m.r + (miudo - 0.5) * 0.05 - mancha * 0.1;
// 3. o golpe: uma onda de choque corre pela superfície e a beira do túnel derrete
float onda = bateu * exp(-pow((d - desde * 1.75) / 0.07, 2)) * exp(-desde * 0.55), derrete = bateu * exp(-max(0, d - 0.26 - (rug - 0.5) * 0.2) / 0.1) * K.sv(0, 0.8, desde); gas += onda * 0.3;
// 4. a morte: cada ponto esfria na sua hora, os escuros antes dos claros, passando por laranja e vermelho até virar rocha. Pedaço arrancado esfria sozinho
float limiar = 0.12 + 0.7 * saturate(m.r * 1.5) + 0.16 * (rug - 0.5), ap = K.sv(limiar - 0.12, limiar + 0.3, apaga * 1.22); ap = max(ap, K.sv(0.2 + sS, 2.6 + 2.5 * sS, voa)); ap = max(ap, K.sv(0.3, 4, solta)); ap *= 1 - 0.75 * derrete * (1 - K.sv(5, 14, desde));
float3 ki = p0 * 2.4, L = E.sol(); float veio = E.rocha(tLe, tLeSampler, ki * 0.8, w).r * K.sv(0.42, 0.66, E.fb(p0 * 5 + 9)); float3 pedra = E.rocha(tL, tLSampler, ki, w) * (0.45 + 1.5 * E.rocha(tL, tLSampler, p0.zxy * 0.9, w).r);
float3 x = tLn.Sample(tLnSampler, ki.yz).xyz * 2 - 1, y = tLn.Sample(tLnSampler, ki.xz).xyz * 2 - 1, z = tLn.Sample(tLnSampler, ki.xy).xyz * 2 - 1, nr = normalize(n + (float3(0, x.xy) * w.x + float3(y.x, 0, y.y) * w.y + float3(z.xy, 0) * w.z) * 1.8);
pedra = lerp(dot(pedra, float3(0.3, 0.5, 0.2)).xxx, pedra, 0.45) * 0.8; float fria = exp(-max(0, desde - 6) * 0.06); // quanto do calor de dentro ainda resta depois que ele apaga
float3 brilhoSol = float3(1, 0.42, 0.12) * (1 - 0.94 * apaga) * 2.6 * saturate(dot(nr, -normalize(p)) + 0.25) * saturate(voa + solta * 0.4); // o que se soltou é iluminado pelo que ainda arde atrás
float3 luz = float3(0.62, 0.72, 1) * K.sv(-0.05, 1, dot(nr, L)) * 1.5 + 0.03 + float3(1, 0.3, 0.07) * pow(1 - NV, 3) * 0.35 + brilhoSol;
if (dentro < 0.5)
{
	float larg = foi * (0.0025 + 0.012 * K.sv(0, 6, desde)), a = bP * (0.35 + 1.3 * rug), b = bS * (0.4 + 1.2 * rug), fenda = max(1 - smoothstep(larg * 0.25, larg + 1e-4, a), (1 - smoothstep(0, larg * 0.5 + 1e-4, b)) * 0.85 * K.sv(0.36, 0.66, E.n3(q * 4.5 + 11))) * foi, vaza = exp(-a / (larg * 3 + 1e-3)) * foi;
	float k = 1 - ap; float3 viva = lerp(float3(0.5, 0.05, 0.004), float3(1.05, 0.25, 0.018), K.sv(0.02, 0.3, gas)); viva = lerp(viva, float3(1.7, 0.85, 0.14), K.sv(0.24, 0.52, gas)); viva = lerp(viva, float3(5, 3.6, 1.7), K.sv(0.48, 0.9, gas));
	viva = (viva * lerp(0.62, 1, pow(NV, 0.6)) + float3(1, 0.42, 0.09) * pow(1 - NV, 4) * 1.1 + float3(1, 0.62, 0.2) * pow(m.g, 2) * 1.3) * float3(k, k * k, k * k * k); // esfriando, perde primeiro o azul, depois o verde
	c = viva + pedra * luz * ap * ap * (0.55 + 1.1 * m.r / (m.r + 0.2)); float acesa = ap * (0.42 + 0.58 * fria); // na crosta fria a lava do fundo aparece pelos veios e pelas fendas
	c += E.calor(veio * 0.62 * acesa) * ap; c += E.calor(fenda * lerp(0.95, 0.72 * (0.5 + 0.5 * fria), ap) * (0.92 + 0.08 * sin(t * 3 + rug * 30))) + float3(1, 0.17, 0.025) * vaza * 0.45 * ap * fria;
	c += E.calor(derrete * (0.98 - 0.3 * K.sv(4, 12, desde)) * (0.72 + 0.4 * E.n3(q * 24 + float3(0, t * 0.3, 0)))) * (1 - sai * K.sv(0.3, 3, voa));
	c += E.calor((0.78 - bS * 9 - (1 - rug) * 0.25) * K.sv(0.05, 0.3, voa + solta) * exp(-(voa + solta) * 0.16)); // beira de cada pedaço solto em brasa
}
else // por dentro: camadas de rocha derretida, cada vez mais quentes para o centro
{
	float nuvem = E.fb(p0 * 7 + 3), fundo = saturate((0.99 - r) * 1.7), esfria = max(K.sv(0.6, 8, voa + solta * 0.7), K.sv(0.2, 1.2, apaga) * (0.62 - 0.4 * fundo)), camada = 0.75 + 0.5 * E.n3(float3(r * 42 + nuvem * 3, 1, 1));
	float h = (0.6 + 0.34 * fundo) * (1 - esfria) + (veio - 0.35) * 0.35 + (nuvem - 0.5) * 0.3 * camada; c = pedra * camada * luz * saturate(esfria * 1.4 + 0.12) * 0.9 + E.calor(min(h, 0.97)) + E.calor(veio * 0.62 * (0.45 + 0.55 * fria));
}
c = min(lerp(c, c.yxz * float3(0.4, 1, 1), verde), 9); // na cena do Raff o fogo fica verde
#endif
return c;

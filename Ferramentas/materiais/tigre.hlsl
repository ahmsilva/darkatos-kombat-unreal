// O corpo do Tigre de Brasa (ADKFogo::Tigre): pelo de labareda que corre da cabeça para a cauda, listras de carvão com brasa na beira, músculos em relevo, olhos, boca e dentes acesos. A malha e as máscaras são de Ferramentas/cenas/tigre.py
// U0 = mapa do corpo; U1.x = tipo (0 corpo, 1 olho, 2 língua). tM: R listra, G pelo claro, B vãos onde a luz não entra (1 = aberto), A carne (0,5) e dente (1). Rep = o ponto no tigre parado, em cm: a frente é +y e o alto, +z
struct FTigre
{
	float h(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return frac((p.x + p.y) * p.z); }
	float n(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3.0 - 2.0 * f); float2 e = float2(0.0, 1.0); return lerp(lerp(lerp(h(i), h(i + e.yxx), f.x), lerp(h(i + e.xyx), h(i + e.yyx), f.x), f.y), lerp(lerp(h(i + e.xxy), h(i + e.yxy), f.x), lerp(h(i + e.xyy), h(i + e.yyy), f.x), f.y), f.z); }
};
FTigre G; float tipo = floor(U1.x + 0.5), anda = t * 2.6; float3 q = Rep * 0.01;
float4 mapa = tM.Sample(tMSampler, U0); float risca = mapa.r, claro = mapa.g, aberto = mapa.b, carne = saturate(mapa.a * 2.0) * (1.0 - K.sv(0.55, 0.8, mapa.a)), dente = K.sv(0.6, 0.85, mapa.a); risca = saturate(risca); if (tipo > 0.5) { risca = 0.0; claro = 0.0; aberto = 1.0; carne = 0.0; dente = 0.0; }
// ele nasce e some como fogo: o corpo se abre em buracos de beirada acesa
float some = G.n(q * 9.0 + 3.0) * 0.6 + G.n(q * 21.0) * 0.4, brota = some - nasce * 1.15 + 0.08; Mascara = brota <= 0.0 ? 1.0 : 0.0;
// o relevo da pele, com os eixos tirados da própria superfície
float3 N0 = normalize(Face), V = normalize(Olhar), px = ddx(Lugar), py = ddy(Lugar), g2 = cross(py, N0), g1 = cross(N0, px); float2 ux = ddx(U0), uy = ddy(U0); float lado = dot(px, g2) < 0.0 ? -1.0 : 1.0;
float3 Tu = (g2 * ux.x + g1 * uy.x) * lado, Tv = (g2 * ux.y + g1 * uy.y) * lado; float cabe = rsqrt(max(1e-12, max(dot(Tu, Tu), dot(Tv, Tv))));
float3 rel = tR.Sample(tRSampler, U0).rgb * 2.0 - 1.0; rel.xy *= tipo < 0.5 ? 1.5 : 0.0; float3 N = normalize(N0 * max(0.25, rel.z) + Tu * cabe * rel.x - Tv * cabe * rel.y);
if (dot(N0, V) < 0.0) N = -N; float nv = saturate(dot(N, V));
// o pelo: fios de fogo que escorrem no rumo do vento da corrida; nas pernas, sobem
float perna = K.sv(0.52, 0.36, q.z) * K.sv(-0.60, -0.52, q.y); float3 ca = float3(q.x * 15.0, q.y * 2.6 + anda, q.z * 15.0), cb = float3(q.x * 16.0, q.y * 16.0, q.z * 3.4 - anda);
float torce = G.n(q * 7.0 + float3(0.0, anda * 0.5, 0.0)) * 1.6; float3 c0 = lerp(ca, cb, step(0.5, perna)) + torce; float n1 = G.n(c0), n2 = G.n(c0 * 2.3 + 11.0), n3 = G.n(c0 * float3(5.1, perna > 0.5 ? 5.1 : 2.6, perna > 0.5 ? 2.6 : 5.1) + 5.0);
float fio = n1 * 0.50 + n2 * 0.32 + n3 * 0.18, crista = 1.0 - abs(2.0 * n2 - 1.0), veia = 1.0 - abs(2.0 * n1 - 1.0); crista *= crista; veia *= veia * veia;
float3 cp = perna > 0.5 ? float3(q.x * 130.0, q.y * 130.0, q.z * 17.0 - anda * 1.5) : float3(q.x * 130.0, q.y * 17.0 + anda * 1.5, q.z * 130.0); cp += G.n(q * 24.0) * 2.2 + torce; float perto = tipo > 0.5 ? 0.0 : saturate(1.5 - 42.0 * length(fwidth(q))), pelo = lerp(0.5, G.n(cp) * 0.65 + G.n(cp * 2.1 + 3.0) * 0.35, perto); // os pelos, um a um; de longe se apagam, em vez de cintilar
// labaredas grandes que lambem o corpo por cima dos fios
float onda = G.n(float3(q.x * 4.0, q.y * 2.4 + anda * 0.8, q.z * 4.0 - anda * 0.35)), lambe = K.sv(0.48, 0.80, onda);
// a luz do próprio fogo: vem de cima e de trás, e deixa a barriga e os vãos dos músculos em brasa escura
float cima = saturate(N.z * 0.5 + 0.5), vao = 1.0 - aberto, forma = (0.16 + 0.84 * cima * cima) * lerp(0.18, 1.0, K.sv(0.30, 0.95, aberto)) * (0.40 + 0.60 * nv);
float calor = 0.13 + 0.30 * forma + 0.42 * (pelo - 0.5) + 0.72 * (fio - 0.47) * (0.45 + 0.55 * forma) + 0.16 * crista * forma + 0.38 * lambe * (0.35 + 0.65 * forma) + 0.13 * claro * forma;
// as listras: carvão, com a beirada em brasa e veios de fogo por dentro
float come = risca + ((fio - 0.5) * 0.9 + (pelo - 0.5) * 0.9) * K.sv(0.02, 0.25, risca) - 0.22 * lambe, fundo = K.sv(0.30, 0.72, come), beira = fundo * (1.0 - fundo) * 4.0; calor = lerp(calor, 0.015 + 0.34 * veia * (0.25 + 0.75 * lambe) + 0.07 * fio + 0.10 * (pelo - 0.4), fundo) + 0.13 * beira * (0.4 + fio);
calor = lerp(calor, 0.55 + 0.30 * fio, carne); // a garganta e as almofadas das patas são fornalha
float borda = pow(1.0 - nv, 2.5); calor += borda * (0.20 + 0.34 * fio) * (1.0 - 0.55 * fundo); // na silhueta a chama é mais funda, e brilha
if (tipo > 1.5) calor = 0.22 + 0.42 * forma + 0.20 * fio; calor = saturate(calor);
float3 carvao = lerp(float3(0.020, 0.005, 0.003), float3(0.030, 0.007, 0.004), sol), brasa = lerp(float3(0.30, 0.012, 0.002), float3(0.42, 0.018, 0.003), sol), verm = lerp(float3(0.85, 0.052, 0.005), float3(0.98, 0.080, 0.007), sol), lar = lerp(float3(1.0, 0.19, 0.014), float3(1.0, 0.25, 0.020), sol), ama = lerp(float3(1.0, 0.47, 0.065), float3(1.0, 0.58, 0.12), sol), branco = float3(1.0, 0.82, 0.44);
float3 c = lerp(carvao, brasa, K.sv(0.02, 0.18, calor)); c = lerp(c, verm, K.sv(0.14, 0.36, calor)); c = lerp(c, lar, K.sv(0.32, 0.56, calor)); c = lerp(c, ama, K.sv(0.54, 0.80, calor)); c = lerp(c, branco, K.sv(0.80, 1.0, calor));
c *= (0.62 + 0.76 * pelo) * (0.50 + 0.70 * K.sv(0.10, 0.60, calor) + 2.1 * calor * calor * calor);
float3 H = normalize(V + normalize(float3(V.y * 0.5, -V.x * 0.5, 0.9))); c += lar * pow(saturate(dot(N, H)), 26.0) * (0.20 * fundo + 0.10) * aberto; // o carvão tem um pouco de lustro
c = lerp(c, branco * (0.9 + 1.5 * cima) * (0.35 + 0.65 * aberto), dente);
if (tipo > 0.5 && tipo < 1.5) { float r = length(U0 - 0.5), iris = G.n(float3(atan2(U0.y - 0.5, U0.x - 0.5) * 6.0, r * 20.0, 1.0)); c = lerp(ama * (2.4 + 2.2 * iris), lar * 1.2, K.sv(0.12, 0.23, r)); c = lerp(c, float3(0.05, 0.008, 0.003), K.sv(0.21, 0.25, r)); c *= K.sv(0.045, 0.075, r); c += float3(1.0, 0.9, 0.7) * pow(saturate(dot(N, H)), 220.0) * 5.0; }
c += (lar * 2.2 + ama * 2.6) * K.sv(0.10, 0.0, abs(brota)) * (nasce < 0.99 ? 1.0 : 0.0);
return c;

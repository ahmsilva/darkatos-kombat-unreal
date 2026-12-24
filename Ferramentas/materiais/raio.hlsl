float R = max(r, s * 0.0011), L = max(a1 - a0, 1e-3), u = z - a0, ponta = 1 - K.sv(0, R * 3, a1 - z), boca = 1 - K.sv(0, R * 3.5, u);
if (cometa) R *= lerp(0.06, 1, pow(saturate(u / L), 0.75)); else if (L > 0.1) R *= lerp(1, 0.62, 1 - K.sv(0, R * 7, u)) + ponta * 0.4 + boca * 0.22;
// turbulência correndo pelo raio; na esfera (sem comprimento) ela sai do centro
float vel = 14 + r * 22, x = (z - t * vel) / (r * 13 + 1.1) + sem, v = lado / R; bool bola = L <= 0.1;
float2 p1 = bola ? float2(ang * 2, d / R * 0.11 - t * 0.85 + sem) : float2(x, v * 0.05 + 0.3 + sem), p2 = bola ? float2(ang * 3 + 0.5, d / R * 0.2 - t * 1.5) : float2(x * 2.7 + 0.4, v * 0.13 - 0.2);
float4 n1 = K.ru(tN, tNSampler, p1), n2 = K.ru(tN, tNSampler, p2); float e = d / (R * (0.78 + 0.55 * n1.r));
// borda rasgada, entre laser e lança-chamas
float g = e + (n2.g - 0.5) * 1.1 * K.sv(0.3, 1.1, e) + (n1.a - 0.5) * 0.3 * K.sv(0.4, 1, e), grosso = K.sv(0.08, 0.45, r);
float miolo = 1 - K.sv(0.12, lerp(0.72, 0.6, grosso), g), capa = 1 - K.sv(0.3, 1.3, g), veia = pow(saturate(K.ru(tN, tNSampler, p1 * float2(1.6, 2.4) + n2.rg * 0.16).b), 3);
float borda = 1 - K.sv(casco * 0.35, casco, d), halo = (exp(-max(0, e - 0.7) * 0.95) * 0.95 + exp(-max(0, e - 0.7) * 0.28) * 0.16) * borda, pulsa = 0.9 + 0.1 * sin(t * 57 + sem * 9);
float3 c; float a;
if (preto) { float mi = 1 - K.sv(0.5, 0.95, g), an = K.sv(0.45, 0.95, g) * (1 - K.sv(1, 1.7, g)); c = lerp(cor, quente, 0.25 + 0.75 * veia) * (an * (0.9 + veia * 3.2) + veia * veia * mi * 0.5) + cor * halo * 0.6; a = max(max(mi * 0.985, an * 0.6), halo * 0.35); c *= lerp(1, 0.42, K.sv(0.25, 1, r)); }
else { c = lerp(quente, float3(1, 1, 1), 0.45) * miolo * lerp(11, 3.6, grosso) + lerp(cor, quente, 0.3 + 0.4 * veia) * capa * (1.7 + veia * 5.5) + cor * halo * 1.25; a = max(max(miolo * 0.95, capa * 0.62), halo * 0.2); }
if (cometa) { float f = K.sv(0, 0.35, u / L); c *= f; a *= f; }
float tudo = alfa * vale * step(d, casco); Alfa = a * tudo; return c * pulsa * tudo;

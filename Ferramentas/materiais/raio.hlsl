float R = max(r, s * 0.0011), L = max(a1 - a0, 1e-3), u = z - a0, ponta = 1 - K.sv(0, R * 3, a1 - z), boca = 1 - K.sv(0, R * 3.5, u);
if (cometa) R *= lerp(0.06, 1, pow(saturate(u / L), 0.75)); else if (L > 0.1) R *= lerp(1, 0.62, 1 - K.sv(0, R * 7, u)) + ponta * 0.4 + boca * 0.22;
// turbulência correndo pelo raio; na esfera (sem comprimento) ela sai do centro
float vel = 14 + r * 22, x = (z - t * vel) / (r * 13 + 1.1) + sem, v = lado / R; bool bola = L <= 0.1;
float2 p1 = bola ? float2(ang * 2, d / R * 0.11 - t * 0.85 + sem) : float2(x, v * 0.05 + 0.3 + sem), p2 = bola ? float2(ang * 3 + 0.5, d / R * 0.2 - t * 1.5) : float2(x * 2.7 + 0.4, v * 0.13 - 0.2);
float4 n1 = K.ru(tN, tNSampler, p1), n2 = K.ru(tN, tNSampler, p2); float e = d / (R * (0.78 + 0.55 * n1.r));
// borda rasgada, entre laser e lança-chamas
float g = e + (n2.g - 0.5) * 1.1 * K.sv(0.3, 1.1, e) + (n1.a - 0.5) * 0.3 * K.sv(0.4, 1, e), grosso = K.sv(0.08, 0.45, r);
float miolo = 1 - K.sv(0.1, lerp(0.68, 0.56, grosso), g), capa = 1 - K.sv(0.28, 1.35, g), veia = pow(saturate(K.ru(tN, tNSampler, p1 * float2(1.8, 2.7) + n2.rg * 0.18).b), 2.6);
float espiral = bola ? 0 : pow(saturate(sin(z * 2.4 - t * 34.0 + ang * 12.566 + n1.r * 3.2)), 7.0) * (1 - K.sv(0.35, 1.25, e)) * K.sv(0.18, 0.55, e);
float borda = 1 - K.sv(casco * 0.32, casco, d), halo = (exp(-max(0, e - 0.65) * 0.85) * 1.1 + exp(-max(0, e - 0.65) * 0.25) * 0.22) * borda, pulsa = 0.9 + 0.1 * sin(t * 57 + sem * 9);
float3 c; float a;
if (preto) { float mi = 1 - K.sv(0.5, 0.95, g), an = K.sv(0.45, 0.95, g) * (1 - K.sv(1, 1.7, g)); c = lerp(cor, quente, 0.25 + 0.75 * veia) * (an * (1.05 + veia * 3.8) + veia * veia * mi * 0.6 + espiral * 3.5) + cor * halo * 0.75; a = max(max(mi * 0.985, an * 0.65), halo * 0.38); c *= lerp(1, 0.42, K.sv(0.25, 1, r)); }
else { c = lerp(quente, float3(1, 1, 1), 0.62) * miolo * lerp(14.5, 4.8, grosso) + lerp(cor, quente, 0.35 + 0.45 * veia) * (capa * (2.0 + veia * 6.8) + espiral * 5.2) + cor * halo * 1.55; a = max(max(miolo * 0.96, capa * 0.68), halo * 0.24); }
if (cometa) { float f = K.sv(0, 0.35, u / L); c *= f; a *= f; }
float tudo = alfa * vale * step(d, casco); Alfa = a * tudo; return c * pulsa * tudo;

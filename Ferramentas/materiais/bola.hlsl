// bola de fogo do Boris: duas camadas do filme girando em sentidos contrários e um miolo que ferve (src/fogo.js). U1.x = tempo
float2 q = U0; float t = U1.x, d = length(q) * 2.3, ang = atan2(q.y, q.x) * 0.15915; float3 cor = Vc * Vc, quente = float3(U5.y, U6);
float2 w = (float2(K.ru(tN, tNSampler, q * 0.35 + float2(0, -t * 0.9)).r, K.ru(tN, tNSampler, q * 0.35 + float2(0.4, -t * 1.2)).g) - 0.5) * 0.16, g1 = q + w, g2 = q - w; float a1 = t * 0.7, a2 = -t * 0.5 + 2;
g1 = float2(cos(a1) * g1.x + sin(a1) * g1.y, -sin(a1) * g1.x + cos(a1) * g1.y); g2 = float2(cos(a2) * g2.x + sin(a2) * g2.y, -sin(a2) * g2.x + cos(a2) * g2.y);
float a = K.filme(tF, tFSampler, 8, t * 34, 64, true, g1 * 0.5 + 0.5).g, b = K.filme(tF, tFSampler, 8, t * 27 + 31, 64, true, g2 * 0.5 + 0.5).g;
float4 n = K.ru(tN, tNSampler, q * 0.55 + w * 2 + float2(t * 0.25, -t * 0.6)); float veia = pow(n.b, 2), lin = K.ru(tN, tNSampler, float2(ang * 3, d * 0.22 - t * 1.1)).r;
float bola = 1 - K.sv(0.55, 1.12, d + (n.r - 0.5) * 0.5), h = max(a, b) * 0.5 + bola * (0.1 + 0.34 * veia) + exp(-d * d * 2.2) * 0.1; h *= 1 - K.sv(1.1, 2.3, d + (lin - 0.5) * 1.3);
float vale = saturate((FundoCena - Fundo) / 25 + 0.2); Alfa = max(K.sv(0.12, 0.5, h) * 0.8, bola * 0.9) * vale;
return (K.brasa(min(h, 0.72), cor, quente) + cor * exp(-d * 1.5) * 0.5 * (1 - K.sv(1.4, 2.3, d))) * vale;

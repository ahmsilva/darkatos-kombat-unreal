// bola de fogo realista do Boris: plasma incandescente branco-dourado no miolo, linguas turbulentas e brasa/fumaca na borda. U1.x = tempo
float2 q = U0; float t = U1.x, d = length(q) * 2.3, ang = atan2(q.y, q.x) * 0.15915; float3 cor = Vc * Vc, quente = float3(U5.y, U6);
float2 w = (float2(K.ru(tN, tNSampler, q * 0.42 + float2(0, -t * 1.15)).r, K.ru(tN, tNSampler, q * 0.42 + float2(0.4, -t * 1.45)).g) - 0.5) * 0.19, g1 = q + w, g2 = q - w; float a1 = t * 0.85, a2 = -t * 0.62 + 2;
g1 = float2(cos(a1) * g1.x + sin(a1) * g1.y, -sin(a1) * g1.x + cos(a1) * g1.y); g2 = float2(cos(a2) * g2.x + sin(a2) * g2.y, -sin(a2) * g2.x + cos(a2) * g2.y);
float a = K.filme(tF, tFSampler, 8, t * 38, 64, true, g1 * 0.5 + 0.5).g, b = K.filme(tF, tFSampler, 8, t * 30 + 31, 64, true, g2 * 0.5 + 0.5).g;
float4 n = K.ru(tN, tNSampler, q * 0.62 + w * 2.2 + float2(t * 0.3, -t * 0.78)); float veia = pow(n.b, 1.8), lin = K.ru(tN, tNSampler, float2(ang * 4.0, d * 0.26 - t * 1.45)).r;
float bola = 1 - K.sv(0.48, 1.16, d + (n.r - 0.5) * 0.55), centro = exp(-d * d * 3.4);
float h = max(a, b) * 0.58 + bola * (0.16 + 0.42 * veia) + centro * 0.26; h *= 1 - K.sv(1.05, 2.3, d + (lin - 0.5) * 1.45);
float fumaca = K.sv(0.75, 1.45, d) * (1 - K.sv(1.45, 2.25, d)) * n.a * 0.38;
float vale = saturate((FundoCena - Fundo) / 25 + 0.2); Alfa = max(max(K.sv(0.1, 0.48, h) * 0.88, bola * 0.94), fumaca) * vale;
return (K.brasa(min(h * 1.12, 0.94), cor, quente) + float3(1.0, 0.94, 0.78) * centro * 2.2 + cor * exp(-d * 1.35) * 0.75 * (1 - K.sv(1.4, 2.3, d)) + float3(0.025, 0.015, 0.012) * fumaca) * vale;

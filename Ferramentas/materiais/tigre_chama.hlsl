// As labaredas do Tigre de Brasa: cada tirinha plantada na pele por Ferramentas/cenas/tigre.py vira uma língua de fogo que se estica no vento da corrida e fica de frente para a câmera; por dentro, o mesmo filme das chamas do Mario (fogo_mario.hlsl).
// U0 = (de 0 a 1 de um lado ao outro, de 0 a 1 do pé à ponta); U1.y = sorte; U2 = (comprimento, largura) em metros. Vento = para onde o ar a leva (e w = quanto); Tam = o tamanho do tigre
float s = U0.y, x = U0.x * 2.0 - 1.0, sorte = U1.y, hora = t * (8.0 + 3.0 * sorte) + sorte * 40.0; float3 pele = normalize(Face), vista = normalize(OLHO_MENOS_SOLTO);
float frente = K.sv(0.25, 0.80, dot(pele, vista)), vivo = (0.72 + 0.28 * sin(hora * 1.3)) * nasce; // as que nascem viradas para quem olha encolhem, para não tampar o corpo
float comp = U2.x * 100.0 * Tam * vivo * lerp(1.0, 0.34, frente), larg = U2.y * 100.0 * Tam * lerp(1.0, 0.75, frente) * sqrt(nasce);
float3 rumo = normalize(pele * 0.62 + Vento.xyz * Vento.w + float3(0.0, 0.0, 0.34)), lado = normalize(cross(rumo, vista) + 1e-4);
float sai = s * 0.5 * sin(s * 3.6 - hora) + s * 0.18 * sin(s * 8.0 - hora * 1.7); // a onda corre do pé para a ponta
Vai = rumo * (comp * (s * 1.06 - 0.06)) + (Vento.xyz * 0.35 + float3(0.0, 0.0, 0.30)) * (comp * s * s * 0.45) + lado * (x * larg * 0.62 * (1.0 + 0.25 * s) + sai * comp * 0.24);
float3 c = float3(0.0, 0.0, 0.0);
#if DESENHA
float2 p = float2(x * 0.21 + sorte * 3.7, s * 0.20 - sorte * 2.3); float4 a1 = K.ru(tN, tNSampler, p + float2(0.13, -t * 0.55)), a2 = K.ru(tN, tNSampler, p * float2(1.9, 2.3) + (a1.rg - 0.5) * 0.3 + float2(0.4, -t * 1.5)); float n = a1.r * 0.62 + a2.g * 0.38;
float xx = x + ((a1.g - 0.5) * 1.3 + (a2.r - 0.5) * 0.6) * s, de = (1.0 - abs(xx)) * K.sv(0.0, 0.22, s) * (1.0 - K.sv(0.93, 1.0, abs(x)));
float f = saturate(K.filme(tF, tFSampler, float2(16.0, 5.0), t * 30.0 + sorte * 80.0, 80.0, true, float2(0.5 + xx * 0.33, 0.03 + s * 0.76)).g * 1.5);
float d = K.sv(0.0, 0.7, de) * (0.42 + 0.72 * f + 0.6 * (n - 0.5)) - (0.08 + 0.36 * s * s) * (1.05 - f), a = K.sv(0.02, 0.30, d) * K.sv(0.0, 0.25, nasce) * (1.0 - 0.6 * frente);
float h = saturate(0.10 + 0.44 * d + 0.52 * (f - 0.45) + 0.25 * (n - 0.5) - 0.22 * s);
float3 brasa = lerp(float3(0.55, 0.018, 0.002), float3(0.72, 0.030, 0.003), sol), verm = lerp(float3(0.92, 0.060, 0.005), float3(1.0, 0.085, 0.007), sol), lar = lerp(float3(1.0, 0.18, 0.012), float3(1.0, 0.24, 0.018), sol), ama = lerp(float3(1.0, 0.46, 0.060), float3(1.0, 0.58, 0.12), sol), branco = float3(1.0, 0.82, 0.44);
c = lerp(brasa, verm, K.sv(0.0, 0.22, h)); c = lerp(c, lar, K.sv(0.16, 0.46, h)); c = lerp(c, ama, K.sv(0.44, 0.78, h)); c = lerp(c, branco, K.sv(0.78, 1.0, h));
c *= (0.50 + 0.85 * K.sv(0.05, 0.55, h) + 1.5 * h * h * h) * a; a *= saturate(0.30 + 1.3 * h); // o fogo frio é ralo: soma luz e tampa pouco
float vale = saturate((FundoCena - Fundo) / 5.0); Alfa = a * vale; c *= vale;
#endif
return c;

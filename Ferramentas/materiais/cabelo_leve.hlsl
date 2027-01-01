// versão leve do cabelo (Dedos, Soberano e Boris) para qualidade Baixa e placas integradas: MSM_DefaultLit, sem dither temporal (evita custo do Marschner e ruído no TAA)
float ao = saturate(U1.y), v = saturate(U0.y), borda = abs(U0.x * 2 - 1);
float x = U0.x * 16 + U1.x * 91, id = floor(x), h = K.hh(float2(id, U1.x * 517 + 3));
float fim = lerp(0.68 + 0.32 * h, 0.88 + 0.12 * h, Escuro), grosso = lerp(0.95, lerp(0.35, 0.75, Escuro), K.sv(lerp(0.28, 0.60, Escuro), 1, v / fim)) * lerp(1, lerp(0.6, 0.88, Escuro), borda * borda);
float fio = saturate((grosso - abs(frac(x) - 0.5) * 2) * 3.5 + 0.5);
float cobre = lerp(grosso * 0.92, fio, 0.65) * step(v, fim) * K.sv(1.0, 0.78, borda);
Mascara = cobre - 0.38;
float3 cor = lerp(float3(0.017, 0.0078, 0.0036), float3(0.092, 0.043, 0.019), h * h * 0.75 + 0.25 * frac(U1.x * 13.7));
cor = lerp(cor, lerp(float3(0.0055, 0.0042, 0.0034), float3(0.024, 0.0155, 0.0110), h * h * 0.75 + 0.25 * frac(U1.x * 13.7)), Escuro);
cor = lerp(cor, lerp(float3(0.105, 0.052, 0.018), float3(0.400, 0.225, 0.080), h * h * 0.65 + 0.35 * frac(U1.x * 13.7)), Louro);
cor = lerp(cor, lerp(float3(0.0115, 0.0050, 0.0028), float3(0.066, 0.0305, 0.0175), h * h * 0.65 + 0.35 * frac(U1.x * 13.7)), Castanho);
cor *= lerp(0.60, 1.20, K.sv(0, 0.55, v));
float grisalho = Grisalho * step(lerp(0.12, 0.66, K.sv(170.5, 175.5, Antes.z)), frac(U1.x * 37.1 + h * 0.5));
cor = lerp(cor, float3(0.40, 0.385, 0.37) * (0.65 + 0.5 * h), grisalho);
float funda = lerp(0.18, 1, ao) * lerp(0.55, 1, K.sv(0, 0.35, v)); cor *= lerp(lerp(0.35, 0.55, grisalho), 1.15, funda);
cor = lerp(cor, float3(0.62, 0.72, 0.80), saturate(Cobre) * lerp(0.35, 0.85, h) * K.sv(0.1, 0.7, ao));
cor = lerp(cor, 0.003, Sombra);
Aspereza = lerp(lerp(0.38, 0.52, h), 0.65, Cobre); Oclusao = funda; Espelho = 0.45 * funda * (1 - 0.8 * Sombra) * lerp(1, 0.4, Castanho);
return cor;

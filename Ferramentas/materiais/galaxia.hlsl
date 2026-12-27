// A Via Láctea da cena final do Raff. astro = onde fica o Sol na chapa, de -1 a 1; onda = até onde a esfera já apagou, contando a partir dele. O miolo resiste mais que os braços
float2 q = UV; float r = length(q), g = E.fb(float3(q * 6, 3)), miudo = E.n3(float3(q * 90, 7)); float3 c = tG.Sample(tGSampler, float2(q.x * 0.5 + 0.5, 0.5 - q.y * 0.5)).rgb; float lum = dot(c, float3(0.3, 0.5, 0.2));
float2 i = floor(q * 330), f = frac(q * 330) - 0.5; float sorte = E.h3(float3(i, 1)), pisca = 0.7 + 0.3 * sin(t * (2 + 5 * E.h3(float3(i, 4))) + sorte * 60), estrela = step(1 - 0.16 * saturate(lum * 5), sorte) * (1 - K.sv(0, 0.32, length(f))) * pisca; // de perto, a foto vira estrelas
float d = length(q - astro.xy) + (g - 0.5) * 0.26 + 0.34 * exp(-r * r / 0.02) - 0.1 * saturate(lum * 3), x = onda - d, morto = K.sv(0, 0.07, x), some = 1 - K.sv(0.02, 0.3, x + (sorte - 0.5) * 0.5);
float fio = exp(-pow(x / (0.018 + 0.02 * g), 2)) * step(0.0005, onda), brasa = morto * exp(-max(0, x) * 5.5);
float3 vivo = pow(max(c, 0), 1.12) * 2.1 + estrela * lerp(float3(1, 0.86, 0.7), float3(0.75, 0.88, 1), E.h3(float3(i, 9))) * 0.9 + float3(1, 0.8, 0.5) * exp(-r * r / 0.006) * 0.8;
float3 k = vivo * (1 - morto) + estrela * morto * some * float3(0.2, 1, 0.25) * 0.7 + float3(0.07, 1, 0.1) * (fio * (0.12 + 5 * lum + 0.35 * miudo * saturate(lum * 9)) + brasa * lum * 3.4 * (0.5 + miudo));
Alfa = saturate(lum * 1.4) * 0.8 * (1 - morto * 0.4); return min(k, 9);

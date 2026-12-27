// puxa e poco: no final do Raff o céu escorre para o lado poco. Quem hoje está no ângulo a veio de a0, cada vez mais de trás: perto dali as estrelas esticam em riscos, e quando a0 passa de meia volta não sobrou nenhuma
float3 d = normalize(WSDemote(Lugar) - WSDemote(Centro)).xzy; float viva = 1, verde = 0;
if (puxa > 0.0001) { float3 v = normalize(poco); float co = clamp(dot(d, v), -1, 1), a = acos(co), a0 = pow(a * a * a + puxa, 0.33333); float3 lado = normalize(d - v * co + 1e-5); viva = 1 - E.sv(2.6, 3.1, a0); verde = saturate(puxa) * exp(-a * 1.5); a0 = min(a0, 3.1415); d = v * cos(a0) + lado * sin(a0); }
float3 q = d * 95, i = floor(q), f = frac(q) - 0.5; float s = E.h3(i); float3 o = (float3(E.h3(i + 3), E.h3(i + 7), E.h3(i + 11)) - 0.5) * 0.5;
float e = step(0.955, s) * (1 - K.sv(0, 0.16 * (0.4 + E.h3(i + 5)), length(f - o))) * (0.7 + 0.3 * sin(t * 2 + s * 900)), nb = K.sv(0.5, 0.85, E.fb(d * 3 + 4));
return lerp(float3(1, 1, 1), float3(0.35, 1.5, 0.4), verde) * viva * E.tela((lerp(float3(0.012, 0.012, 0.04), float3(0.13, 0.05, 0.2), nb * 0.8) + e * lerp(float3(1, 0.85, 0.7), float3(0.75, 0.87, 1), E.h3(i + 1))) * brilho);

float3 d = normalize(WSDemote(Lugar) - WSDemote(Centro)).xzy, q = d * 95, i = floor(q), f = frac(q) - 0.5; float s = E.h3(i); float3 o = (float3(E.h3(i + 3), E.h3(i + 7), E.h3(i + 11)) - 0.5) * 0.5;
float e = step(0.955, s) * (1 - K.sv(0, 0.16 * (0.4 + E.h3(i + 5)), length(f - o))) * (0.7 + 0.3 * sin(t * 2 + s * 900)), nb = K.sv(0.5, 0.85, E.fb(d * 3 + 4));
return E.tela((lerp(float3(0.012, 0.012, 0.04), float3(0.13, 0.05, 0.2), nb * 0.8) + e * lerp(float3(1, 0.85, 0.7), float3(0.75, 0.87, 1), E.h3(i + 1))) * brilho);

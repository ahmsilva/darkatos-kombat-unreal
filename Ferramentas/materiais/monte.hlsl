// O monte que fica onde um prédio desabou (DKDestrocos.cpp): lajes, tijolo e pó, em ladeira. Usa o lugar no mundo, em metros
float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy); float longe = K.sv(60, 220, Fundo * 0.01); Co.plano(p, float3(0, 1, 0)); // visto de cima: o monte não tem parede
float3 c, c2, t; float4 r, r2, rt; Co.foto(tQ, tQn, tCSampler, 0.55, 0, c, r); Co.foto(tC, tCn, tCSampler, 0.23, 0.3, c2, r2); Co.foto(tT, tTn, tCSampler, 0.6, 0.1, t, rt);
float a = K.rn(p.xz * 0.8), b = K.rn(p.xz * 2.1 + 7), laje = K.sv(0.56, 0.62, a), barro = K.sv(0.62, 0.70, b) * (1 - laje); float3 cor = lerp(lerp(c * float3(0.25, 0.24, 0.225), c2 * 0.27, laje), t * float3(0.30, 0.115, 0.065), barro) * (0.45 + 0.75 * K.rn(p.xz * 5.3)) * (0.4 + 0.6 * r.w);
float2 m = lerp(lerp(r.xy * 1.5, r2.xy, laje), rt.xy * 1.2, barro); Normal = normalize(n + float3(m.x, 0, m.y) * (1 - 0.6 * longe)); Aspereza = 0.95; Oclusao = 0.35 + 0.65 * r.w;
Brilho = cor * Co.rua(p.y) * 0.16 + float3(1, 0.20, 0.03) * Brasa * K.sv(0.72, 0.9, K.rn(p.xz * 3.7 + 2)) * (1 - laje) * 3;
Normal = Normal.xzy; return cor;

float r = length(UV) * 4 / max(raioF, 0.01), n = E.fb(float3(E.rumo(UV) * 2.6, r * 2 - t * 1.5)), k = 1 - r + (n - 0.5) * 0.75, m = k * lerp(0.2, 1, fogo); float3 c = lerp(float3(0.85, 0.1, 0.02), float3(1, 0.55, 0.1), K.sv(0.08, 0.35, m)); c = lerp(c, float3(1, 0.96, 0.8), K.sv(0.35, 0.7, m));
Alfa = pow(K.sv(0, 0.3, k) * fogo, 1.7); return E.tela(c) * (1 + 2 * fogo) * Alfa;

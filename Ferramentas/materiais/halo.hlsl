float r = length(UV) * 1.5; Alfa = (1 - K.sv(0.98, 1.17, r)) * 0.6 * step(ex, 0.001); return E.tela(lerp(float3(0.3, 0.65, 1), float3(1, 0.35, 0.1), racha)) * Alfa;

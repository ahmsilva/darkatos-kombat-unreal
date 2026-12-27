// árvore da borda da ilha: tronco e copa em camadas que balançam na direção exata do vento global (N/S/L/O)
float3 p = WSDemote(Lugar) * 0.01;
float2 vxy = Vento.xy; float vel = length(vxy); float2 dir = vel > 1e-4 ? vxy / vel : float2(1, 0), perp = float2(-dir.y, dir.x);
float forca = max(Vento.w, 0.15), alt = saturate(UV.y), copa = saturate(UV.x), curva = alt * alt;
float fase = dot(p.xy, dir);
float balanco = sin(fase * 0.14 - T * 1.45 + dot(p.xy, perp) * 0.08);
float dobra = min((0.52 + 0.34 * balanco) * forca, 1.85);
float folha1 = sin(fase * 0.85 - T * 3.8 + p.z * 0.7);
float folha2 = sin(dot(p.xy, perp) * 1.3 - T * 5.6 + p.z * 1.1);
float2 folhagem = (dir * (folha1 * 11.0) + perp * (folha2 * 7.5)) * (copa * (0.35 + 0.65 * alt) * forca);
float2 horiz = dir * (dobra * curva * 36.0) + perp * (sin(T * 1.9 + fase * 0.18) * forca * curva * 10.0) + folhagem;
float quedaZ = -min(dot(horiz, horiz) * 0.0025, 16.0 * curva) + (folha2 * 3.5 * copa + Vento.z * 0.45) * forca * alt;
Vai = float3(horiz, quedaZ);
float n = K.rn(p.xy * 1.6 + p.z * 0.9);
Aspereza = lerp(0.92, 0.76, copa) + (n - 0.5) * 0.08;
return Vc * (lerp(0.68, 1.12, alt) * (0.90 + 0.20 * n));

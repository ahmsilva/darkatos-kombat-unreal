// WPO das folhas em 2 camadas (Vertex Shader, LWC-safe): (a) balanço macro da copa + (b) tremor independente por folha/galho
float3 p = WSDemote(Lugar) * 0.01;
float2 vxy = Vento.xy; float vel = length(vxy);
float2 dir = vel > 1e-4 ? vxy / vel : float2(1, 0), perp = float2(-dir.y, dir.x);
float forca = max(Vento.w, 0.15);
float fase = dot(p.xy, dir);

// (a) Balanço macro da copa acompanhando o tronco/galhos
float curva = pow(saturate(UV1.x), 1.5) * saturate(Fixa);
float balanco = sin(fase * 0.14 - T * 1.45 + dot(p.xy, perp) * 0.08);
float dobra = min((0.52 + 0.34 * balanco) * forca, 1.85);
float2 macro = dir * (dobra * curva * 34.0) + perp * (sin(T * 1.9 + fase * 0.18) * forca * curva * 9.0);
float macroZ = -min(dot(macro, macro) * 0.0025, 14.0 * curva) + Vento.z * curva * 0.35;

// (b) Tremor e balanço independente por folha/galho (cabinho em UV0=(0.5, 1.0) preso, bordas livres mexem mais)
float borda = saturate(length(UV0 - float2(0.5, 1.0)) * 1.15);
float folhaF = max(saturate(Fixa), 0.22) * borda * min(forca, 1.85);
float id = UV1.y * 6.2831853;
float w1 = sin(T * 4.3 + id + fase * 0.95 + p.z * 0.8);
float w2 = cos(T * 6.7 + id * 1.73 + dot(p.xy, perp) * 1.4 - p.z * 1.1);
float w3 = sin(T * 9.4 + id * 2.41 + UV0.x * 3.14);
float2 micro = (dir * (w1 * 7.5 + w3 * 2.4) + perp * (w2 * 6.0)) * folhaF;
float microZ = (w2 * 4.2 + w3 * 2.0) * folhaF;

return float3(macro + micro, macroZ + microZ);

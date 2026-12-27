// WPO das folhas de coqueiro (Vertex Shader, LWC-safe): base presa no topo do tronco + arqueamento elástico + tremor fino nas folíolas
float3 p = WSDemote(Lugar) * 0.01;
float2 vxy = Vento.xy; float vel = length(vxy);
float2 dir = vel > 1e-4 ? vxy / vel : float2(1, 0), perp = float2(-dir.y, dir.x);
float forca = max(Vento.w, 0.15);
float fase = dot(p.xy, dir);

// (a) Balanço macro da copa sincronizado com o topo do tronco (base em UV0.y = 1.0)
float curva = pow(saturate(UV1.x), 1.5) * saturate(Fixa);
float balanco = sin(fase * 0.14 - T * 1.45 + dot(p.xy, perp) * 0.08);
float dobra = min((0.52 + 0.34 * balanco) * forca, 1.85);
float2 macro = dir * (dobra * curva * 34.0) + perp * (sin(T * 1.9 + fase * 0.18) * forca * curva * 9.0);
float macroZ = -min(dot(macro, macro) * 0.0025, 14.0 * curva) + Vento.z * curva * 0.35;

// (b) Arqueamento elástico ao longo do comprimento da folha (0 na base presa -> 1 na ponta livre)
float comp = saturate(1.0 - UV0.y);
float arco = comp * comp;
float folhaF = max(saturate(Fixa), 0.20) * min(forca, 1.85);
float id = UV1.y * 6.2831853;
float onda = sin(T * 2.8 + id + fase * 0.45 - comp * 2.1);
float2 elastico = (dir * ((14.0 + 11.0 * onda) * arco) + perp * (cos(T * 2.3 + id * 1.37) * 7.5 * arco)) * folhaF;
float elasticoZ = (-7.0 * arco + 8.5 * onda * arco) * folhaF;

// (c) Tremor fino independente nas pontas das folíolas
float ponta = saturate(abs(UV0.x - 0.5) * 2.0) * (0.35 + 0.65 * comp);
float f1 = sin(T * 6.4 + id * 1.9 + UV0.y * 14.0 + fase * 0.9);
float f2 = cos(T * 8.9 + id * 2.7 + UV0.x * 9.0 + dot(p.xy, perp) * 1.3);
float2 foliola = (dir * (f1 * 4.5) + perp * (f2 * 3.8)) * (ponta * folhaF);
float foliolaZ = (f1 * 3.2 + f2 * 2.2) * (ponta * folhaF);

return float3(macro + elastico + foliola, macroZ + elasticoZ + foliolaZ);

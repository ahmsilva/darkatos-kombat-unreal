// WPO das folhas de coqueiro (Vertex Shader, LWC-safe): base presa no topo do tronco + arqueamento elástico expressivo + tremor vivo nas folíolas
float3 p = WSDemote(Lugar) * 0.01;
float2 vxy = Vento.xy; float vel = length(vxy);
float2 dir = vel > 1e-4 ? vxy / vel : float2(1, 0), perp = float2(-dir.y, dir.x);
float forca = max(Vento.w, 0.18);
float fase = dot(p.xy, dir);

// (a) Balanço macro da copa sincronizado com o topo do tronco (base em UV0.y = 1.0)
float curva = pow(saturate(UV1.x), 1.5) * saturate(Fixa);
float balanco = sin(fase * 0.14 - T * 1.45 + dot(p.xy, perp) * 0.08);
float dobra = min((0.56 + 0.36 * balanco) * forca, 2.2);
float2 macro = dir * (dobra * curva * 44.0) + perp * (sin(T * 1.9 + fase * 0.18) * forca * curva * 12.0);
float macroZ = -min(dot(macro, macro) * 0.0024, 18.0 * curva) + Vento.z * curva * 0.45;

// (b) Arqueamento elástico expressivo ao longo do comprimento da folha (0 na base presa -> 1 na ponta livre) + onda viajante talo -> ponta
float comp = saturate(1.0 - UV0.y);
float arco = comp * comp;
float folhaF = max(saturate(Fixa), 0.22) * min(forca, 2.2);
float id = UV1.y * 6.2831853;
float onda = sin(T * 3.1 + id + fase * 0.45 - comp * 2.6);
float2 elastico = (dir * ((22.0 + 17.0 * onda) * arco) + perp * (cos(T * 2.4 + id * 1.37 - comp * 1.5) * 11.5 * arco)) * folhaF;
float elasticoZ = (-10.5 * arco + 13.5 * onda * arco) * folhaF;

// (c) Tremor fino independente e vivo nas pontas das folíolas
float ponta = saturate(abs(UV0.x - 0.5) * 2.0) * (0.35 + 0.65 * comp);
float f1 = sin(T * 6.8 + id * 1.9 + UV0.y * 15.0 + fase * 0.95);
float f2 = cos(T * 9.3 + id * 2.7 + UV0.x * 9.5 + dot(p.xy, perp) * 1.35);
float2 foliola = (dir * (f1 * 7.2) + perp * (f2 * 5.8)) * (ponta * folhaF);
float foliolaZ = (f1 * 5.0 + f2 * 3.4) * (ponta * folhaF);

return float3(macro + elastico + foliola, macroZ + elasticoZ + foliolaZ);

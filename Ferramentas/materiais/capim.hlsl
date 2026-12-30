// tufo de capim: dobra e ondula na direção exata do vento global (N/S/L/O) e, em volta do corte dos especiais, queima e encolhe até sumir
float3 p = WSDemote(Lugar) * 0.01; float2 r = WSDemote(Raiz).xy * 0.01;
float2 vxy = Vento.xy; float vel = length(vxy); float2 dir = vel > 1e-4 ? vxy / vel : float2(1, 0), perp = float2(-dir.y, dir.x);
float forca = max(Vento.w, 0.15), fase = dot(p.xy, dir), curva = UV.y * UV.y;
float onda1 = sin(fase * 0.42 - T * 2.7 + dot(p.xy, perp) * 0.14);
float onda2 = sin(fase * 1.15 - T * 4.8 + sin(dot(p.xy, perp) * 0.5) * 1.3);
float trem = sin(T * 5.8 + r.x * 3.1 + r.y * 2.7);
float dobra = min((0.55 + 0.32 * onda1 + 0.14 * onda2 + 0.06 * trem) * forca, 2.15);
float2 horiz = dir * (dobra * curva * 16.5) + perp * ((0.12 * onda2 + 0.08 * trem) * forca * curva * 10.0);
float quedaZ = -min(dot(horiz, horiz) * 0.012, 12.5 * curva) + Vento.z * curva * 0.44;
float queima = 0;
if (Buraco2.y > 0.001) { queima = Buraco2.y * (1 - RU.sv(Buraco2.x - 2.5, Buraco2.x + 0.5, RU.longe(r, Buraco0).z + (RU.h3(float3(floor(r * 7), 1)) - 0.5) * 2)); }
float3 dano = Dano.ler(tD, tDSampler, r, DanoOnde); queima = max(queima, max(RU.sv(0.45, 0.8, dano.g), RU.sv(0.5, 0.62, dano.r))); // não nasce de novo onde queimou nem dentro das fendas
float vivo = 1 - RU.sv(0.45, 1, queima);
Normal = normalize(float3(0, 0, 1) + Face * 0.38 + float3(horiz, 0) * 0.012); Oclusao = lerp(0.42, 1, saturate(UV.y * 1.4)); Aspereza = lerp(0.92, 0.66, UV.y); // quase para cima, para o capim casar com o chão, mas cada folha pega a luz de um jeito
Passa = Cor * float3(0.85, 1.0, 0.35) * 0.55 * UV.y * (1 - RU.sv(0, 0.45, queima)); // contra o sol a folha acende por dentro
Vai = float3(horiz, quedaZ) * vivo + (WSDemote(Raiz) - WSDemote(Lugar)) * (1 - vivo);
return lerp(Cor * (0.42 + 0.58 * UV.y), float3(0.02, 0.014, 0.01), RU.sv(0, 0.45, queima));

// tufo de capim: balança no vento e, em volta do corte dos especiais, queima e encolhe até sumir
float3 p = WSDemote(Lugar) * 0.01; float v = sin(T * 1.7 + p.x * 0.35 + p.y * 0.22) * 0.5 + sin(T * 3.9 + p.x * 1.3) * 0.2, h = UV.y * 0.42, queima = 0;
if (Buraco2.y > 0.001) { float2 r = WSDemote(Raiz).xy * 0.01; queima = Buraco2.y * (1 - RU.sv(Buraco2.x - 2.5, Buraco2.x + 0.5, RU.longe(r, Buraco0).z + (RU.h3(float3(floor(r * 7), 1)) - 0.5) * 2)); }
Vento = float3(v * h * h * 55, v * h * h * 30, 0) + (WSDemote(Raiz) - WSDemote(Lugar)) * RU.sv(0.45, 1, queima);
return lerp(Cor * (0.42 + 0.58 * UV.y), float3(0.02, 0.014, 0.01), RU.sv(0, 0.45, queima));

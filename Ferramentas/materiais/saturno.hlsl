// Saturno no sistema solar, na cena final do Raff. eixo = para onde aponta o polo; bola = de que lado está a massa dele, que o ilumina de verde, e luzBola a força dela
float3 n = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy, L = normalize(float3(-0.8, 0.3, 0.52)), V = normalize((WSDemote(Olho) - WSDemote(Lugar)).xzy), a = normalize(eixo), b = normalize(cross(a, float3(0.13, 0.2, 1))), k = cross(a, b);
float3 q = E.gira(float3(dot(n, b), dot(n, a), dot(n, k)), float3(0, 1, 0), -giro); float2 uv = E.mapa(q), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); // sem isso aparece um risco onde o mapa dá a volta
uv.y += (E.fb(q * float3(5, 26, 5)) - 0.5) * 0.004; float3 c = pow(max(tF.SampleGrad(tFSampler, uv, dx, dy).rgb, 0), 1.35);
c = E.manchas(c, q); float NL = dot(n, L), NV = saturate(dot(n, V)), incl = dot(L, a), s = -dot(n, a) / (abs(incl) < 0.02 ? 0.02 : incl), rr = length(n + L * s), sombra = 0; // a sombra do anel cai no planeta
if (s > 0 && rr > 1.24 && rr < 2.27) sombra = tA.SampleLevel(tASampler, float2((rr - 1.157) / 1.183, 0.5), 2).a * 0.82;
c *= K.sv(-0.06, 0.95, NL) * (1 - sombra) * lerp(0.5, 1, pow(NV, 0.5)) * 1.9 + 0.012; c += float3(0.9, 0.72, 0.42) * pow(1 - NV, 4) * K.sv(-0.1, 0.5, NL) * 0.16;
c += (tF.SampleGrad(tFSampler, uv, dx, dy).rgb + 0.15) * float3(0.05, 1, 0.08) * K.sv(-0.25, 1, dot(n, normalize(bola + 1e-4))) * luzBola; return min(c, 9);

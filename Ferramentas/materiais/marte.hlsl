// Marte inteiro, no final do Raff. eixo = para onde aponta o polo; giro = quanto ele já girou; bola = de que lado está a massa de energia, que o ilumina de verde, e luzBola a força dela. O relevo é o das crateras da lua
float3 n = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy, V = normalize((WSDemote(Olho) - WSDemote(Lugar)).xzy), L = normalize(float3(-0.8, 0.3, 0.52)), B = normalize(bola + 1e-4), cima = float3(0, 1, 0), a = normalize(eixo), b = normalize(cross(a, float3(0.13, 0.2, 1))), k = cross(a, b);
#define NOMAPA(v) E.gira(float3(dot(v, b), dot(v, a), dot(v, k)), cima, -giro)
float3 q = NOMAPA(n), Lq = NOMAPA(L), Bq = NOMAPA(B); float2 uv = E.mapa(q), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); // sem isso aparece um risco onde o mapa dá a volta
float3 m = E.relevo(q, tFn.SampleGrad(tFnSampler, uv, dx, dy).rg), solo = E.marte(tF.SampleGrad(tFSampler, uv, dx, dy).r, q); float NL = dot(n, L), NV = saturate(dot(n, V));
float3 c = solo * (saturate(dot(m, Lq)) * K.sv(-0.08, 0.1, NL) * 2.3 + 0.012) + solo * float3(0.15, 1.6, 0.2) * K.sv(-0.2, 1, dot(m, Bq)) * luzBola * 1.6 + float3(0.02, 0.5, 0.04) * K.sv(0, 1, dot(n, B)) * luzBola * 0.25;
c += float3(0.95, 0.5, 0.26) * pow(1 - NV, 3.4) * K.sv(-0.2, 0.5, NL) * 0.4; // o ar fino, cheio de poeira
#undef NOMAPA
return min(c, 9);

// A lua com os mapas da sonda LRO: a cor e o relevo medido a laser. A luz rasante faz as crateras aparecerem, e a borda delas joga sombra
float3 n = normalize(WSDemote(Lugar) - WSDemote(Centro)).xzy, cima = float3(0, 1, 0), p = E.gira(n, cima, -giro), L = E.gira(normalize(float3(-0.8, 0.3, 0.52)), cima, -giro), V = E.gira(normalize(WSDemote(Olho) - WSDemote(Lugar)).xzy, cima, -giro);
float2 uv = E.mapa(p), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x);
float3 c = tF.SampleGrad(tFSampler, uv, dx, dy).rgb, rel = tFn.SampleGrad(tFnSampler, uv, dx, dy).rgb, m = E.relevo(p, rel.xy); float sobe = dot(p, L), sombra = 1; const float ALTO = 0.0113254 * 2.2; // diferença de altura do mapa, em raios, com o mesmo exagero do relevo
if (sobe > -0.12 && sobe < 0.55) // anda na direção do sol: se o terreno passa da linha de luz, aqui é sombra
{
	float3 T = normalize(L - p * sobe); float inclina = sobe / sqrt(1 - sobe * sobe), k = 0.005;
	for (int i = 0; i < 10; i++) { float alt = (tFn.SampleLevel(tFnSampler, E.mapa(normalize(p + T * k)), 0).b - rel.b) * ALTO - k * inclina - k * k * 0.5; sombra = min(sombra, 1 - saturate(alt / (k * 0.07) + 0.15)); k *= 1.42; }
}
float luz = saturate(dot(m, L)), olha = saturate(dot(m, V)), cheia = luz / (luz + olha + 0.08) * 1.5; // o pó da lua devolve a luz: ela não escurece na beira como uma bola lisa
c = pow(max(c, 0), 1.75) * float3(1.02, 1, 0.96); c *= lerp(luz, cheia, 0.55) * sombra * K.sv(-0.1, 0.06, sobe) * 2.5 + float3(0.006, 0.009, 0.016); return c * (0.92 + 0.16 * E.fb(p * 60));
// A lua do ultimate do Boris: os raios caem nela, as rachaduras acendem e ela se parte. Usa os pedaços da Terra (Ferramentas/cenas/terra.mjs) com os mapas da lua. raios = clarão de quem acabou de cair
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / ASTRO, P = float3(U0, U1.x), S = float3(U2, U3.x), cima = float3(0, 1, 0), n = normalize(Face.xzy), c = 0; float dentro = floor(U4.x);
#if !VERTEXSHADER
float r = length(p0), bS = max(0, frac(U4.x) - 0.1) / 4, bP = max(0, U4.y); float3 q = p0 / r, w = pow(abs(n), 4), rel = 0, solo = 0; w /= w.x + w.y + w.z;
float2 uv = E.mapa(q), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); float e = E.hora(normalize(P), ex);
if (dentro < 0.5) { solo = tF.SampleGrad(tFSampler, uv, dx, dy).rgb; rel = tFn.SampleGrad(tFnSampler, uv, dx, dy).rgb; n = E.relevo(q, rel.xy); }
else { float3 k = p0 * 2.3, x = tAn.Sample(tAnSampler, k.yz).xyz * 2 - 1, y = tAn.Sample(tAnSampler, k.xz).xyz * 2 - 1, z = tAn.Sample(tAnSampler, k.xy).xyz * 2 - 1; n = normalize(n + (float3(0, x.xy) * w.x + float3(y.x, 0, y.y) * w.y + float3(z.xy, 0) * w.z) * 1.3); }
#endif
#ifdef SUGA
float resta = 1; float3 nS = n, meio = E.gira(E.anda(S, P, U1.y, S, U3.y, racha, ex, nS), cima, giro);
#endif
float3 p = E.gira(E.anda(p0, P, U1.y, S, U3.y, racha, ex, n), cima, giro);
#ifdef SUGA
p -= meio; meio = E.traga(meio, poco, suga, U3.y, resta); p = meio + p * resta; // no final do Raff os pedaços caem na massa dele. poco = onde ela está, em raios da lua
#endif
Vai = (p - p0).xzy * ASTRO; n = E.gira(n, cima, giro);
#if !VERTEXSHADER
float3 L = normalize(float3(-0.8, 0.3, 0.52)), V = normalize((WSDemote(Olho) - WSDemote(Centro)).xzy / ASTRO - p), pu = p / max(length(p), 0.01); float NL = dot(n, L), d = E.frente(q), foi = K.sv(0, 0.4, racha * 3.6 - d), rug = E.fb(q * 14);
float3 luzes = float3(0.45, 0.3, 1) * fogo * 5 / (0.35 + dot(p, p)) * (saturate(dot(n, -pu)) + 0.12) + float3(0.62, 0.5, 1) * raios * (0.12 + saturate(dot(n, normalize(float3(0.3, 0.45, 0.84))))) * 1.3;
if (dentro < 0.5)
{
	float3 Lq = E.gira(L, cima, -giro); float sobe = dot(q, Lq), sombra = 1; const float ALTO = 0.0113254 * 2.2; // a mesma sombra das crateras de lua.hlsl
	if (ex <= 0 && sobe > -0.12 && sobe < 0.55)
	{
		float3 A = normalize(Lq - q * sobe); float inclina = sobe / sqrt(1 - sobe * sobe), k = 0.005;
		for (int i = 0; i < 10; i++) { float alt = (tFn.SampleLevel(tFnSampler, E.mapa(normalize(q + A * k)), 0).b - rel.b) * ALTO - k * inclina - k * k * 0.5; sombra = min(sombra, 1 - saturate(alt / (k * 0.07) + 0.15)); k *= 1.42; }
	}
	float luz = saturate(NL), cheia = luz / (luz + saturate(dot(n, V)) + 0.08) * 1.5, R = 0.02 + 0.34 * racha * racha, mira = d + (rug - 0.5) * 0.2, bateu = step(0.001, racha); solo = pow(max(solo, 0), 1.75) * float3(1.02, 1, 0.96);
	float vidro = (1 - K.sv(R * 0.4, R, mira)) * bateu, tosta = max((1 - K.sv(R, R * 2 + 0.08, mira)) * bateu, foi * racha * 0.6 * (1 - K.sv(0, 0.07, bP))); solo *= 1 - 0.75 * tosta;
	c = solo * (lerp(luz, cheia, 0.55) * sombra * K.sv(-0.1, 0.06, ex > 0 ? NL : sobe) * 2.5 + luzes) + float3(0.006, 0.009, 0.016) * (1 - K.sv(0, 0.3, e));
	float larg = foi * (0.004 + 0.032 * racha), x = bP * (0.35 + 1.3 * rug), y = bS * (0.4 + 1.2 * rug), fio = pow(1 - abs(2 * E.n3(q * 11 + rug * 1.5) - 1), 22) * K.sv(0.1, 0.9, racha);
	float h = max(1 - smoothstep(larg * 0.2, larg + 1e-4, x), (1 - smoothstep(0, larg * 0.45 + 1e-4, y)) * 0.8 * K.sv(0.15, 0.7, racha)); h = max(h, fio * 0.75) * foi; h = max(h, vidro * (0.6 + 0.4 * E.n3(q * 26 + t * 1.5)));
	float corre = 0.65 + 0.35 * sin(t * 23 + rug * 40) + 0.5 * raios; // a eletricidade pulsa pelas fendas
	c += (E.calor(h * 0.95) * corre + float3(0.3, 0.1, 1) * (exp(-x / (larg * 2.6 + 1e-3)) * foi * 0.4 + tosta * 0.12 * racha)) * exp(-e * 0.55) + E.calor((0.72 - bS * 7 - (1 - rug) * 0.25) * K.sv(0, 0.1, e) * exp(-e * 0.45));
}
else // por dentro: pedra cinza, acesa só onde a eletricidade ainda corre
{
	float mancha = E.fb(p0 * 7 + 3), fundo = saturate((0.985 - r) * 2.5), quente = fundo * exp(-e * (0.18 + 0.3 * U3.y)) * 0.85 + 0.4 * foi * racha * (1 - K.sv(0, 0.8, ex)), veio = pow(1 - abs(2 * E.n3(p0 * 9 + mancha) - 1), 9);
	float3 pedra = dot(E.rocha(tA, tASampler, p0 * 2.3, w), 0.333) * float3(0.95, 0.94, 1) * lerp(1, 0.55, saturate(fundo * 2)); float fresta = step(ex, 0.001);
	c = pedra * (K.sv(-0.02, 0.9, NL) * 2.4 * (1 - fresta) + 0.012 + luzes) + E.calor(saturate(veio * 0.8 + mancha * 0.4 - (0.9 - quente)) * (0.35 + 0.65 * quente)) * (0.8 + 0.2 * sin(t * 17 + mancha * 20)) * lerp(1, foi, fresta);
}
#ifdef SUGA
float3 ao = poco - p; c += (dentro < 0.5 ? 0.35 : 0.2) * float3(0.05, 0.09, 1) * (0.3 + 2 * suga) * saturate(dot(n, normalize(ao)) * 0.8 + 0.2) / (0.35 + dot(ao, ao)) + float3(0.05, 0.08, 0.9) * (1 - resta) * 1.5; // verde e azul trocados: a linha de baixo destroca
#endif
c = min(lerp(c, c.xzy, verde), 9); // na cena do Raff a eletricidade fica verde: o cinza da pedra não muda
#endif
return c;

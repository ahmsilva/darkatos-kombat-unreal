// Marte se partindo no final do Raff. Usa os pedaços da Terra (Ferramentas/cenas/terra.mjs) com o chão de marte.hlsl: racha a partir de onde a esfera encosta, estoura e, com suga de 0 a 1, cada pedaço cai em espiral no poço, que é a massa.
// eixo = o polo; roda = quanto o planeta já girou; poco = onde está a massa, em raios do planeta
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / ASTRO, P = float3(U0, U1.x), S = float3(U2, U3.x), cima = float3(0, 1, 0), n = normalize(Face.xzy), nS = n, c = 0, polo = normalize(eixo); float dentro = floor(U4.x), resta = 1; const float giro = 1.357; // gira os pedaços para a rachadura começar em +x
#if !VERTEXSHADER
float r = max(length(p0), 0.01), bS = max(0, frac(U4.x) - 0.1) / 4, bP = max(0, U4.y); float3 q = p0 / r, w = pow(abs(n), 4); w /= w.x + w.y + w.z; float e = E.hora(normalize(P), ex);
float3 q0 = E.gira(q, cima, giro), leste = normalize(cross(polo, float3(0.13, 0.2, 1))), qs = E.gira(float3(dot(q0, leste), dot(q0, polo), dot(q0, cross(polo, leste))), cima, -roda); // o mesmo ponto no mapa de marte.hlsl
float2 uv = E.mapa(qs), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x);
if (dentro < 0.5) { float3 m = E.gira(E.relevo(qs, tFn.SampleGrad(tFnSampler, uv, dx, dy).rg), cima, roda); n = E.gira(leste * m.x + polo * m.y + cross(polo, leste) * m.z, cima, -giro); } // o relevo volta do mapa para o pedaço
if (dentro > 0.5) { float3 k = p0 * 2.3, x = tAn.Sample(tAnSampler, k.yz).xyz * 2 - 1, y = tAn.Sample(tAnSampler, k.xz).xyz * 2 - 1, z = tAn.Sample(tAnSampler, k.xy).xyz * 2 - 1; n = normalize(n + (float3(0, x.xy) * w.x + float3(y.x, 0, y.y) * w.y + float3(z.xy, 0) * w.z) * 1.3); }
#endif
float3 meio = E.gira(E.anda(S, P, U1.y, S, U3.y, racha, ex, nS), cima, giro), p = E.gira(E.anda(p0, P, U1.y, S, U3.y, racha, ex, n), cima, giro) - meio; n = E.gira(n, cima, giro);
meio = E.traga(meio, poco, suga, U3.y, resta); p = meio + p * resta; Vai = (p - p0).xzy * ASTRO;
#if !VERTEXSHADER
float3 L = normalize(float3(-0.8, 0.3, 0.52)), V = normalize((WSDemote(Olho) - WSDemote(Centro)).xzy / ASTRO - p), pu = p / max(length(p), 0.01), ao = poco - p; float NL = dot(n, L), NV = saturate(dot(n, V)), d = E.frente(q), foi = K.sv(0, 0.4, racha * 3.6 - d), rug = E.fb(q * 14);
float3 luzes = float3(0.08, 1, 0.12) * (fogo * 5 / (0.35 + dot(p, p)) * (saturate(dot(n, -pu)) + 0.12) + (0.5 + 2.2 * suga) * saturate(dot(n, normalize(ao)) * 0.8 + 0.2) / (0.35 + dot(ao, ao)));
if (dentro < 0.5)
{
	float3 solo = E.marte(tF.SampleGrad(tFSampler, uv, dx, dy).r, qs); float R = 0.03 + 0.3 * racha * racha, mira = d + (rug - 0.5) * 0.2, vidro = (1 - K.sv(R * 0.4, R, mira)) * step(0.001, racha), tosta = max((1 - K.sv(R, R * 2 + 0.1, mira)) * step(0.001, racha), foi * racha * 0.6 * (1 - K.sv(0, 0.07, bP))); solo *= 1 - 0.72 * tosta;
	c = solo * (saturate(NL) * 2.3 + 0.012 + luzes * 1.6) + float3(0.95, 0.5, 0.26) * pow(1 - NV, 3.4) * K.sv(-0.2, 0.5, NL) * 0.3 * (1 - K.sv(0, 0.4, e));
	float larg = foi * (0.004 + 0.034 * racha), x = bP * (0.35 + 1.3 * rug), y = bS * (0.4 + 1.2 * rug), fio = pow(1 - abs(2 * E.n3(q * 11 + rug * 1.5) - 1), 22) * K.sv(0.1, 0.9, racha);
	float h = max(1 - smoothstep(larg * 0.2, larg + 1e-4, x), (1 - smoothstep(0, larg * 0.45 + 1e-4, y)) * 0.8 * K.sv(0.15, 0.7, racha)); h = max(h, fio * 0.75) * foi; h = max(h, vidro * (0.6 + 0.4 * E.n3(q * 26 + t * 1.5)));
	c += (E.calor(h * 0.97).xzy * (0.75 + 0.25 * sin(t * 13 + rug * 40)) + float3(0.1, 1, 0.15) * (exp(-x / (larg * 2.6 + 1e-3)) * foi * 0.45 + tosta * 0.14 * racha)) * exp(-e * 0.45) + E.calor((0.74 - bS * 7 - (1 - rug) * 0.25) * K.sv(0, 0.1, e) * exp(-e * 0.35)).xzy;
}
else // por dentro: rocha avermelhada, em camadas, com a energia dele correndo pelos veios
{
	float mancha = E.fb(p0 * 7 + 3), fundo = saturate((0.985 - r) * 2.2), quente = fundo * exp(-e * (0.14 + 0.25 * U3.y)) * 0.9 + 0.4 * foi * racha * (1 - K.sv(0, 0.8, ex)), veio = pow(1 - abs(2 * E.n3(p0 * 9 + mancha) - 1), 9), camada = 0.7 + 0.6 * E.n3(float3(r * 30 + mancha * 3, 1, 1)), fresta = step(ex, 0.001);
	float3 pedra = dot(E.rocha(tA, tASampler, p0 * 2.3, w), 0.333) * float3(1.5, 0.78, 0.5) * camada;
	c = pedra * (K.sv(-0.02, 0.9, NL) * 2.3 * (1 - fresta) + 0.012 + luzes) + E.calor(saturate(veio * 0.8 + mancha * 0.4 - (0.9 - quente)) * (0.35 + 0.65 * quente)).xzy * (0.8 + 0.2 * sin(t * 17 + mancha * 20)) * lerp(1, foi, fresta);
}
c = min(c + float3(0.05, 0.9, 0.08) * (1 - resta) * 1.5, 9); // perto da massa, acende antes de sumir
#endif
return c;

// A Terra das cenas finais: inteira, rachando e em pedaços. O que cada U guarda está em Ferramentas/cenas/terra.mjs. racha = 0 a 1 antes da explosão; ex = segundos depois dela
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / ASTRO, P = float3(U0, U1.x), S = float3(U2, U3.x), cima = float3(0, 1, 0), n = normalize(Face.xzy), c = 0; float dentro = floor(U4.x);
#if !VERTEXSHADER
float r = length(p0), bS = max(0, frac(U4.x) - 0.1) / 4, bP = max(0, U4.y), nuvem = 0; float3 q = p0 / r, w = pow(abs(n), 4); w /= w.x + w.y + w.z; float4 cor = 0, rel = 0;
float2 uv = E.mapa(q), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); // sem isso aparece um risco onde o mapa dá a volta
float e = E.hora(normalize(P), ex);
if (dentro < 0.5) { cor = tF.SampleGrad(tFSampler, uv, dx, dy); rel = tFn.SampleGrad(tFnSampler, uv, dx, dy); nuvem = tF.SampleGrad(tFSampler, uv + float2(t * 0.0006, 0), dx, dy).a; n = normalize(lerp(E.relevo(q, rel.xy), q, nuvem)); }
else { float3 k = p0 * 2.3, x = tAn.Sample(tAnSampler, k.yz).xyz * 2 - 1, y = tAn.Sample(tAnSampler, k.xz).xyz * 2 - 1, z = tAn.Sample(tAnSampler, k.xy).xyz * 2 - 1; n = normalize(n + (float3(0, x.xy) * w.x + float3(y.x, 0, y.y) * w.y + float3(z.xy, 0) * w.z) * 1.3); }
#endif
float3 p = E.gira(E.anda(p0, P, U1.y, S, U3.y, racha, ex, n), cima, giro); Vai = (p - p0).xzy * ASTRO; n = E.gira(n, cima, giro);
#if !VERTEXSHADER
float3 L = E.sol(), V = normalize((WSDemote(Olho) - WSDemote(Centro)).xzy / ASTRO - p), pu = p / max(length(p), 0.01); float NL = dot(n, L), NV = saturate(dot(n, V)), d = E.frente(q), chega = racha * 3.6 - d, foi = K.sv(0, 0.4, chega), rug = E.fb(q * 14);
float3 fogoL = float3(1, 0.36, 0.09) * fogo * 5 / (0.35 + dot(p, p)) * (saturate(dot(n, -pu)) + 0.12); // a bola de fogo ilumina os pedaços por trás
if (dentro < 0.5) // superfície: mapas da NASA
{
	float mar = rel.b, mira = d + (rug - 0.5) * 0.16, R = 0.03 + 0.36 * racha * racha, bateu = step(0.001, racha), derrete = (1 - K.sv(R * 0.5, R, mira)) * bateu, tosta = (1 - K.sv(R, R * 2 + 0.05, mira)) * bateu;
	nuvem *= 1 - max(1 - K.sv(R, R * 2.6 + 0.1, mira), 0) * bateu; nuvem *= 1 - K.sv(0, 0.4, e); // o sopro abre as nuvens
	float dia = K.sv(-0.06, 0.3, NL) * saturate(NL * 0.85 + 0.15), sombra = tF.SampleGrad(tFSampler, uv + float2(t * 0.0006 - 0.0016, 0.0012), dx, dy).a * (1 - nuvem) * 0.45 * (1 - K.sv(0, 0.3, e));
	float3 poente = lerp(float3(1, 0.42, 0.2), 1, K.sv(0, 0.3, NL)), solo = cor.rgb * lerp(1.25, 0.8, mar) + mar * float3(0.001, 0.006, 0.014); solo *= 0.88 + 0.24 * E.n3(q * 90);
	float queima = saturate(max(tosta * 0.95, foi * (0.35 * racha + 0.75 * (1 - K.sv(0, 0.05 + 0.08 * racha, bP + (rug - 0.5) * 0.05))))); queima = max(queima, K.sv(0.1, 0.9, e * 0.9 - bS * 5 + (rug - 0.5) * 1.2)); mar *= 1 - queima; solo = lerp(solo, float3(0.03, 0.02, 0.016) * (0.4 + 1.2 * rug), queima);
	float3 H = normalize(L + V); float brilho = pow(saturate(dot(n, H)), 160) * 1.6 + pow(saturate(dot(n, H)), 18) * 0.1;
	c = (lerp(solo * (1 - sombra), 0.52, nuvem * 0.95) * 2.1 + brilho * mar * (1 - nuvem) * float3(1, 0.86, 0.66)) * dia * poente;
	c += (1 - mar) * (1 - queima) * (1 - nuvem) * K.sv(0.1, -0.12, NL) * pow(E.n3(q * 170), 5) * K.sv(0.45, 0.7, E.n3(q * 19)) * float3(1, 0.5, 0.18) * 1.4; // cidades acesas do lado escuro
	float ar = K.sv(-0.25, 0.35, dot(pu, L)) * (1 - K.sv(0, 0.3, e)); c += lerp(float3(0.1, 0.26, 0.62), float3(0.9, 0.22, 0.05), foi * racha * 0.8) * (0.035 + 0.85 * pow(1 - saturate(dot(pu, V)), 3.2)) * ar; // o ar, mais grosso perto da beira
	float larg = foi * (0.004 + 0.03 * racha), x = bP * (0.35 + 1.3 * rug), y = bS * (0.4 + 1.2 * rug), fio = pow(1 - abs(2 * E.n3(q * 11 + rug * 1.5) - 1), 22) * K.sv(0.2, 1, racha);
	float h = max(1 - smoothstep(larg * 0.2, larg + 1e-4, x), (1 - smoothstep(0, larg * 0.45 + 1e-4, y)) * 0.8 * K.sv(0.15, 0.7, racha)); h = max(h, fio * 0.6) * foi; float halo = exp(-x / (larg * 2.6 + 1e-3)) * foi;
	h = max(h, derrete * (0.72 + 0.35 * E.n3(q * 26 + t * 0.4))); float vivo = 0.93 + 0.07 * sin(t * 6 + rug * 30), esfria = exp(-e * 0.55);
	c += (E.calor(h * 0.95) * vivo + float3(1, 0.16, 0.02) * (halo * 0.35 + tosta * 0.25 * racha + foi * K.sv(0.55, 1, racha) * 0.3 * rug)) * esfria;
	c += E.calor((0.72 - bS * 7 - (1 - rug) * 0.25) * K.sv(0, 0.1, e) * exp(-e * 0.28)); // beira de cada pedaço em brasa
	c += solo * fogoL;
}
else // por dentro: rocha escura em cima, cada vez mais quente para o centro
{
	float3 k = p0 * 2.3; float mancha = E.fb(p0 * 7 + 3), fundo = saturate((0.985 - r) * 2.5), camadas = 0.8 + 0.4 * E.n3(float3(r * 46 + mancha * 3, 1, 1)), veio = E.rocha(tLe, tLeSampler, p0 * 1.7, w).r;
	float3 pedra = E.rocha(tA, tASampler, k, w) * lerp(float3(0.62, 0.5, 0.4), float3(0.3, 0.25, 0.24), saturate(fundo * 2)) * camadas;
	float quente = fundo * exp(-e * (0.07 + 0.17 * U3.y)) + 0.45 * foi * racha * (1 - K.sv(0, 0.8, ex)), h = saturate((veio * 0.75 + mancha * 0.45 - (0.95 - quente)) / 0.5) * (0.3 + 0.65 * quente); h = max(h, K.sv(0.62, 1.15, quente + (mancha - 0.5) * 0.45) * 0.95);
	float fresta = step(ex, 0.001); c = pedra * (K.sv(-0.02, 0.9, NL) * 2.3 * (1 - fresta) + 0.012 + fogoL) * lerp(1, 0.35, saturate(quente)); c += E.calor(h) * (0.95 + 0.05 * sin(t * 5 + mancha * 20)) * lerp(1, foi, fresta);
}
c = min(c, 9);
#endif
return c;
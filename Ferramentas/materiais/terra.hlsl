// A Terra das cenas finais: inteira, rachando e em pedaços. O que cada U guarda está em Ferramentas/cenas/terra.mjs. racha = 0 a 1 antes da explosão; ex = segundos depois dela; sai = força do raio do Dedos no furo por onde ele sai; inteira = 1 no Fim do Mundo: continentes, mar e nuvens duram até o fim; golpe = 0 a 1, o clarão que deixa o planeta em silhueta antes de a crosta se soltar
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / ASTRO, P = float3(U0, U1.x), S = float3(U2, U3.x), cima = float3(0, 1, 0), n = normalize(Face.xzy), c = 0; float dentro = floor(U4.x);
#if !VERTEXSHADER
float r = length(p0), bS = max(0, frac(U4.x) - 0.1) / 4, bP = max(0, U4.y), nuvem = 0, relevoN = 1, sombra = 0; float3 q = p0 / r, w = pow(abs(n), 4); w /= w.x + w.y + w.z; float4 cor = 0, rel = 0;
float2 uv = E.mapa(q), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); // sem isso aparece um risco onde o mapa dá a volta
float e = E.hora(normalize(P), ex);
float pe = max(length(dx), length(dy)) * 6.28318; // quanto do planeta cabe num ponto da tela, em radianos: o detalhe miúdo só aparece de perto, senão cintila
if (dentro < 0.5)
{
	cor.rgb = tC.SampleGrad(tCSampler, uv, dx, dy).rgb; rel = tFn.SampleGrad(tFnSampler, uv, dx, dy);
	float3 Ls = E.gira(E.sol(), cima, -giro), leste = normalize(float3(q.z, 0, -q.x) + float3(1e-5, 0, 0)), qn = E.gira(q, cima, t * 0.00377); float2 anda = uv + float2(t * 0.0006, 0), praLuz = float2(dot(Ls, leste) / max(sqrt(saturate(1 - q.y * q.y)), 0.2), -dot(Ls, cross(q, leste))) * 0.0011; // as nuvens têm corpo: clareiam do lado do sol e fazem sombra no chão
	float crua = tF.SampleGrad(tFSampler, anda, dx, dy).a, naLuz = tF.SampleGrad(tFSampler, anda + praLuz, dx, dy).a; sombra = tF.SampleGrad(tFSampler, anda + praLuz * 1.7, dx, dy).a;
	float fino = lerp(0.5, E.fb(qn * 150 + E.fb(qn * 46) * 2.5), 1 - K.sv(0.0016, 0.007, pe)); nuvem = saturate(crua + (fino - 0.5) * 4.2 * crua * (1 - crua)); relevoN = clamp(0.86 + (crua - naLuz) * 1.5 + (fino - 0.5) * 0.5, 0.5, 1.25);
	n = normalize(lerp(E.relevo(q, rel.xy), q, nuvem));
}
else { float3 k = p0 * 2.3, x = tAn.Sample(tAnSampler, k.yz).xyz * 2 - 1, y = tAn.Sample(tAnSampler, k.xz).xyz * 2 - 1, z = tAn.Sample(tAnSampler, k.xy).xyz * 2 - 1; n = normalize(n + (float3(0, x.xy) * w.x + float3(y.x, 0, y.y) * w.y + float3(z.xy, 0) * w.z) * 1.3); }
#endif
float3 p = E.gira(E.anda(p0, P, U1.y, S, U3.y, racha, ex, n), cima, giro) + inteira * E.abre(P, U1.y, ex, giro); Vai = (p - p0).xzy * ASTRO; n = E.gira(n, cima, giro);
#if !VERTEXSHADER
float3 L = E.sol(), V = normalize((WSDemote(Olho) - WSDemote(Centro)).xzy / ASTRO - p), pu = p / max(length(p), 0.01); float NL = dot(n, L), NV = saturate(dot(n, V)), d = E.frente(q), ds = 3.14159 - d, chega = max(racha * 3.6 - d, sai * racha * 2.6 - ds), foi = K.sv(0, 0.4, chega), rug = E.fb(q * 14);
float3 fogoL = float3(1, 0.36, 0.09) * max(fogo, 0.3 * K.sv(0, 1, ex)) * 5 / (0.35 + dot(p, p)) * (saturate(dot(n, -pu)) + 0.12); // a bola de fogo ilumina os pedaços por trás; quando ela acaba, fica a luz do núcleo
if (dentro < 0.5) // superfície: mapas da NASA
{
	float mar = rel.b, mira = d + (rug - 0.5) * 0.16, R = 0.03 + 0.36 * racha * racha, bateu = step(0.001, racha), derrete = (1 - K.sv(R * 0.5, R, mira)) * bateu, tosta = (1 - K.sv(R, R * 2 + 0.05, mira)) * bateu, Rs = sai * (0.06 + 0.3 * racha * racha), miraS = ds + (rug - 0.5) * 0.16, furou = step(0.01, sai); // o furo de entrada e o de saída
	derrete = max(derrete, (1 - K.sv(Rs * 0.5, Rs + 1e-3, miraS)) * furou); tosta = max(tosta, (1 - K.sv(Rs, Rs * 2 + 0.05, miraS)) * furou);
	nuvem *= 1 - max(1 - K.sv(R, R * 2.6 + 0.1, mira), 0) * bateu; nuvem *= 1 - K.sv(0, lerp(0.4, 1.4, inteira), e); // o sopro abre as nuvens
	float dia = K.sv(-0.06, 0.3, NL) * saturate(NL * 0.85 + 0.15); sombra *= (1 - nuvem) * 0.6 * (1 - K.sv(0, 0.3, e));
	float3 poente = lerp(float3(1, 0.42, 0.2), 1, K.sv(0, 0.3, NL)), solo = cor.rgb * lerp(1.25, 0.8, mar) + mar * float3(0.001, 0.006, 0.014); solo *= 0.88 + 0.24 * E.n3(q * 90); solo *= 1 + (E.fb(q * 420 + 9) - 0.5) * lerp(0.75, 0.25, mar) * (1 - K.sv(0.0007, 0.003, pe));
	float queima = saturate(max(tosta * 0.95, foi * (lerp(0.35, 0.10, inteira) * racha + 0.75 * (1 - K.sv(0, 0.05 + 0.08 * racha, bP + (rug - 0.5) * 0.05))))); queima = max(queima, K.sv(0.1, 0.9, lerp(e * 0.9, min(e * 0.25, 0.5), inteira) - bS * 5 + (rug - 0.5) * 1.2)); float vapor = mar * inteira * K.sv(-0.35, 0.05, chega) * lerp(1, 0.35, K.sv(0.3, 1.6, chega)) * K.sv(0.36, 0.62, E.fb(q * 24 + float3(0, t * 0.25, 0))) * (1 - K.sv(0.2, 2.2, e)); mar *= 1 - queima; solo = lerp(solo, float3(0.03, 0.02, 0.016) * (0.4 + 1.2 * rug), queima * lerp(1, 0.3, inteira)); // vapor: o oceano ferve na frente da rachadura
	float3 H = normalize(L + V); float brilho = pow(saturate(dot(n, H)), 160) * 1.6 + pow(saturate(dot(n, H)), 18) * 0.1; brilho *= 0.55 + 0.9 * E.fb(q * 38 + 4); // o vento risca o espelho do mar
	c = (lerp(solo * (1 - sombra), 0.52 * relevoN, max(nuvem * 0.95, vapor * 0.85)) * 2.1 + brilho * mar * (1 - nuvem) * (1 - vapor) * float3(1, 0.86, 0.66)) * dia * poente;
	c += (1 - mar) * (1 - queima) * (1 - nuvem) * K.sv(0.1, -0.12, NL) * (pow(E.n3(q * 170), 5) + pow(E.n3(q * 390), 6) * 1.8) * K.sv(0.42, 0.68, E.fb(q * 15 + 6)) * (1 - 0.8 * K.sv(0.16, 0.34, cor.r)) * float3(1, 0.52, 0.2) * 1.8 * (1 - inteira * K.sv(-0.55, -0.35, chega + (E.n3(q * 34) - 0.5) * 0.35)); // cidades acesas do lado escuro: apagam em blocos, logo antes de a rachadura chegar
	float ar = K.sv(-0.25, 0.35, dot(pu, L)) * (1 - K.sv(0, lerp(0.3, 1.2, inteira), e)); c += lerp(float3(0.1, 0.26, 0.62), float3(0.9, 0.22, 0.05), foi * racha * lerp(0.8, 0.25, inteira)) * (0.035 + 0.85 * pow(1 - saturate(dot(pu, V)), 3.2)) * ar; // o ar, mais grosso perto da beira
	c *= 1 - 0.55 * golpe;
	float larg = foi * (0.004 + 0.03 * racha), x = bP * (0.35 + 1.3 * rug), y = bS * (0.4 + 1.2 * rug), fio = pow(1 - abs(2 * E.n3(q * 11 + rug * 1.5) - 1), 22) * K.sv(0.2, 1, racha);
	float h = max(1 - smoothstep(larg * 0.2, larg + 1e-4, x), (1 - smoothstep(0, larg * 0.45 + 1e-4, y)) * lerp(0.8, 0.3, inteira) * K.sv(0.15, 0.7, racha)); h = max(h, fio * lerp(0.6, 0.35, inteira)) * foi; float halo = exp(-x / (larg * lerp(2.6, 1.1, inteira) + 1e-3)) * foi;
	h = max(h, derrete * (0.6 + 0.42 * pow(1 - abs(2 * E.n3(q * 38 + rug * 2.5 + t * 0.35) - 1), 2.5) + 0.2 * E.n3(q * 26 + t * 0.4))); float vivo = 0.93 + 0.07 * sin(t * 6 + rug * 30), esfria = exp(-e * lerp(0.55, 1.1, inteira));
	c += (E.calor(h * 0.95) * vivo + float3(1, 0.16, 0.02) * (halo * 0.35 + tosta * 0.25 * racha + foi * K.sv(0.55, 1, racha) * lerp(0.3, 0.08, inteira) * rug)) * esfria;
	c += E.calor((0.72 - bS * 7 - (1 - rug) * 0.25) * K.sv(0, 0.1, e) * exp(-e * lerp(0.28, 0.6, inteira))); // beira de cada pedaço em brasa
	{ float vez = frac(t * 0.62), longe = (ds - vez * 3.3 + (rug - 0.5) * 0.05) / (0.018 + 0.03 * vez), pulso = exp(-longe * longe) * (1 - vez) * sai; c += (float3(1, 0.5, 0.2) * 0.55 + c * 1.2) * pulso; } // o abalo do raio saindo dá a volta no planeta
	c += solo * fogoL * lerp(1, 0.4, inteira);
}
else // por dentro: rocha escura em cima, cada vez mais quente para o centro
{
	float3 k = p0 * 2.3; float mancha = E.fb(p0 * 7 + 3), fundo = saturate((0.985 - r) * 2.5), camadas = 0.8 + 0.4 * E.n3(float3(r * 46 + mancha * 3, 1, 1)), veio = E.rocha(tLe, tLeSampler, p0 * 1.7, w).r;
	float3 pedra = E.rocha(tA, tASampler, k, w) * lerp(float3(0.62, 0.5, 0.4), float3(0.3, 0.25, 0.24), saturate(fundo * 2)) * camadas * lerp(1, 0.5, inteira);
	float quente = fundo * exp(-e * (0.07 + 0.17 * U3.y)) + 0.45 * foi * racha * (1 - K.sv(0, 0.8, ex)), h = saturate((veio * 0.75 + mancha * 0.45 - (0.95 - quente)) / 0.5) * (0.3 + 0.65 * quente); h = max(h, K.sv(0.62, 1.15, quente + (mancha - 0.5) * 0.45) * 0.95);
	float fresta = step(ex, 0.001); c = pedra * (K.sv(-0.02, 0.9, NL) * 2.3 * (1 - fresta) + 0.012 + fogoL) * lerp(1, 0.35, saturate(quente)); c += E.calor(h) * (0.95 + 0.05 * sin(t * 5 + mancha * 20)) * lerp(1, foi, fresta);
}
c = min(c, 9);
#endif
return c;
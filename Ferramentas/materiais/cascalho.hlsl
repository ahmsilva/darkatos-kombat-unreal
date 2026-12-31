// pedras soltas: brotam das rachaduras, disparam na explosão deixando um borrão de velocidade e esfriam girando. U0 e U1.x = meio de cada uma, U1.y = sorte
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / ASTRO, C = float3(U0, U1.x), cima = float3(0, 1, 0), n = normalize(Face.xzy); float s = U1.y, s2 = frac(s * 37.7), s3 = frac(s * 91.3);
float3 h = float3(s2, s3, frac(s * 153.1)) - 0.5, q = normalize(C), dir = normalize(q + h * 0.7), eixo = normalize(h.zxy + 0.02); float e = E.hora(q, ex), d = E.frente(q), foi = K.sv(0, 0.5, racha * 3.6 - d) * racha * racha;
#ifdef LUA
const float freia = 1.7;
#else
const float freia = 0.9; // na Terra as pedras também andam devagar
#endif
float v = (0.35 + 2.9 * s * s) * (1 - 0.75 * K.sv(0.8, 0.95, E.gira(dir, cima, giro).z)), g = 1 - exp(-e * freia), gira = (1 - exp(-e * 0.8)) * (1 + 7 * s2) + e * 0.4 * s3 + t * 0.6 * s2; // as que viriam para cima da câmera andam menos
float existe = max(saturate(e * 12), step(s3, 0.35) * foi); float3 x = E.gira(p0 - C, eixo, gira) * existe, m = E.gira(n, eixo, gira); x += dir * dot(x, dir) * min(6, v * exp(-e * freia) * 1.76 * freia * step(0.001, e));
float3 meio = E.gira(lerp(q * (1 + foi * (0.03 + 0.16 * s2)), C, saturate(ex * 8)) + dir * (v * g + e * 0.035 * v), cima, giro); x = E.gira(x, cima, giro);
#if defined(MARTE) || defined(SUGA)
float resta = 1; meio = E.traga(meio, poco, suga, s, resta); x *= resta; // as pedras também caem na massa do Raff
#endif
float3 p = meio + x; Vai = (p - p0).xzy * ASTRO; m = E.gira(m, cima, giro);
float quente = exp(-e * (0.22 + 0.9 * s2)) * (0.65 + 0.35 * s3), mancha = E.fb((p0 - C) * 70 + s * 50); float3 pu = p / max(length(p), 0.01), pedra = 
#ifdef LUA
	lerp(float3(0.15, 0.148, 0.145), float3(0.07, 0.07, 0.072), s3)
#else
	lerp(float3(0.16, 0.12, 0.1), float3(0.07, 0.06, 0.06), s3)
#endif
	 * (0.5 + mancha);
#ifdef MARTE
pedra *= float3(2.3, 1.05, 0.6);
#endif
float3 c = pedra * (K.sv(-0.02, 0.9, dot(m, E.sol())) * 2.2 + 0.015 + float3(1, 0.36, 0.09) * fogo * 5 / (0.35 + dot(p, p)) * (saturate(dot(m, -pu)) + 0.12)) + E.calor(saturate(quente * 0.95 - (1 - mancha) * 0.35 * (1 - quente)));
#ifdef LUA
c = pedra * 1.5 * (K.sv(-0.02, 0.9, dot(m, normalize(float3(-0.8, 0.3, 0.52)))) * 2.2 + 0.015 + float3(0.45, 0.3, 1) * fogo * 5 / (0.35 + dot(p, p)) * (saturate(dot(m, -pu)) + 0.12)) + E.calor(saturate(quente * 0.85 - (1 - mancha) * 0.45 * (1 - quente))); c = lerp(c, c.xzy, verde);
#endif
return min(c, 9);
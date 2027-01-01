// A pedra do Tengai Shinsei, no espaço e na arena. O relevo grande (crateras, fendas, cristas) vem do mapa T_Meteoro_N, feito por Ferramentas/cenas/meteoro.py; o grão vem das fotos de rocha, em três tamanhos contados em metros da pedra de 300 m.
// Nada aqui depende do tamanho dela na cena nem de que tomada é: por isso é a mesma pedra, com as mesmas crateras no mesmo lugar, do primeiro ao último plano.
// Onde = o meio dela, em cm; Raio = o raio, em cm; giro = quanto ela rodou; calor = a brasa das fendas, de 0 a 1; entrada = 0 a 1, o ar queimando o lado que vai na frente; rumo = para onde ela anda (x, y, z do Unreal)
#define TRI(t, s, k) (t.Sample(s, (k).yz).rgb * w.x + t.Sample(s, (k).xz).rgb * w.y + t.Sample(s, (k).xy).rgb * w.z)
float3 c0 = WSSubtractDemote(Lugar, WSPromote(Onde)) / max(Raio, 1.0), fora = normalize(c0); float cg = cos(giro), sg = sin(giro);
float3 q = float3(c0.x * cg + c0.y * sg, c0.y * cg - c0.x * sg, c0.z), d = normalize(q), m = q * 300.0; // m: metros na pedra
float2 uv = float2(atan2(d.z, d.x) / 6.2831853 + 0.5, 0.5 - asin(clamp(d.y, -1, 1)) / 3.14159265), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); // sem isso aparece um risco onde o mapa dá a volta
float4 M = tM.SampleGrad(tMSampler, uv, dx, dy); float fenda = M.b, oculto = M.a, ponto = max(length(ddx(m)), length(ddy(m))); // ponto: quantos metros da pedra cabem num ponto da tela
float3 leste = normalize(float3(-d.z, 0, d.x) + float3(1e-5, 0, 0)), norte = cross(leste, d) * -1; norte *= norte.y < 0 ? -1 : 1;
float2 inc = M.rg * 2 - 1; float3 n = normalize(d * sqrt(saturate(1 - dot(inc, inc))) + leste * inc.x + norte * inc.y);
float3 w = pow(abs(n), 4); w /= w.x + w.y + w.z;
// o grão: placas de 90 m, blocos de 15 m e, de perto, a pedra como a mão sente
float perto = 1 - K.sv(0.012, 0.06, ponto), medio = 1 - K.sv(0.25, 1.4, ponto);
float3 f1 = TRI(tA, tASampler, m / 88.0 + 0.13), f2 = TRI(tA, tASampler, m / 15.0 + 0.37), f3 = TRI(tA, tASampler, m / 2.7 + 0.71); float3 pesa = float3(0.30, 0.59, 0.11);
float g1 = dot(f1, pesa) / 0.11, g2 = lerp(1, dot(f2, pesa) / 0.11, medio), g3 = lerp(1, dot(f3, pesa) / 0.11, perto), grao = clamp(pow(g1, 0.75) * pow(g2, 0.9) * pow(g3, 0.8), 0.12, 3.2);
float3 a1 = TRI(tR, tRSampler, m / 15.0 + 0.37), a2 = TRI(tR, tRSampler, m / 2.7 + 0.71); oculto *= lerp(1, a1.r, 0.75 * medio) * lerp(1, a2.r, 0.8 * perto);
float3 e1 = TRI(tN, tNSampler, m / 88.0 + 0.13) * 2 - 1, e2 = TRI(tN, tNSampler, m / 15.0 + 0.37) * 2 - 1, e3 = TRI(tN, tNSampler, m / 2.7 + 0.71) * 2 - 1; float2 miudo = e1.xy * 0.5 + e2.xy * 0.95 * medio + e3.xy * 1.05 * perto;
n = normalize(n + leste * miudo.x + norte * miudo.y);
// a cor: rocha negra de condrito, com ferro oxidado nas partes altas e poeira clara nas covas
float ferro = K.sv(0.45, 0.95, frac(g1 * 0.5) + 0.35 * (oculto - 0.5)); float3 cor = lerp(float3(0.072, 0.066, 0.064), float3(0.115, 0.082, 0.062), ferro * 0.7); cor = lerp(cor, float3(0.120, 0.114, 0.108), 0.45 * (1 - oculto)) * grao;
cor *= lerp(1, 0.30, K.sv(0.03, 0.35, fenda)); // em volta da fenda a pedra é carvão
// o lado que vai na frente: a crosta derrete, escorre para trás e se solta em placas
float frente = dot(fora, normalize(rumo + float3(1e-5, 0, 0))), sopra = tR.Sample(tRSampler, float2(atan2(dot(fora, normalize(cross(rumo, float3(0.13, 0.9, 0.31)))), dot(fora, normalize(cross(rumo, cross(rumo, float3(0.13, 0.9, 0.31))))) ) * 2.2, frente * 0.9 + T * 0.35)).g;
float fundido = entrada * K.sv(-0.10, 0.95, frente + (g1 - 1) * 0.20 + (sopra - 0.5) * 0.55); cor = lerp(cor, cor * 0.35, saturate(fundido * 1.3));
Aspereza = saturate(lerp(0.93, 0.97, ferro) - 0.45 * fundido); Oclusao = saturate(oculto);
// a luz própria: a brasa do fundo das fendas, que respira, e a crosta em fusão
float respira = 0.86 + 0.14 * sin(T * 1.7 + g1 * 9.0) * sin(T * 0.9 + d.x * 7.0);
float mole = clamp(1.35 - grao, 0, 1); float h = saturate(fenda * (0.45 + 0.55 * fenda) * calor * respira * (0.72 + 0.40 * min(g2, 1.5))), quente = saturate(fundido * (0.36 + 0.62 * mole * mole + 0.55 * fenda) + 0.16 * entrada * pow(saturate(frente), 4)); // crosta escura boiando na pedra derretida
Brilho = E.calor(h * 0.92) + E.calor(quente * 0.88) * (0.35 + 0.65 * K.sv(0.25, 0.9, 1.35 - grao * 0.7)); Brilho = min(Brilho, 9.0);
Relevo = float3(n.x * cg - n.y * sg, n.y * cg + n.x * sg, n.z);
#undef TRI
return saturate(cor);

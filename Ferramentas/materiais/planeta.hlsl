// Os planetas do sistema solar vistos de longe. corA e corB = as cores; faixas = 1 gás em listras, 0 rocha em manchas; luz = para onde está o sol; bola = para onde está a massa do Raff
float3 n = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy, V = normalize((WSDemote(Olho) - WSDemote(Lugar)).xzy), q = E.gira(E.gira(n, float3(0, 0, 1), 0.3), float3(0, 1, 0), -t * 0.35); float NV = saturate(dot(n, V));
float torce = E.fb(q * float3(5, 11, 5) + sorte), lista = 0.5 + 0.5 * sin(q.y * 17 + (torce - 0.5) * 5 + sorte), mancha = K.sv(0.42, 0.6, E.fb(q * 3.4 + sorte)); float3 c = lerp(corA, corB, lerp(mancha, lista * 0.75, faixas)) * (0.72 + 0.55 * E.n3(q * 23 + sorte));
float NL = dot(n, normalize(luz + 1e-4)); c = c * (K.sv(-0.1, 0.9, NL) * 2.4 + 0.035) + corA * pow(1 - NV, 3) * K.sv(-0.2, 0.6, NL) * 0.7;
float d = length(bola) * 0.01; c += (corA * 0.6 + 0.12) * float3(0.1, 1.3, 0.16) * K.sv(-0.15, 1, dot(n, normalize(bola + 1e-4))) * 1.7 / (0.5 + d * d * 0.8); return min(c, 9);

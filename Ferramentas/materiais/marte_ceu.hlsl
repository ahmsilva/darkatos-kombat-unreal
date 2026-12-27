// O céu de Marte: poeira cor de ferrugem no horizonte e o escuro do espaço no alto. gira = quanto o Raff já virou o planeta, em radianos; vel = a pressa: com ela as nuvens e as estrelas viram riscos. bola = para onde está a massa de energia
float3 d = normalize(WSDemote(Lugar) - WSDemote(Centro)).xzy, s = E.gira(d, float3(1, 0, 0), -gira); float an = atan2(s.y, -s.z), lado = s.x, estica = 1 / (1 + vel * 16), h = d.y;
float3 sol = E.gira(normalize(float3(-0.62, 0.42, -0.55)), float3(1, 0, 0), gira), v = normalize(bola + 1e-4); float ao = saturate(dot(d, sol)), dia = K.sv(-0.25, 0.25, sol.y);
float3 c = lerp(float3(0.52, 0.245, 0.115), float3(0.055, 0.032, 0.035), pow(saturate(h * 1.5 + 0.02), 0.55)) * (0.3 + 0.7 * dia);
float fio = E.fb(float3(lado * 11, an * 5 * estica, 3)) * 0.65 + E.n3(float3(lado * 34, an * 14 * estica, 9)) * 0.35; c *= 0.72 + 0.6 * fio; c += float3(0.42, 0.2, 0.1) * K.sv(0.52, 0.8, fio) * K.sv(0.75, 0.05, h) * (0.35 + 0.65 * dia) * 0.7; // nuvens finas de poeira
float2 g = float2(lado * 75, an * 75 * estica), i = floor(g), f = frac(g) - 0.5; float sorte = E.h3(float3(i, 5)); c += step(0.94, sorte) * (1 - K.sv(0, 0.2, length(f))) * K.sv(0.12, 0.6, h) * float3(0.9, 0.95, 1.1) * (0.35 + 0.5 * vel);
c += float3(0.75, 0.82, 1) * (pow(ao, 60) * 0.7 + pow(ao, 9) * 0.12) + float3(9, 8.4, 7.6) * K.sv(0.99965, 0.9998, ao); // lá o sol é pequeno e azulado em volta
float perto = saturate(dot(d, v)), nasceu = K.sv(-130, 120, bola.y); c += float3(0.05, 0.75, 0.09) * (pow(perto, 5) * 0.5 + pow(perto, 1.6) * 0.16) * nasceu * (0.8 + 0.4 * fio); // a massa tinge a poeira em volta
return min(c, 9);

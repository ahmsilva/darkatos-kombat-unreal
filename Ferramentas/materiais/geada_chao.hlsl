// o chão e o capim por onde o sopro passou. Raio > 0: mancha redonda em volta de Boca; Raio = 0: o cone que sai de Boca (metros) no rumo Rumo e já chegou a Avanca metros. Cobre = geada, Molha = terra escura que fica quando ela derrete
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
float3 P = WSDemote(Lugar) * 0.01, l = P - Boca; float ao = dot(l, Rumo), mancha = RF(P.xy * 0.9) * 0.6 + RF(P.xy * 3.1 + 5) * 0.4;
float redonda = length(l) / max(Raio, 0.01), cone = length(l - Rumo * ao) / max(ao * 0.24 + 0.3, 0.05), k = Raio > 0 ? 1 - K.sv(0.35, 1.05, redonda + (mancha - 0.5) * 0.7) : (1 - K.sv(0.5, 1.12, cone + (mancha - 0.5) * 0.8)) * K.sv(0.4, 2, ao) * (1 - K.sv(Avanca - 2.5, Avanca, ao + (mancha - 0.5) * 2));
float3 g = tF.Sample(tFSampler, P.xy * 0.62).rgb, f = tF.Sample(tFSampler, P.yx * 1.9 + 0.3).rgb; float alto = g.g * 0.6 + f.g * 0.4;
float cresce = k * Cobre * 1.5 - g.r * 0.45, gelo = K.sv(0, 0.3, cresce) * saturate(0.3 + 0.75 * alto + 0.25 * f.b), agua = K.sv(0.1, 0.6, k) * Molha * 0.45;
Alfa = saturate(max(gelo * 0.9, agua)); float qual = saturate(gelo * 0.9 / max(Alfa, 1e-3)); Aspereza = lerp(0.3, lerp(0.7, 0.38, alto), qual);
#undef RF
return lerp(float3(0.035, 0.028, 0.022), lerp(float3(0.46, 0.58, 0.67), float3(0.86, 0.91, 0.95), saturate(alto * 1.2)), qual);

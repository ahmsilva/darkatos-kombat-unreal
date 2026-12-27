// (com PEDACO: as rochas soltas no ar. ANTES define p e n no espaço da própria pedra, para a textura girar com ela, e baixo = altura do rumo da face no mundo)
// montanhas queimadas: a mesma rocha, sem mato, coberta de fuligem, com lava escorrendo do alto e brasa nas frestas. ANTES define p (metros, y para cima) e n
float3 w = pow(abs(n), float3(5.0, 5.0, 5.0)); w /= w.x + w.y + w.z; float3 tp = p * Escala;
float3 foto = tA.Sample(tASampler, tp.zy * float2(1.0, -1.0)).rgb * w.x + tA.Sample(tASampler, tp.xz).rgb * w.y + tA.Sample(tASampler, tp.xy * float2(1.0, -1.0)).rgb * w.z;
float s = abs(n.x) > abs(n.z) ? p.z : p.x, alto = max(p.y, 0.0), parede = 1.0 - K.sv(0.72, 0.95, n.y); float2 e = float2(s, p.y) / Tam;
float fuligem = FM.fb(float2(p.x + p.z, p.y * 0.8) * 0.035 / Tam); float3 cor = lerp(foto, float3(1.0, 1.0, 1.0) * dot(foto, float3(0.33, 0.34, 0.33)), 0.6) * float3(0.36, 0.28, 0.25) * (0.45 + 0.9 * fuligem);
cor = lerp(cor, float3(0.16, 0.145, 0.14) * (0.7 + 0.5 * fuligem), K.sv(0.6, 0.85, n.y) * 0.7); // cinza parada no que é plano
// os rios descem quase retos, desviam nas saliências e engrossam embaixo
float desvio = (FM.fb(e * float2(0.03, 0.05) + 4.0) - 0.5) * 30.0 + (K.rn(e * 0.16) - 0.5) * 3.0, x = (e.x + desvio) / 34.0, qual = floor(x), sorte = frac(sin(qual * 91.7 + 3.1) * 4375.5), meio = abs(frac(x) - 0.5) * 34.0;
float largura = (0.5 + 1.5 * sorte) * lerp(1.5, 0.5, saturate(e.y / 90.0)) * (0.55 + 0.9 * K.rn(e * float2(0.5, 0.12))), corre = (1.0 - K.sv(largura * 0.55, largura, meio)) * step(0.5, sorte) * saturate(parede * 1.6 + 0.25), halo = exp(-max(meio - largura, 0.0) / 2.6) * step(0.5, sorte) * parede;
float pele = FM.pele(float2(e.x * 0.5, e.y * 0.16 + T * 0.10), T), fresta = pow(1.0 - abs(FM.fb(e * 0.085 + 50.0) * 2.0 - 1.0), 22.0) * K.sv(0.45, 0.65, FM.fb(e * 0.02 + 12.0)) * parede;
#ifdef PEDACO
float pf = K.sv(-0.05, -0.85, baixo), arr = K.sv(0.0, -0.55, baixo); float4 A = FM.placa(float2(s, p.y) * 0.85 + fuligem); float racha = 1.0 - K.sv(0.015, 0.065, A.x); // por baixo ela ainda está derretida, de onde foi arrancada
float ph = FM.pele(float2(p.x, p.z) * 1.6 + s * 0.4, T); corre = max(pf * (0.35 + 0.65 * ph), racha * (0.15 + 0.85 * arr)); fresta = 0.0;
Brilho = FM.arde(corre * 0.95) + FM.plasma(pf * ph * ph) * 0.6 + float3(0.5, 0.05, 0.006) * arr * 0.30;
#else
Brilho = FM.arde(max(corre * (0.18 + 0.58 * pele * (1.0 - 0.5 * meio / largura)), fresta * 0.36)) * 0.95 + float3(0.5, 0.04, 0.005) * (halo * 0.16 + 0.10 * exp(-alto / 14.0)); // a base recebe a luz do mar de lava
Brilho += FM.plasma(corre * pele * saturate(1.0 - meio / largura)) * 0.35;
#endif
cor *= 1.0 - 0.9 * max(corre, fresta);
float3 nx = tAn.Sample(tAnSampler, tp.zy * float2(1.0, -1.0)).xyz * 2.0 - 1.0, ny = tAn.Sample(tAnSampler, tp.xz).xyz * 2.0 - 1.0, nz = tAn.Sample(tAnSampler, tp.xy * float2(1.0, -1.0)).xyz * 2.0 - 1.0;
Normal = normalize(n + (float3(0.0, nx.yx) * w.x + float3(ny.x, 0.0, ny.y) * w.y + float3(nz.xy, 0.0) * w.z) * 1.1).xzy;
#ifdef PEDACO
Normal = normalize(TransformLocalVectorToWorld(Parameters, Normal));
#endif
 Aspereza = 0.92;
return saturate(cor);

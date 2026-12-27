// O chão de Marte onde o Raff pousa (ADKCena::FazerMarte). crava = de 0 a 1, até onde correm as fendas que saem das mãos dele; bola = onde está a massa de energia, em metros
float3 p = (WSDemote(Lugar) - WSDemote(Centro)).xzy * 0.01, n = normalize(Face); float longe = length(p.xz), larga = E.fb(float3(p.xz * 0.021, 3)), media = E.fb(float3(p.xz * 0.13, 7)), alto = n.z;
#define FOTO(q) dot(tA.Sample(tASampler, (q)).rgb, 0.333)
float grao = FOTO(p.xz * 0.31) * 0.6 + FOTO(p.xz * 0.083 + 0.37) * 0.4, parede = FOTO(float2(p.x + p.z, p.y * 2.2) * 0.09); grao = lerp(parede, grao, K.sv(0.55, 0.85, alto));
float3 cor = lerp(float3(0.46, 0.165, 0.062), float3(0.66, 0.33, 0.15), K.sv(0.35, 0.7, larga)); cor = lerp(cor, float3(0.16, 0.07, 0.045), 0.7 * K.sv(0.5, 0.72, media) * K.sv(0.99, 0.9, alto)); cor *= 0.45 + 2.2 * grao; cor *= 0.9 + 0.1 * sin(p.y * 2.6 + media * 9) * K.sv(0.9, 0.6, alto); // as camadas nas paredes das mesas
float onda = sin(p.x * 2.1 + p.z * 5.3 + (media - 0.5) * 16) * K.sv(0.95, 0.99, alto) * K.sv(60, 6, longe); cor *= 1 + 0.07 * onda; // o vento riscou a areia
float3 x = tAn.Sample(tAnSampler, p.xz * 0.31).xyz * 2 - 1, y = tAn.Sample(tAnSampler, p.xz * 0.083 + 0.37).xyz * 2 - 1; Normal = normalize(n + float3(x.xy * 0.75 + y.xy * 0.55, 0) + float3(0.4, 1, 0) * 0.1 * cos(p.x * 2.1 + p.z * 5.3 + (media - 0.5) * 16) * K.sv(60, 6, longe));
// as fendas: raios tortos que saem das mãos, com a energia dele lá embaixo
float2 g = p.xz - float2(0, -0.6); float r = length(g) + 1e-3, an = atan2(g.y, g.x) / 6.28318, torto = (E.n3(float3(g * 0.5, 1)) - 0.5) * 0.16 + (E.n3(float3(g * 1.7, 5)) - 0.5) * 0.05, v = (an + torto * saturate(r * 0.4)) * 9, qual = floor(v), corre = crava * 34 * (0.55 + 0.6 * frac(sin((qual - 9 * floor(qual / 9)) * 91.7) * 437.5));
float dist = abs(frac(v) - 0.5) * r * 6.28318 / 9, vai = K.sv(corre, corre * 0.75, r) * step(0.001, crava), largura = (0.05 + 0.16 * crava) * saturate(1.15 - r / max(corre, 0.1)) + 0.012, fenda = (1 - smoothstep(largura * 0.4, largura, dist)) * vai, brilho = exp(-dist / (0.12 + 0.35 * crava)) * vai; float pulsa = 0.8 + 0.2 * sin(t * 9 - r * 1.6);
cor *= 1 - 0.85 * fenda; Aspereza = 0.94 - 0.12 * grao;
// a luz da massa quando ela sobe no horizonte, e a poeira que apaga o chão ao longe
float3 B = bola - p; float sobe = K.sv(-90, 170, bola.y), pega = saturate(dot(Normal, normalize(B).xzy) * 0.85 + 0.15), neva = 1 - exp(-longe / 420);
Fogo = (float3(0.12, 2.6, 0.2) * fenda * 2.4 + float3(0.04, 0.9, 0.07) * brilho * 0.8) * pulsa + cor * float3(0.35, 1.9, 0.4) * pega * sobe * 0.9 + lerp(float3(0.34, 0.15, 0.075), float3(0.1, 0.5, 0.09), sobe * 0.6) * neva * neva * 0.75;
#undef FOTO
return saturate(cor * (1 - 0.6 * neva));

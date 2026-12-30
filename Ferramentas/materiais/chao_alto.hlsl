// o relevo do chão, em volume: pedras e torrões sobem até uns 3,5 cm e as rachas descem (Ferramentas/arena/altura.py). 48/56 = o plano em que os lutadores pisam; a imagem inteira vale 56 cm: 8 para cima e 48 para baixo, onde o chão quebrou (dano.hlsl).
// Roda antes de haver pixel, por isso toda foto é lida com o tamanho escolhido à mão. mt é a mesma mistura de terra e grama de chao.hlsl
#define RF(p) tR.SampleLevel(tRSampler, (p) * 0.03125, 0).r
#define FT(t, p) t.SampleLevel(t##Sampler, float2((p).x, -(p).y), 1)
float2 q = WSDemote(Lugar).xy * 0.01; float rr = length(q), nz = RF(q * 0.33);
float od = sin(q.x * 0.07 + 1) * cos(q.y * 0.06) + sin(q.x * 0.17 + q.y * 0.13) * 0.5 + sin(q.y * 0.31 - q.x * 0.05) * 0.25;
float praia = K.sv(93, 100, rr + (nz - 0.5) * 9), mt = max(K.sv(0.5, 0.78, od + (nz - 0.5) * 1.1 + (dot(FT(tG, q * 0.19).rgb, 0.33) - 0.25) * -0.7), praia);
float solo = Poca.solo(FT(tH, q * 0.21).r, FT(tH, q * 0.19).g, mt) * (1 - 0.8 * praia), agua = Poca.nivel(RF(q * 0.09 + 13), RF(q.yx * 0.23 + 3), Molhado);
#undef FT
#undef RF
float3 dano = Dano.ler(tD, tDSampler, q, DanoOnde); float quebra = Dano.alto(dano, q);
return saturate((48 + max(clamp(solo, -4, 4) * (1 - Dano.sv(-3, -9, quebra)), praia > 0.5 ? -4 : agua) + quebra) / 56);

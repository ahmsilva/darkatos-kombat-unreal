// marca de destruição no chão: borda irregular, terra revirada e rachaduras (marca() de src/cenario.js)
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
float2 q = (UV - 0.5) * 2.3; float r = length(q), an = atan2(q.y, q.x), nn = RF(q * 2.6 + Id * 3.7), bo = r + (nn - 0.5) * 0.55;
float ra = abs(frac(an * 1.114 + (K.rn(q * 3 + Id) - 0.5) * 0.5) - 0.5) * r, fe = (1 - K.sv(0.008, 0.045, ra)) * (1 - K.sv(0.55, 1.12, r)) * K.sv(0.1, 0.3, r);
float3 cq = K.foto(tQ, tQSampler, q * 0.45 + Id * 0.13).rgb, cr = K.foto(tT, tTSampler, q * 0.5 + Id * 0.21).rgb * 0.62, cm = lerp(cq * (0.25 + Cor * 2.2), cr, K.sv(0.35, 0.85, bo)); cm *= 1 - fe * 0.8;
cm *= 0.6 + 0.55 * K.sv(0, 0.7, bo);
Cobre = max((1 - K.sv(0.62, 1, bo)) * 0.93, fe * 0.75) * step(max(abs(q.x), abs(q.y)), 1.14);
// a cova tem fundo e beirada levantada, e a terra revirada tem grão. A foto é lida de baixo para cima, então o verde dela já aponta como o Unreal quer
float2 fora = q / max(r, 0.05), gr = (K.foto(tTn, tTnSampler, q * 0.5 + Id * 0.21).xy * 2 - 1) * 1.2;
gr += fora * (0.42 * K.sv(0.80, 0.95, bo) * (1 - K.sv(0.95, 1.1, bo)) - 0.40 * K.sv(0.12, 0.45, bo) * (1 - K.sv(0.55, 0.80, bo))) - fora.yx * float2(-1, 1) * fe * 0.5;
Relevo = normalize(float3(gr, 1)); Aspereza = saturate(0.90 + 0.09 * nn - 0.10 * fe);
#undef RF
return saturate(cm * 1.3);

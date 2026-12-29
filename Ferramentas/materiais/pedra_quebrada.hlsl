// A pedra que levou golpe (DKPedras.cpp). U0, U1.x = lugar na pedra em metros; U1.y, U2 = para onde a face olha; Vc = quanto é quebra nova, brasa e queimado. Origem = onde a pedra fica na ilha: assim a foto não pula quando a inteira dá lugar a esta
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
#define TRI(t, s, onde) (K.foto(t, s, (onde).zy) * w.x + K.foto(t, s, (onde).xz) * w.y + K.foto(t, s, (onde).xy) * w.z)
float3 p = float3(U0, U1.x) + Origem, n = normalize(float3(U1.y, U2)); float corte = K.sv(0.25, 0.75, Vc.x);
float3 w = pow(abs(n), 5); w /= w.x + w.y + w.z; float3 tp = p * 0.16; float mancha = RF(float2(p.x + p.z, p.y * 1.7) * 0.22);
float3 fora = lerp(TRI(tA, tASampler, tp).rgb, TRI(tA, tASampler, tp * 0.31 + 0.37).rgb, 0.35) * (0.72 + 0.6 * mancha);
float3 miolo = TRI(tA, tASampler, tp * 1.9 + 0.61).rgb; miolo = lerp(miolo, dot(miolo, float3(0.3, 0.6, 0.1)).xxx, 0.35) * float3(1.3, 1.22, 1.14); // por dentro a pedra é mais clara e sem limo
float gr = K.sv(0.55, 0.8, n.y + (RF(p.xz * 0.9) - 0.5) * 0.5) * (1 - corte); float3 cG = K.foto(tG, tGSampler, p.xz * 0.17).rgb * float3(1.25, 1.45, 1.1);
float grao = TRI(tAr, tArSampler, tp * 2.3).g, fresta = saturate(1.6 - TRI(tAr, tArSampler, tp * 1.9 + 0.61).r * 1.7); float queima = saturate(Vc.z * 1.25 * (0.55 + 0.9 * mancha));
gr *= 1 - Granito; float3 cinza = dot(miolo, float3(0.3, 0.6, 0.1)).xxx * float3(1.02, 1.0, 0.96); fora = lerp(fora, cinza * 1.05, Granito); miolo = lerp(miolo, cinza * 1.25, Granito); // na Praça Sete é granito e concreto, sem limo nem grama
float3 cA = lerp(lerp(fora, miolo, corte), cG, gr); cA *= lerp(1, 0.16 + 0.14 * grao, queima);
float2 ar = TRI(tAr, tArSampler, tp * lerp(1, 1.9, step(0.5, corte))).rg; Oclusao = lerp(saturate(ar.x * 1.6 - 0.58), 1, gr);
Aspereza = lerp(lerp(ar.y * 1.04 - 0.14 * (1 - K.sv(0.3, 0.46, mancha)), 0.97, corte), 0.95, gr);
float3 x = K.foto(tAn, tAnSampler, tp.zy).xyz * 2 - 1, y = K.foto(tAn, tAnSampler, tp.xz).xyz * 2 - 1, z = K.foto(tAn, tAnSampler, tp.xy).xyz * 2 - 1; float relevo = 1.3 + 0.5 * corte;
x = float3(x.xy * relevo + n.zy, abs(x.z) * n.x); y = float3(y.xy * relevo + n.xz, abs(y.z) * n.y); z = float3(z.xy * relevo + n.xy, abs(z.z) * n.z);
Normal = normalize(x.zyx * w.x + y.xzy * w.y + z.xyz * w.z).xzy;
// a brasa apaga primeiro no alto dos grãos e por último nas frestas
float arde = saturate(Vc.y * Esfria), viva = K.sv(1 - arde, 1.25 - arde, 0.25 + 0.55 * fresta + 0.35 * mancha) * arde;
Fogo = lerp(Cor, lerp(Cor, float3(1, 1, 1), 0.55), viva * viva) * viva * viva * 9 + cA * float3(1, 0.66, 0.20) * Granito * 0.10;
#undef TRI
#undef RF
return saturate(cA * 1.45);

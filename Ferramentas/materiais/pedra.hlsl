// pedra: a foto entra pelos três lados e se mistura onde eles se encontram (pedra() de src/cenario.js). ANTES define p (metros) e n; Aspereza e Oclusao saem de tAr (R = oclusão, G = aspereza)
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
#define TRI(t, s, onde) (K.foto(t, s, (onde).zy) * w.x + K.foto(t, s, (onde).xz) * w.y + K.foto(t, s, (onde).xy) * w.z)
float3 w = pow(abs(n), 5); w /= w.x + w.y + w.z; float3 tp = p * Escala; float mancha = RF(float2(p.x + p.z, p.y * 1.7) * 0.22);
float3 cA = lerp(TRI(tA, tASampler, tp).rgb, TRI(tA, tASampler, tp * 0.31 + 0.37).rgb, 0.35) * (0.72 + 0.6 * mancha) * Tinta; // some com a repetição
float gr = Topo * K.sv(0.55, 0.8, n.y + (RF(p.xz * 0.9) - 0.5) * 0.5); float3 cG = K.foto(tG, tGSampler, p.xz * 0.17).rgb * float3(1.25, 1.45, 1.1);
cA = lerp(cA, cG, gr);
float2 ar = TRI(tAr, tArSampler, tp).rg; Oclusao = lerp(saturate(ar.x * 1.6 - 0.58), 1, gr); // o escuro da mancha é pedra úmida: brilha um pouco mais
Aspereza = lerp(ar.y * 1.04 - 0.14 * (1 - K.sv(0.3, 0.46, mancha)), 0.95, gr);
float3 x = K.foto(tAn, tAnSampler, tp.zy).xyz * 2 - 1, y = K.foto(tAn, tAnSampler, tp.xz).xyz * 2 - 1, z = K.foto(tAn, tAnSampler, tp.xy).xyz * 2 - 1;
x = float3(x.xy * 1.3 + n.zy, abs(x.z) * n.x); y = float3(y.xy * 1.3 + n.xz, abs(y.z) * n.y); z = float3(z.xy * 1.3 + n.xy, abs(z.z) * n.z);
Normal = normalize(x.zyx * w.x + y.xzy * w.y + z.xyz * w.z).xzy;
#undef TRI
#undef RF
return saturate(cA * 1.45);

// pedra AAA: triplanar + ruído procedural FBM fino, normais nítidas, rugosidade orgânica e oclusão de frestas. ANTES define p (metros) e n
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
#define TRI(t, s, onde) (K.foto(t, s, (onde).zy) * w.x + K.foto(t, s, (onde).xz) * w.y + K.foto(t, s, (onde).xy) * w.z)
float3 w = pow(abs(n), 5); w /= w.x + w.y + w.z; float3 tp = p * Escala; float mancha = RF(float2(p.x + p.z, p.y * 1.7) * 0.22);
float2 fp = float2(p.x * 0.73 + p.z * 0.68, p.y * 1.15 - p.x * 0.31);
float fbm = K.rn(fp * 1.4) * 0.55 + K.rn(fp * 3.7 + 4.3) * 0.30 + K.rn(fp * 8.9 + 9.1) * 0.15;
float3 cA = lerp(TRI(tA, tASampler, tp).rgb, TRI(tA, tASampler, tp * 0.31 + 0.37).rgb, 0.35) * (0.72 + 0.58 * mancha) * (0.90 + 0.20 * fbm) * Tinta; // some com a repetição
float gr = Topo * K.sv(0.55, 0.8, n.y + (RF(p.xz * 0.9) - 0.5) * 0.5); float3 cG = K.foto(tG, tGSampler, p.xz * 0.17).rgb * float3(1.25, 1.45, 1.1) * (0.92 + 0.16 * fbm);
cA = lerp(cA, cG, gr);
float2 ar = TRI(tAr, tArSampler, tp).rg;
Oclusao = saturate(lerp(saturate(ar.x * 1.65 - 0.56) * (0.86 + 0.22 * fbm), 0.95, gr)); // frestas profundas sem escurecer a rocha inteira
Aspereza = saturate(lerp(ar.y * 1.02 - 0.16 * (1 - K.sv(0.3, 0.46, mancha)) + (fbm - 0.5) * 0.18, 0.92, gr));
float3 x = K.foto(tAn, tAnSampler, tp.zy).xyz * 2 - 1, y = K.foto(tAn, tAnSampler, tp.xz).xyz * 2 - 1, z = K.foto(tAn, tAnSampler, tp.xy).xyz * 2 - 1;
float micro = (fbm - 0.5) * 0.22;
x.xy += (K.foto(tAn, tAnSampler, tp.zy * 5.3 + 0.21).xy * 2 - 1) * 0.55; y.xy += (K.foto(tAn, tAnSampler, tp.xz * 5.3 + 0.21).xy * 2 - 1) * 0.55; z.xy += (K.foto(tAn, tAnSampler, tp.xy * 5.3 + 0.21).xy * 2 - 1) * 0.55; // o grão da rocha, para quando a câmera chega perto
x = float3(x.xy * 1.48 + micro + n.zy, abs(x.z) * n.x); y = float3(y.xy * 1.48 + micro + n.xz, abs(y.z) * n.y); z = float3(z.xy * 1.48 + micro + n.xy, abs(z.z) * n.z);
Normal = normalize(x.zyx * w.x + y.xzy * w.y + z.xyz * w.z).xzy;
#undef TRI
#undef RF
return saturate(cA * 1.45);

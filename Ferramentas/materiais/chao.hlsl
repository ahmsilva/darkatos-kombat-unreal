// chão: ilha com grama, terra e praia (chao() de src/cenario.js)
#define RF(p) tR.Sample(tRSampler, (p) * 0.03125).r
float3 p = WSDemote(Lugar).xzy * 0.01;
float2 q = p.xz; float rr = length(q), nz = RF(q * 0.33), gd = RF(q * 0.06 + 9);
float od = sin(q.x * 0.07 + 1) * cos(q.y * 0.06) + sin(q.x * 0.17 + q.y * 0.13) * 0.5 + sin(q.y * 0.31 - q.x * 0.05) * 0.25;
float3 g1 = K.foto(tG, tGSampler, q * 0.19).rgb, g2 = K.foto(tG, tGSampler, q.yx * 0.051 + 0.3).rgb, t1 = K.foto(tT, tTSampler, q * 0.21).rgb, t2 = K.foto(tT, tTSampler, q.yx * 0.057 + 0.6).rgb;
float praia = K.sv(93, 100, rr + (nz - 0.5) * 9), mt = max(K.sv(0.5, 0.78, od + (nz - 0.5) * 1.1 + (dot(g1, 0.33) - 0.25) * -0.7), praia);
float3 cg = lerp(g1, g2, 0.42) * lerp(float3(1.15, 1.5, 1.0), float3(1.5, 1.6, 1.15), gd) * 1.25, ct = lerp(t1, t2, 0.4) * (0.85 + 0.45 * gd);
ct = lerp(ct, ct * float3(1.28, 1.22, 1.08) + 0.05, praia); float molhado = K.sv(101, 106, rr); ct *= 1 - 0.35 * molhado;
float umido = (1 - K.sv(0.36, 0.5, RF(q * 0.15 + 4))) * mt * (1 - praia); ct *= 1 - 0.14 * umido; // terra que ainda não secou: um pouco mais escura e menos fosca
float3 nq = lerp(K.foto(tGn, tGnSampler, q * 0.19).xyz, K.foto(tTn, tTnSampler, q * 0.21).xyz, mt) * 2 - 1; nq.xy *= 1.2;
nq.xy += (K.foto(tTn, tTnSampler, q.yx * 0.057 + 0.6).yx * 2 - 1) * (0.18 + 0.3 * mt); // relevo largo, por baixo do miúdo; a foto está deitada, por isso x e y trocam
Normal = normalize(nq);
float2 aG = K.foto(tGa, tGaSampler, q * 0.19).rg, aT = K.foto(tTa, tTaSampler, q * 0.21).rg; // oclusão e aspereza das mesmas fotos
Aspereza = lerp(lerp(aG.y, aT.y, mt) - 0.18 * umido, 0.45, molhado);
Oclusao = lerp(saturate(aG.x * 1.5 - 0.46), saturate(aT.x * 1.1 + 0.36), mt); // o mapa da terra é escuro demais inteiro: só o fundo das frestas escurece
#undef RF
return saturate(lerp(cg, ct, mt) * 1.3);

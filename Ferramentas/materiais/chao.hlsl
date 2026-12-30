// chão AAA: ilha com grama, terra e praia + ruído procedural FBM, normais nítidas, rugosidade orgânica e oclusão de frestas
#define RF(p) tR.Sample(tRSampler, (p) * 0.03125).r
float3 p = WSDemote(Lugar).xzy * 0.01; // o volume das pedras é de chao_alto.hlsl; aqui saem a cor, o brilho e a água da tempestade (Molhado: 0 = seco, 1 = encharcado)
float2 q = p.xz; float rr = length(q), nz = RF(q * 0.33), gd = RF(q * 0.06 + 9);
float fbm = K.rn(q * 0.85) * 0.55 + K.rn(q * 2.3 + 5.1) * 0.30 + K.rn(q * 6.1 + 11.7) * 0.15;
float od = sin(q.x * 0.07 + 1) * cos(q.y * 0.06) + sin(q.x * 0.17 + q.y * 0.13) * 0.5 + sin(q.y * 0.31 - q.x * 0.05) * 0.25;
float3 g1 = K.foto(tG, tGSampler, q * 0.19).rgb, g2 = K.foto(tG, tGSampler, q.yx * 0.051 + 0.3).rgb, t1 = K.foto(tT, tTSampler, q * 0.21).rgb, t2 = K.foto(tT, tTSampler, q.yx * 0.057 + 0.6).rgb;
float praia = K.sv(93, 100, rr + (nz - 0.5) * 9), mt = max(K.sv(0.5, 0.78, od + (nz - 0.5) * 1.1 + (dot(g1, 0.33) - 0.25) * -0.7), praia);
float3 cg = lerp(g1, g2, 0.42) * lerp(float3(1.15, 1.5, 1.0), float3(1.5, 1.6, 1.15), gd) * (1.18 + 0.16 * fbm);
float3 ct = lerp(t1, t2, 0.4) * (0.82 + 0.42 * gd + 0.12 * (fbm - 0.5));
ct = lerp(ct, ct * float3(1.28, 1.22, 1.08) + 0.05, praia); float molhado = K.sv(101, 106, rr); ct *= 1 - 0.35 * molhado;
float umido = (1 - K.sv(0.36, 0.5, RF(q * 0.15 + 4))) * mt * (1 - praia); ct *= 1 - 0.14 * umido; // terra que ainda não secou: um pouco mais escura e menos fosca
float3 nq = lerp(K.foto(tGn, tGnSampler, q * 0.19).xyz, K.foto(tTn, tTnSampler, q * 0.21).xyz, mt) * 2 - 1; nq.xy *= 1.38;
nq.xy += (K.foto(tTn, tTnSampler, q.yx * 0.057 + 0.6).yx * 2 - 1) * (0.20 + 0.32 * mt); // relevo largo, por baixo do miúdo; a foto está deitada, por isso x e y trocam
nq.xy += float2(K.rn(q * 2.3 + float2(5.22, 5.1)) - K.rn(q * 2.3 + float2(4.98, 5.1)), K.rn(q * 2.3 + float2(5.1, 5.22)) - K.rn(q * 2.3 + float2(5.1, 4.98))) * 0.45;
nq.xy += (K.foto(tTn, tTnSampler, q * 0.97 + 0.4).xy * 2 - 1) * 0.46 * mt + (K.foto(tGn, tGnSampler, q.yx * 0.83).yx * 2 - 1) * 0.30 * (1 - mt); // grão de perto; de longe some sozinho
nq.xy *= 1 - 0.75 * molhado; // a água alisa a areia
Normal = normalize(nq);
float2 aG = K.foto(tGa, tGaSampler, q * 0.19).rg, aT = K.foto(tTa, tTaSampler, q * 0.21).rg; // oclusão e aspereza das mesmas fotos
Aspereza = saturate(lerp(lerp(aG.y, aT.y, mt) - 0.18 * umido + (fbm - 0.5) * 0.16 + (K.rn(q * 19.0) - 0.5) * 0.10, 0.24, molhado));
// a tempestade molha tudo e enche os buracos do relevo: terra escura e lisa em volta, água parada no fundo, com o vento correndo por cima
float solo = Poca.solo(K.foto(tH, tHSampler, q * 0.21).r, K.foto(tH, tHSampler, q * 0.19).g, mt), agua = Poca.nivel(RF(q * 0.09 + 13), RF(q.yx * 0.23 + 3), Molhado) - solo, perto = 1 - K.sv(18, 60, Fundo * 0.01);
float funda = agua * (1 - praia), poca = K.sv(0.0, 0.45, funda) * saturate(Molhado * 3), beira = K.sv(-1.6, 0.0, funda) * Molhado, chove = Molhado * (1 - praia);
float2 sopro = float2(K.rn(q * 5.5 + T * float2(1.7, 0.9)) - K.rn(q * 5.5 + 0.3 + T * float2(1.7, 0.9)), K.rn(q.yx * 6.5 - T * float2(1.1, 1.6)) - K.rn(q.yx * 6.5 + 0.3 - T * float2(1.1, 1.6)));
Normal = normalize(lerp(Normal, float3(sopro * 0.10 * perto, 1), poca)); Aspereza = lerp(lerp(Aspereza, max(Aspereza * 0.72, 0.46), chove), 0.42, beira * (1 - poca) * 0.7); Aspereza = lerp(Aspereza, 0.045, poca);
Espelho = lerp(lerp(0.14, 0.30, chove), 0.40, poca); float3 agora = saturate(lerp(cg, ct, mt) * 1.3); agora *= 1 - chove * lerp(0.22, 0.40, mt) - 0.16 * beira * (1 - poca);
agora = lerp(agora, agora * exp(-max(funda, 0) * float3(0.24, 0.30, 0.40)) * 0.72 + float3(0.016, 0.012, 0.008), poca); // a água rasa deixa ver o barro; a funda, não
float aoBase = lerp(saturate(aG.x * 1.5 - 0.42), saturate(aT.x * 1.15 + 0.32), mt);
Oclusao = lerp(saturate(aoBase * (0.88 + 0.20 * fbm)), 1, poca * 0.8); // frestas ricas sem escurecer o chão inteiro
#undef RF
Dano.pinta(agora, Normal, Aspereza, Espelho, Oclusao, ct * 0.62, tD, tDSampler, q, DanoOnde);
return agora;

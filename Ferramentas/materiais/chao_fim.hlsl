// a ilha depois da destruição: basalto partido, cinza e, só em alguns lugares, lava. O que faz parecer de verdade é a maior parte estar apagada
float2 q = WSDemote(Lugar).xy * 0.01; float rr = length(q); float2 torto = float2(FM.fb(q * 0.23), FM.fb(q * 0.23 + 31.7)) - 0.5;
float ativo = K.sv(0.40, 0.62, FM.fb(q * 0.05 + 3.3)), largo = FM.fb(q * 0.031 + torto * 0.35 + 60.0);
float praia = K.sv(96.0, 104.0, rr + torto.x * 10.0); // na beira a ilha desmancha no mar de lava
float2 treme = (float2(K.rn(q * 2.6), K.rn(q * 2.6 + 19.0)) - 0.5) * 0.36 + (float2(K.rn(q * 9.0), K.rn(q * 9.0 + 19.0)) - 0.5) * 0.09; // a beira quebra em dentes
// rios: correm pelo meio das manchas grandes, abrem e fecham
float rio = abs(largo - 0.5) / (0.004 + 0.020 * K.sv(0.38, 0.7, FM.fb(q * 0.04 + 77.0))), lago = K.sv(0.655, 0.675, FM.fb(q * 0.055 + torto * 0.25 + 9.0));
float4 A = FM.placa((q + torto * 5.0 + treme) * 0.17), B = FM.placa((q + torto * 2.2 + treme) * 0.62 + 40.0); float dA = A.x / 0.17, dB = B.x / 0.62; // metros até a fenda grande e até a miúda
float gordo = K.rn(q * 0.45), lA = 0.035 + 0.20 * ativo * gordo * gordo, lB = 0.012 + 0.05 * ativo * K.rn(q * 0.9 + 5.0);
float derrete = max(max(1.0 - K.sv(0.55, 1.0, rio), lago), praia), fA = 1.0 - K.sv(lA * 0.5, lA, dA), fB = 1.0 - K.sv(lB * 0.4, lB, dB), fenda = max(fA, fB * 0.8);
float quente = max(derrete, max(fA * K.sv(0.05, 0.5, ativo + 0.18 * A.w), fB * K.sv(0.35, 0.8, ativo))); // fenda fria é só preta
float beira = saturate(max(exp(-max(rio - 0.55, 0.0) * 2.2) * 0.9, max(exp(-dA / 0.35) * ativo, K.sv(0.61, 0.665, FM.fb(q * 0.055 + torto * 0.25 + 9.0)) * 0.9)));
// a rocha
float3 r1 = tA.Sample(tASampler, q * 0.21).rgb, r2 = tA.Sample(tASampler, q.yx * 0.063 + 0.37).rgb; float cinza = K.sv(0.50, 0.72, FM.fb(q * 0.17 + 21.0)), grao = K.rn(q * 7.0) * 0.6 + K.rn(q * 17.0) * 0.4;
float3 rocha = lerp(r1, r2, 0.4); rocha = lerp(rocha, float3(1.0, 1.0, 1.0) * dot(rocha, float3(0.33, 0.34, 0.33)), 0.55) * float3(0.40, 0.34, 0.31) * (0.65 + 0.5 * A.w + 0.25 * B.w);
rocha = lerp(rocha, float3(0.20, 0.185, 0.175) * (0.6 + 0.6 * grao), cinza * 0.6 * (1.0 - derrete)); rocha *= (1.0 - 0.85 * fenda) * (1.0 - 0.6 * beira);
float2 n1 = tAn.Sample(tAnSampler, q * 0.21).xy * 2.0 - 1.0, n2 = tAn.Sample(tAnSampler, q.yx * 0.063 + 0.37).yx * 2.0 - 1.0;
float2 tomba = (float2(frac(A.w * 7.3), frac(A.w * 13.7)) - 0.5) * 0.30 + (float2(frac(B.w * 5.1), frac(B.w * 11.9)) - 0.5) * 0.14; // cada placa assentou torta
float2 quina = A.yz * (1.0 - K.sv(lA, lA + 0.38, dA)) * 0.85 + B.yz * (1.0 - K.sv(lB, lB + 0.12, dB)) * 0.5;
float2 rel = lerp(n1 * 1.3 + n2 * 0.9 + tomba + quina, float2(K.rn(q * 1.7 + T * 0.05) - 0.5, K.rn(q * 1.7 + 8.0 - T * 0.05) - 0.5) * 0.5, derrete);
Normal = normalize(float3(rel, 1.0));
// a lava. As fendas têm fundo: o que brilha está meio metro abaixo e anda com o olhar, e a parede de cá o esconde
float2 fundo = -Olhar.xy / max(Olhar.z, 0.22) * (0.10 + 0.9 * lA); float funA = 1.0 - K.sv(0.0, lA * 0.7, abs(dA - dot(A.yz, fundo))), onda = pow(saturate(0.5 + 0.5 * sin(rr * 0.20 - T * 1.15 + torto.x * 4.0)), 6.0); // onda: pulsos de calor que saem do meio da ilha e correm pelas fendas
float pele = FM.pele(q * 0.8 + torto * 2.0 + float2(T * 0.05, T * 0.03), T), miolo = K.sv(0.0, 0.7, 1.0 - rio), pulsa = 0.9 + 0.1 * sin(T * 0.9 + A.w * 20.0);
float h = max(derrete * saturate(pele * lerp(0.35, 0.92, max(miolo, praia))), max((0.22 + 0.78 * funA) * fA, (1.0 - K.sv(0.0, lB, dB)) * fB * 0.8) * (0.22 + 0.95 * pele * K.sv(0.2, 0.7, K.rn(q * 0.8 + T * 0.05))) * saturate(quente * 1.6)); // quente só no meio da fenda, e em trechos
Brilho = FM.arde(h) * saturate(quente * 2.0) * pulsa + float3(0.55, 0.045, 0.006) * beira * beira * (1.0 - derrete) * (0.18 + 0.30 * grao) * pulsa
	+ FM.plasma(max(funA * fA * K.sv(0.25, 0.75, ativo) * (0.45 + 0.55 * pele + 0.5 * onda), miolo * miolo * derrete * (1.0 - praia) * (0.30 + 0.75 * pele))) * 0.75; // o plasma do núcleo no fundo das fendas e no meio dos rios
Aspereza = lerp(lerp(0.78, 0.95, cinza), 0.6, derrete); Oclusao = saturate(1.0 - 0.7 * exp(-dA / 0.25) - 0.35 * exp(-dB / 0.1));
rocha = saturate(lerp(rocha, float3(0.02, 0.012, 0.01), derrete)); float brilhoso = 0;
Dano.pinta(rocha, Normal, Aspereza, brilhoso, Oclusao, float3(0.05, 0.042, 0.038), tD, tDSampler, q, DanoOnde);
return rocha;

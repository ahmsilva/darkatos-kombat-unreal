// Capa vermelha do Soberano: o tecido de pano.hlsl + brasa solar (Poder) + geada (Cobre) + rasgos/cortes limpos (SEM sujeira/queimaduras)
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1;
float3 n = normalize(Face), v = normalize(Olhar); float rasa = 1 - saturate(abs(dot(n, v))), beira = pow(rasa, 3.2), fundo = arm.r;
float corre = 0.75 + 0.25 * sin(T * 2.3 + UV.x * 9 + UV.y * 13);

// o tecido (pano.hlsl) por cima das dobras: no modelo, a imagem inteira cobre uns 285 cm de pano
Tecido.ler(tPn, tPnSampler, tPa, tPaSampler, tPg, tPgSampler, UV * 285.0); cor *= lerp(1, Tecido.tom(), 0.8);
Relevo = normalize(float3(rel.xy * 1.15 + Tecido.rel * 0.9, max(rel.z, 0.2))); Aspereza = clamp(lerp(arm.g, Tecido.asp, 0.65), 0.6, 0.95); Oclusao = fundo * Tecido.oc; Espelho = 0.28 * Tecido.oc;
Brilho = float3(1.5, 0.075, 0.03) * (beira * 1.15 + pow(rasa, 1.4) * 0.10) * corre * Poder * fundo;

// rasgos e cortes limpos ligados às 3 vidas (gola travada, sem sujeira nem carvão)
float dRaw = saturate(Dano);
float d = dRaw < 0.39 ? K.sv(0.26, 0.39, dRaw) * 0.05 : dRaw < 0.71 ? lerp(0.28, 0.56, (dRaw - 0.39) / 0.32) : lerp(0.76, 1.00, (dRaw - 0.71) / 0.29);
float c = saturate(Corte) * K.sv(0.18, 0.42, dRaw);
float n1 = K.rn(float2(UV.x * 7.5 + 1.3, 2.7)), n2 = K.rn(float2(UV.x * 19.0 + 5.1, 6.4));
float corteBorda = 1.02 - d * (0.04 + 0.40 * pow(n1 * 0.6 + n2 * 0.4, 1.25));
float distBorda = corteBorda - UV.y;
float vivoBorda = K.sv(-0.008, 0.008, distBorda);
float bordaRasgo = K.sv(0.045, 0.0, abs(distBorda)) * K.sv(0.05, 0.25, d);
float wC = (K.rn(UV * 18.0 + 4.3) - 0.5) * 0.015;
float l1 = abs((UV.y - 0.62) - (UV.x - 0.66) * 0.58 + wC);
float l2 = abs((UV.y - 0.72) + (UV.x - 0.38) * 0.52 - wC);
float m1 = K.sv(0.34, 0.42, UV.x) * K.sv(0.94, 0.84, UV.x) * K.sv(0.12, 0.38, c);
float m2 = K.sv(0.08, 0.16, UV.x) * K.sv(0.68, 0.58, UV.x) * K.sv(0.42, 0.72, c);
float corteAbre = max(K.sv(0.0095, 0.0038, l1) * m1, K.sv(0.009, 0.0035, l2) * m2);
float bordaCorte = max(K.sv(0.022, 0.007, l1) * m1, K.sv(0.020, 0.007, l2) * m2) * (1.0 - corteAbre);
cor *= 1.0 - saturate(bordaRasgo * 0.65 + bordaCorte * 0.65) * 0.22;
float travaGola = K.sv(0.26, 0.16, UV.y);
Mascara = saturate(max(vivoBorda * (1.0 - corteAbre), travaGola));

// geada: cristal por cristal, igual à do corpo
float3 g = tF.Sample(tFSampler, UV * 1.7).rgb, f = tF.Sample(tFSampler, UV * 4.6 + 0.41).rgb; float alto = g.g * 0.62 + f.g * 0.38;
float cresce = Cobre * 1.7 - g.r * 0.6, gelo = saturate(K.sv(0, 0.12, cresce) * K.sv(0.2, 0.56, alto) * 0.78 + K.sv(0.25, 0.95, cresce) * (0.22 + 0.3 * f.b + 0.38 * beira));
Aspereza = lerp(Aspereza, lerp(0.62, 0.34, alto), gelo); Espelho = lerp(Espelho, 0.5, gelo); Brilho *= 1 - gelo;
Passa = cor * float3(1.0, 0.55, 0.45) * 0.42 * (1 - gelo);
return lerp(cor, lerp(float3(0.42, 0.56, 0.66), float3(0.86, 0.92, 0.96), saturate(alto * 1.15 + 0.25 * f.b)), gelo);
